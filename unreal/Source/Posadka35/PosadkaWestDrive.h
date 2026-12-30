// От приёмного покоя до огней «Старлета». Путь ограничен полосой,
// скорость выбирает игрок. Оценка кривизны и торможения до поворота.
#pragma once
#include "PosadkaWest.h"
#include "PosadkaChapters.h"
#include "PosadkaWestRoad.h"
#include <array>
#include <iterator>

namespace PosadkaWest
{
struct Course
{
    static constexpr size_t Nodes=std::size(Road);
    static_assert(Nodes>1 && std::size(Bays)>=2);
    std::array<double,Nodes> Arc{},Top{};
    static double Gap(Point A,Point B){return std::hypot(A.X-B.X,A.Y-B.Y);}
    size_t Index(double D) const
    {
        const auto I=std::upper_bound(Arc.begin(),Arc.end(),std::max(0.,D))-Arc.begin();
        return std::min(size_t(I),Nodes-1);
    }
    double Length() const {return Arc.back();}
    Point Interpolate(double D) const
    {
        const size_t I=Index(D);
        const auto& A=Road[I-1];
        const auto& B=Road[I];
        const double T=Unit((D-Arc[I-1])/std::max(.00001,Arc[I]-Arc[I-1]));
        return {A.X+(B.X-A.X)*T,A.Y+(B.Y-A.Y)*T,A.Z+(B.Z-A.Z)*T};
    }
    double Yaw(double D) const
    {
        // Та же хорда, что при проверке габаритов и контакта колёс с дорогой.
        const Point L=Interpolate(D-Heading),R=Interpolate(D+Heading);
        return std::atan2(R.Y-L.Y,R.X-L.X);
    }
    double Bend(double D) const
    {
        return std::remainder(Yaw(D+2.)-Yaw(D-2.),6.283185307179586)*.25;
    }
    double Guide(double D) const
    {
        const size_t I=Index(D);
        const auto V=std::sqrt(Top[I]*Top[I]+2.*3.1*std::max(0.,Arc[I]-D));
        // Ограничение изгиба действует на весь отрезок до следующего узла.
        // Начало разгона в самом изгибе создавало боковой рывок.
        return std::min({V,Top[I-1],D<16. ? 1.75:21.5});
    }
    Course()
    {
        for (size_t I=1;I<Nodes;++I) Arc[I]=Arc[I-1]+Gap(Road[I-1],Road[I]);
        for (size_t I=Nodes;I-->0;)
        {
            const double D=Arc[I];
            double K=std::abs(Bend(D));
            if (I+1<Nodes)
            {
                // Помимо общей кривизны учитываем фактический поворот кузова
                // между соседними точками. Углы около ±π сравниваем по короткой дуге.
                const double Span=Arc[I+1]-D;
                const double Turn=std::remainder(Yaw(Arc[I+1])-Yaw(D),6.283185307179586);
                K=std::max({K,std::abs(Bend(D+.5*Span)),std::abs(Turn)/std::max(Span,.00001)});
            }
            const double Max=std::sqrt(3.55/std::max(.0001,K));
            Top[I]=std::clamp(Max,2.1,21.5);
            if (I+1<Nodes) Top[I]=std::min(Top[I],std::sqrt(Top[I+1]*Top[I+1]+6.2*(Arc[I+1]-D)));
            if (D<16.) Top[I]=1.75;
        }
    }
    static double Width(double At)
    {
        for (const auto& B:Bays) if (At>=B.A && At<=B.B)
            return .45*Window(At,B.A,B.A+18.,B.B-18.,B.B);
        return 0.;
    }
    static double Crossing(int I){return (Bays[I].A+Bays[I].B)*.5;}
    static int Direction(int I){return I%3==1 ? 0:(I%3==0 ? -1:1);}
    void Notice(Escape& V) const
    {
        V.Next=-1.;
        V.Signal=0;
        if (V.Patch<int(std::size(Bays)) && Crossing(V.Patch)<V.Stop)
        {
            V.Next=Crossing(V.Patch)-V.At;
            V.Signal=Direction(V.Patch);
        }
    }
    void Frame(Escape& V,Input Keys,double Dt) const
    {
        V.Time+=Dt;
        if (V.Now==Stage::Loading || V.Now==Stage::Reply)
        {
            const bool Pack=V.Now==Stage::Loading;
            if (V.Time>=(Pack ? 7.:4.)-1.e-7)
            {
                V.Now=Stage::Roadway;
                if (!Pack) V.Stop=V.End;
                V.Time=0.;
                Notice(V);
            }
            return;
        }
        if (!V.Running()) return;
        V.Ride+=Dt;
        // Пока игрок в ответе и на загрузке, часы движения не идут.
        V.Shake=std::max(0.,V.Shake-Dt*1.42);
        const double Ahead=V.Remaining();
        // Ограничиваем скорость в конце внутреннего шага. До следующей
        // проверки фургон проедет (v0+v1)*dt/2. Оставшегося пути должно
        // хватить для остановки при постоянном замедлении 3,3 м/с².
        constexpr double Slow=3.3;
        const double Offset=.5*Slow*Dt;
        const double Radicand=Offset*Offset+Slow*(2.*Ahead-Dt*V.Speed);
        const double ApproachLimit=std::max(0.,std::sqrt(std::max(0.,Radicand))-Offset);
        V.Limit=std::min(Guide(V.At),ApproachLimit);
        const double Throttle=Keys.Gas ? 2.55-.078*V.Speed:-.43-.016*V.Speed;
        const double Accel=Keys.Brake ? -5.45:Throttle;
        const double Pred=std::clamp(V.Speed+Accel*Dt,0.,V.Limit);
        const double NewSpeed=std::max(Pred,V.Speed-5.5*Dt);
        const double Travel=.5*(V.Speed+NewSpeed)*Dt;
        V.At=std::min(V.Stop,V.At+Travel);
        V.Speed=NewSpeed;
        V.Steering=Approach(V.Steering,std::clamp(double(Keys.Side),-1.,1.),Dt*(V.Hurt ? 1.35:2.1));
        V.Lane=Width(V.At)*V.Steering;
        V.Turn=std::clamp(Bend(V.At)*4.6+.25*V.Steering*Width(V.At),-1.,1.);
        Notice(V);
        if (V.Patch<int(std::size(Bays)) && V.At>=Crossing(V.Patch))
        {
            const bool Dodge=V.Signal ? V.Signal*V.Lane>=SafeOffset:V.Siren;
            if (V.Speed>7. && !Dodge) {V.Shake=1.;++V.Jolts;}
            else ++V.Avoided;
            ++V.Patch;
            Notice(V);
        }
        if (V.Remaining()<=.005 && V.Speed<=.0001)
        {
            V.At=V.Stop;
            V.Halt();
        }
    }
    void Step(Escape& V,Input Keys,double Dt) const
    {
        if (!V.Active() || V.Now==Stage::Finish || !(Dt>0.) || !std::isfinite(Dt)) return;
        V.Debt+=std::min(.1,Dt);
        constexpr double Quantum=1./120.;
        while (V.Debt>=Quantum-1.e-9)
        {
            V.Debt-=Quantum;
            Frame(V,Keys,Quantum);
        }
    }
    View Place(const Escape& V) const
    {
        const Point P=Interpolate(V.At);
        const double Angle=Yaw(V.At);
        const Point F=Interpolate(V.At+1.15),R=Interpolate(V.At-1.15);
        const double Grade=std::atan2(F.Z-R.Z,std::max(.1,Gap(F,R)));
        const double Rattle=V.Shake*std::sin(40.*V.Ride);
        const double Bank=std::clamp(-.009*Bend(V.At)*V.Speed*V.Speed,-.052,.052);
        return {P.X-std::sin(Angle)*V.Lane,P.Y+std::cos(Angle)*V.Lane,P.Z+.017*Rattle,
            Angle,Grade+.013*Rattle,Bank+.016*Rattle};
    }
};
inline const Course& Path()
{
    static const Course C;
    return C;
}

// Контрольная точка — ответ на обочине. На диске только события,
// ни координат транспорта, ни сохранённой скорости.
struct Memory
{
    int Pick=0,Jolts=0;
    bool Strapped=false,Loud=false;
    void Remember(const Escape& V)
    {
        Pick=V.Pick;Jolts=V.Jolts;Strapped=V.Strapped;Loud=V.Loud;
    }
    std::string Save(const PosadkaChapters::Reading& B,const std::string& Previous) const
    {
        if (!Pick || B.Page!=22) return Previous;
        return std::string("W22/")+char('0'+Pick)+char('0'+Jolts)+char('0'+int(Strapped)+2*int(Loud))+"/"+B.Encode();
    }
    template<class Yard,class... Previous>
    bool Load(std::string_view S,PosadkaChapters::Reading& B,Yard& Fire,Previous&... Rest)
    {
        Memory Trial;
        if (!S.starts_with("W22/"))
        {
            if (!Fire.Load(S,B,Rest...)) return false;
        }
        else
        {
            PosadkaChapters::Reading Story;
            if (S.size()<8 || S[7]!='/' || S[4]<'1' || S[4]>'3' || S[5]<'0' || S[5]>'9' ||
                S[6]<'0' || S[6]>'3' || !Story.Decode(S.substr(8)) || Story.Page!=22 ||
                S[4]-'0'>Story.OptionsNow().Count()) return false;
            int Count=0;
            for (const auto& Section:Bays)
                if ((Section.A+Section.B)*.5<Path().Length()*.46) ++Count;
            if (S[5]-'0'>Count) return false;
            Trial={S[4]-'0',S[5]-'0',bool((S[6]-'0')&1),bool((S[6]-'0')&2)};
            Fire={};
            ((Rest={}),...);
            B=Story;
        }
        *this=Trial;
        return true;
    }
    void Resume(Escape& V) const
    {
        if (!Pick) return;
        V.Now=Stage::Question;
        V.At=V.Stop;
        V.Time=2.5;
        V.Jolts=Jolts;
        V.Strapped=Strapped;V.Loud=Loud;
        while (V.Patch<int(std::size(Bays)) && Course::Crossing(V.Patch)<=V.At) ++V.Patch;
        V.Avoided=V.Patch-Jolts;
        V.Answer(Pick);
    }
};
}
