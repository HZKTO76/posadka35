// №53 «Низко пошёл». Мировые координаты UE в метрах, скорость в км/ч,
// высота штатной пневмы в мм. Машину ведёт сам игрок.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaBankYardCues.h"
#include "PosadkaBankYardRoad.h"
#include "PosadkaStreetGuide.h"

namespace PosadkaBankYard
{
using Road::Point;
using PosadkaChapters::Reading;
enum class Leg {Idle,Approach,Choose,Across,Around,Passed,Called};
constexpr double Limit=15.,Minimum=155.,StopRadius=4.,ForkRadius=6.;
inline double Distance(Point A,Point B){return std::hypot(A.X-B.X,A.Y-B.Y);}
inline Point Offset(Point P,double Yaw,double Metres)
{
    return {P.X+std::cos(Yaw)*Metres,P.Y+std::sin(Yaw)*Metres};
}

struct Order
{
    Leg Step=Leg::Idle;
    bool Active() const {return Step!=Leg::Idle;}
    bool Travelling() const {return Step==Leg::Across || Step==Leg::Around;}
    int Result() const {return Step==Leg::Called ? 2:Step==Leg::Passed ? 1:0;}
    bool Lift() const {return Step==Leg::Across;}
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Active() || B.Page!=53 || Step>Leg::Called) return Prior;
        return std::string("Y53/")+char('0'+int(Step))+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("Y53/"))
        {
            Reading Copy;
            if (S.size()<7 || S[4]<'1' || S[4]>'6' || S[5]!='/' ||
                !Copy.Decode(S.substr(6)) || Copy.Page!=53) return false;
            Next.Step=Leg(S[4]-'0');B=Copy;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;
        return true;
    }
};

struct Frame
{
    Point Position{};
    double ForwardX=1.,ForwardY=0.,Kph=0.,Height=0.;
    bool Contact=false;
};

enum class Miss {None,Speed,Low,Line};

// Пройден весь участок от въезда до выхода задней оси.
// При потере непрерывности после перерыва засчитываем только новый заезд.
struct Crossing
{
    bool Sample=false,Entered=false;
    double Last=0.,Side=0.,Speed=0.;
    Miss Retry=Miss::None;
    void Break()
    {
        if (Entered) Retry=Miss::Line;
        Entered=Sample=false;
    }
    bool Drive(const Frame& F,double Dt,bool Short)
    {
        const auto Gate=Short ? Road::Repair:Road::Detour;
        const double A=Short ? Road::RepairYaw:Road::DetourYaw;
        const double X=F.Position.X-Gate.X,Y=F.Position.Y-Gate.Y;
        const double C=std::cos(A),S=std::sin(A);
        const double Along=X*C+Y*S,Cross=Y*C-X*S;
        const double Width=Short ? 1.95:5.25;
        const bool Near=std::abs(Cross)<=Width && F.ForwardX*C+F.ForwardY*S>=(Short ? .78:.45);
        const bool Moving=std::isfinite(Dt) && Dt>0. && Dt<=.2 && std::isfinite(F.Kph) && F.Kph>=0.;
        const bool Connected=Moving && Sample && std::hypot(Along-Last,Cross-Side)<=
            .12+Dt*(.65+std::max(F.Kph,Speed)/3.6);
        if (!Connected || !Near || !F.Contact || Along<Last-1.e-4) Break();
        if (Near && Along< -4.) Retry=Miss::None;
        if (Connected && Near && F.Contact && Last< -4. && Along>= -4. && std::abs(Side)<=Width)
            Entered=true;
        if (Entered && Short)
        {
            if (!(F.Height>=Minimum)) Retry=Miss::Low;
            else if (F.Kph>Limit+1.e-6 || (Last< -4. && Speed>Limit+1.e-6)) Retry=Miss::Speed;
            if (Retry!=Miss::None) Entered=false;
        }
        // При загрузке посреди участка нет подтверждённого въезда.
        // Сразу ведём на повтор, даже если игрок уже миновал выход.
        if (Along>=-4. && Along<24. && !Entered && std::abs(Cross)<=Width && Retry==Miss::None)
            Retry=Miss::Line;
        const bool Clear=Entered && Along>=4.;
        Sample=Moving && Near && F.Contact;
        Last=Along;Side=Cross;Speed=F.Kph;
        return Clear;
    }
};

