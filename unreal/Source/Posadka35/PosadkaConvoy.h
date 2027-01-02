// №47 «Проверка звука». Метры, радианы, оси UE. Общий путь тягача и фургона.
#pragma once
#include "PosadkaSoundcheckRoad.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>

namespace PosadkaSoundcheck::Foley {enum class Event;}
namespace PosadkaConvoy
{
namespace Road=PosadkaSoundcheck::Road;
using Road::Path,Road::Point,Road::Sample;
using PosadkaChapters::Reading;
using PosadkaSoundcheck::Foley::Event;
constexpr auto Count=std::size(Path);
inline const auto& Stations()
{
    static const auto Steps=[](){
        std::array<double,Count> A{};
        for (size_t I=1;I<Count;++I)
            A[I]=A[I-1]+std::hypot(Path[I].X-Path[I-1].X,Path[I].Y-Path[I-1].Y);
        return A;
    }();
    return Steps;
}
inline double End(){return Stations().back();}
inline Sample Spot(double D)
{
    const auto& A=Stations();
    if (D<=0.) return Path[0];
    if (!(D<End())) return Path[Count-1];
    const auto I=std::upper_bound(A.begin(),A.end(),D)-A.begin();
    const auto P=Path[I-1],Q=Path[I];
    const double W=(D-A[I-1])/(A[I]-A[I-1]);
    return {P.X+W*(Q.X-P.X),P.Y+W*(Q.Y-P.Y),P.Z+W*(Q.Z-P.Z)};
}
inline Point Mark(double D){const auto P=Spot(D);return {P.X,P.Y};}
struct Axles {double X,Y,Z,Yaw,Pitch,Steer;};
inline Axles Place(double D)
{
    const auto P=Spot(D),A=Spot(D-2.2),B=Spot(D+2.2);
    const double H=std::hypot(B.X-A.X,B.Y-A.Y),Yaw=std::atan2(B.Y-A.Y,B.X-A.X);
    const auto L=Spot(D-4.),R=Spot(D+4.);
    const double Turn=std::atan2(R.Y-P.Y,R.X-P.X)-std::atan2(P.Y-L.Y,P.X-L.X);
    return {P.X,P.Y,P.Z,Yaw,std::atan2(B.Z-A.Z,H),
        D<1. || D>End()-1. ? 0.:std::clamp(std::atan(.575*std::sin(Turn)),-.5,.5)};
}
inline double Distance(Point A,Point B){return std::hypot(A.X-B.X,A.Y-B.Y);}
struct Progress {double Along=0.,Across=1.e8;};
inline Progress Project(Point Pos)
{
    Progress Best;
    const auto& A=Stations();
    for (size_t I=1;I<Count;++I)
    {
        const auto P=Path[I-1],Q=Path[I];
        const double X=Q.X-P.X,Y=Q.Y-P.Y;
        const double T=std::clamp(((Pos.X-P.X)*X+(Pos.Y-P.Y)*Y)/(X*X+Y*Y),0.,1.);
        const double D=std::hypot(Pos.X-P.X-T*X,Pos.Y-P.Y-T*Y);
        if (D<Best.Across) Best={A[I-1]+T*(A[I]-A[I-1]),D};
    }
    return Best;
}

// Подтверждённые действия сохраняются отдельно от движения и звуков.
// Между карманами повторяется только текущий отрезок колонны.
enum class Leg {Idle,First,Change,Second,Pass,Decide,Return,Hook,Haul,Finish,Review};
struct Order
{
    Leg Step=Leg::Idle;
    int First=0,Pick=0;
    bool Active() const {return Step!=Leg::Idle;}
    bool operator==(const Order&) const=default;
    int Driver() const {return Step>=Leg::Second ? 3-First:First;}
    bool Valid(const Reading& B) const
    {
        if (B.Page!=47 || First<1 || First>2 || Step<=Leg::Idle || Step>Leg::Review ||
            Pick<0 || Pick>B.OptionsNow().Count()) return false;
        switch (Step)
        {
        case Leg::Return:return Pick==1;
        case Leg::Hook:case Leg::Haul:return Pick==3;
        case Leg::Finish:return Pick==1 || Pick==2;
        case Leg::Review:return Pick>0;
        default:return Pick==0;
        }
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("V47/")+char('A'+int(Step)-1)+char('0'+First)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("V47/"))
        {
            Reading R;
            if (S.size()<9 || S[7]!='/' || !R.Decode(S.substr(8))) return false;
            Next={Leg(1+S[4]-'A'),S[5]-'0',S[6]-'0'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;return true;
    }
};
enum class Cue {None,Start,Signal,Swap,Breakdown,Rescue,Solo,Crew,Finish};
struct Trip
{
    double At=0.,Speed=0.,T=0.,Clock=0.;
    double Tractor=0.,Span=0.;
    static constexpr double TowGap=8.25;
    bool Called=false,Blocked=false,Slack=false,Recorded=false;
    Cue Playing=Cue::None;
    Leg Phase=Leg::Idle;
    void Sound(Cue Next){Playing=Next;T=0.;Recorded=false;}
    void Resume(Leg L)
    {
        *this={};
        Phase=L;
        if (L==Leg::Second || L==Leg::Change) At=Road::Swap;
        if (L>=Leg::Pass) At=Road::Failure;
    }
    void Tick(double Dt)
    {
        T+=Dt;Clock+=Dt;
        if (T+1.e-6>=(Playing==Cue::Signal || Playing==Cue::Finish ? 2.:4.)) Sound(Cue::None);
    }
    bool Busy() const {return Playing!=Cue::None && Playing!=Cue::Signal;}
    bool Flash() const
    {
        if (Playing==Cue::Signal) return (T>=.1 && T<.24) || (T>=.5 && T<.64);
        if (Phase<Leg::Pass || (Playing==Cue::Breakdown && T<1.6)) return false;
        return std::fmod(Clock+1.e-6,.8)<.4;
    }
    double Doors() const
    {
        if (Playing!=Cue::Rescue) return 0.;
        const double W=std::clamp(std::min(T,4.-T)/1.35,0.,1.);
        return W*W*(3.-2.*W)*98.;
    }
    Point Target() const
    {
        switch (Phase)
        {
        case Leg::Idle:return Road::Ready;
        case Leg::First:case Leg::Second:return Mark(At);
        case Leg::Change:return Mark(Road::Swap-10.);
        case Leg::Pass:case Leg::Decide:return Mark(Road::Failure+32.);
        case Leg::Return:return Mark(Road::Failure-9.);
        case Leg::Hook:return Mark(At+9.);
        case Leg::Haul:if (Slack) return Mark(At+9.);break;
        default:break;
        }
        return Mark(End());
    }
    void Hitch(Point Car)
    {
        Tractor=Project(Car).Along;
        Span=std::max(TowGap,Tractor-At);
        Slack=false;Phase=Leg::Haul;Sound(Cue::Crew);
    }
    // Два коротких сигнала за 45 м. При потере напарника ведущий плавно
    // тормозит. При помехе используем свободный ход от переднего бампера.
    void Drive(double Dt,Point Car,double Clear)
    {
        if (!(Dt>0.)) return;
        const bool Tow=Phase==Leg::Haul;
        const double Goal=Tow ? End()-8.5:Phase==Leg::First ? Road::Swap:Road::Failure;
        const auto P=Project(Car);
        const double Gap=Distance(Car,Mark(At));
        const double Behind=At-P.Along;
        if (Tow && (P.Across>5. || -Behind>16. || Behind>0.))
        {
            Slack=true;Phase=Leg::Hook;Speed=0.;return;
        }
        if (Phase==Leg::First && Goal-At<=45. && !Called) {Called=true;Sound(Cue::Signal);}
        const double Limit=Tow ? 5.:10.5;
        double Requested=Gap>40. || P.Across>24. || Behind< -3. ? 0.:(32.-Gap)*.72;
        if (Tow)
        {
            // Стоящий тягач не тянет фургон после зацепа. По мере разгона
            // выбираем зазор, скорость берём по пути, включая повороты.
            const double Pull=P.Along-Tractor;
            // После повторного зацепа у финиша проекция тягача уже не
            // выйдет за конец пути. Оставляем место для захода на метку.
            Span=P.Along>=End()-.25 ? TowGap:std::max(TowGap,Span-.12*std::max(0.,Pull));
            Requested=Pull/Dt+2.*(Tractor-At-Span);
            Tractor=P.Along;
        }
        const double Run=std::max(0.,std::min(Goal-At,Clear));
        Blocked=Clear<Goal-At && Clear<1.;
        // Не трогаемся при каждом сантиметровом сдвиге очереди.
        if (Blocked && Speed==0. && Clear<.35) return;
        // На следующем такте должно хватить места и на проезд за этот
        // кадр, и на остановку с замедлением 2,5 м/с² от новой скорости.
        constexpr double Brake=2.5;
        const double Half=.5*Brake*Dt;
        const double Safe=std::sqrt(std::max(0.,2.*Brake*Run-2.*Half*Speed+Half*Half))-Half;
        const double Wanted=std::clamp(std::min(Requested,Safe),0.,Limit);
        const double Next=Speed+std::clamp(Wanted-Speed,-3.8*Dt,(Tow ? 1.75:2.2)*Dt);
        const double Travel=.5*(Next+Speed)*Dt;
        const double Available=Tow ? std::clamp(-Behind-7.2,0.,Run):Run;
        At+=std::min(Available,Travel);
        Speed=Travel>Available ? 0.:Next;
        if (Goal-At>1.e-7) return;
        At=Goal;Speed=0.;
        if (Tow) {Phase=Leg::Review;Sound(Cue::Finish);}
        else if (Phase==Leg::First) Phase=Leg::Change;
        else {Phase=Leg::Pass;Clock=0.;Sound(Cue::Breakdown);}
    }
};
}