struct Run
{
    Crossing Gate;
    Event Playing=Event::None,Next=Event::None,Reply=Event::None;
    double Time=0.;
    bool Arrived=false;
    bool Speaking() const {return Playing!=Event::None;}
    void Say(Event E,Event Follow=Event::None){Playing=E;Next=Follow;Reply=Event::None;Time=0.;}
    // Не обрываем вопрос при раннем нажатии. Сама развилка и пневма
    // реагируют сразу. Из ещё не прозвучавших ответов годится только последний.
    void Respond(Event E)
    {
        if (!Speaking()) Say(E);
        else Reply=Playing==E ? Event::None:E;
    }
    void Pause(){Gate.Break();Say(Event::None);Arrived=false;}
    void Tick(double Dt)
    {
        if (!Speaking() || !std::isfinite(Dt) || Dt<=0.) return;
        Time+=std::min(.1,Dt);
        if (Time+1.e-6>=DurationMs*.001)
        {
            if (Next!=Event::None) {Playing=Next;Next=Event::None;Time=0.;}
            else Say(Reply);
        }
    }
    void Start(const Reading& B)
    {
        *this={};
        Say(Event::Start,B.First(52) ? Event::MissingSub:B.Extra(52) ? Event::Live:Event::MissingKit);
    }
    void Choose(Order& O,int Pick)
    {
        Gate={};
        O.Step=Pick==1 ? Leg::Across:Leg::Around;
        Respond(Pick==1 ? Event::Raise:Event::Bypass);
    }
    void Drive(Order& O,const Reading& B,const Frame& F,double Dt)
    {
        const auto Was=Gate.Retry;
        if (Gate.Drive(F,Dt,O.Lift()))
        {
            const bool Short=O.Lift();
            O.Step=Short ? Leg::Passed:Leg::Called;
            Respond(Short ? Event::Pass:B.Extra(37) ? Event::Call:Event::NoCall);
            Gate={};
        }
        else if (Gate.Retry!=Was && (Gate.Retry==Miss::Low || Gate.Retry==Miss::Speed))
            Respond(Gate.Retry==Miss::Low ? Event::TooLow:Event::Slow);
    }

    Point Target(const Order& O) const
    {
        if (!O.Active()) return Road::Start;
        if (O.Result()) return Road::Finish;
        if (!O.Travelling()) return Road::Fork;
        const Point P=O.Lift() ? Road::Repair:Road::Detour;
        const double A=O.Lift() ? Road::RepairYaw:Road::DetourYaw;
        return Offset(P,A,Gate.Retry!=Miss::None ? -8.:6.);
    }
    PosadkaStreetGuide::Hint<Point> Guide(const Order& O,Point At) const
    {
        const Point Goal=Target(O);
        const double D=Distance(At,Goal);
        // На развороте у боксов 12 м захватывают обратную сторону петли.
        if (O.Step==Leg::Approach || O.Step==Leg::Choose)
            return PosadkaStreetGuide::Guide(Road::Approach,At.X,At.Y,
                std::clamp(.42*Distance(At,Road::Start),6.,12.));
        if ((!O.Travelling() && !O.Result()) || D<23. || Gate.Retry!=Miss::None) return {Goal,D,false};
        const auto H=O.Step==Leg::Across || O.Step==Leg::Passed ?
            PosadkaStreetGuide::Guide(Road::Across,At.X,At.Y,8.):PosadkaStreetGuide::Guide(Road::Around,At.X,At.Y,8.);
        if (!O.Travelling()) return H;
        // Дистанция по дороге до контрольного створа, в том числе до поворота на объезд.
        const auto Tail=O.Lift() ? PosadkaStreetGuide::Guide(Road::Across,Goal.X,Goal.Y):
            PosadkaStreetGuide::Guide(Road::Around,Goal.X,Goal.Y);
        if (!H.OnRoute || H.Metres<Tail.Metres) return {Goal,D,false};
        return {H.Ahead,std::max(D,H.Metres-Tail.Metres),true};
    }
};

// Работаем с копией настройки. Редактор и сохранённая посадка остаются у владельца.
template<class Setup>
Setup Temporary(const Setup& User,bool Lift)
{
    auto Wanted=User;
    if (Lift) Wanted.Value[0]=170;
    return Wanted;
}
}
