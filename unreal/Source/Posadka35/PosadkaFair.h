// №31. Одна Читырка. До ярмарки за рулём может быть любой друг.
// После распределения мест водитель и пункт назначения попадают в журнал.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaDawnRoad.h"
#include <algorithm>

namespace PosadkaFair
{
namespace Road=PosadkaDawn::Road;
// Точки в локальных метрах на обочине. Сверка с геометрией в Tests/FairRoad.py.
struct Mark {double X,Y,Z;};
inline constexpr Mark Counter{-241.203817,862.551629,1.3025},Bag{-239.936901,863.354701,1.3218};
inline constexpr double Yaw=-147.630216;
inline constexpr Mark Wide{-238.980460,865.973732,3.10},Aim{-240.891311,862.749720,3.50};
inline constexpr Mark Close{-239.079137,864.821923,2.58},Grip{-239.936901,863.354701,1.47};
enum class Phase { Closed, Driver, Out, Arrival, Decide, Split, Call, Miss, Loaded, Run, Review };
struct Trip
{
    Phase Now=Phase::Closed;
    int Pilot=0; // 1 Царёв, 2 Утюг
    int Route=0; // 1 кассир, 2 сумка, 3 везём кассира с поддержкой, 4 кассира берёт Вики
    bool Careful=true,Sampled=false;
    double T=0.,Debt=0.,VX=0.,VY=0.,Shock=0.;
    bool Active() const {return Now!=Phase::Closed;}
    bool Local() const {return Now>=Phase::Arrival && Now<=Phase::Loaded;}
    bool Patient() const {return Route==1 || Route==3;}
    int Choice() const {return std::min(Route,3);}
    bool Away() const {return Now>=Phase::Loaded;}
    bool Key() const {return Patient() && Careful;}
    Road::Point Target() const {return Local() || !Away() ? Road::Lift:Patient() ? Road::Start:Road::Motel;}
    const char* Name() const {return Local() || !Away() ? "Ярмарка":Patient() ? "ЦРБ":"Старлет";}
    double Range(double X,double Y) const
    {
        const auto P=Target();
        return std::hypot(P.X-X,P.Y-Y);
    }
    void Cut(Phase P)
    {
        Now=P;T=Debt=0.;
        if (P==Phase::Out || P==Phase::Decide) Route=0;
    }
    bool Choose(const PosadkaChapters::Reading& B,int N)
    {
        if (B.Page!=31 || N<1 || N>B.OptionsNow().Count()) return false;
        if (Now==Phase::Split && N==3) return false;
        if (Now!=Phase::Decide && Now!=Phase::Split) return false;
        if (Now==Phase::Decide && N==3) {Cut(Phase::Split);return true;}
        Route=Now==Phase::Split ? N+2:N;
        Cut(Phase::Call);
        return true;
    }
    // Царёв с пассажирского места даёт два коротких, Утюг — длинный отсчёт.
    double Cue() const {return (Pilot==1 ? 1.62:1.25)+(Route>=3 ? .23:0.);}
    bool Lit() const {return Now==Phase::Call && T>=Cue()-.25-1.e-7 && T<Cue()+.25-1.e-7;}
    void Advance(double Dt,bool Press)
    {
        if (!Local() || !(Dt>0.) || !std::isfinite(Dt)) return;
        if (Now==Phase::Call && Press)
        {
            Cut(Lit() ? Phase::Loaded:Phase::Miss);
            return;
        }
        if (Now==Phase::Miss && Press) {Cut(Phase::Call);return;}
        constexpr double Step=1./120.;
        Debt+=std::min(.1,Dt);
        while (Debt>=Step-1.e-8)
        {
            T+=Step;Debt-=Step;
            if (Now==Phase::Arrival && T>=2.2-1.e-7) Cut(Phase::Decide);
            else if (Now==Phase::Call && T>=Cue()+.25-1.e-7) Cut(Phase::Miss);
            else if (Now==Phase::Loaded && T>=1.1-1.e-7) Cut(Phase::Run);
        }
    }
    // Бонус за плавность реагирует и на боковую нагрузку. Разовый шум
    // контакта сглаживаем временем, резкий удар учитываем по скачку скорости.
    bool Drive(double Dt,double X,double Y,bool Overturned)
    {
        if (Now!=Phase::Run || !Key()) return false;
        if (Overturned) {Careful=false;return true;}
        if (!(Dt>0.) || Dt>.15 || !std::isfinite(X) || !std::isfinite(Y))
        {
            Sampled=false;
            return false;
        }
        if (Sampled)
        {
            const double Delta=std::hypot(X-VX,Y-VY);
            Shock=Delta>5.5*Dt ? Shock+Dt:std::max(0.,Shock-2.*Dt);
            if (Shock>=.20-1.e-7 || Delta>3.5) Careful=false;
        }
        Sampled=true;VX=X;VY=Y;
        return !Careful;
    }
    std::string Save(const PosadkaChapters::Reading& B,const std::string& Prior) const
    {
        if (B.Page!=31 || !Pilot) return Prior;
        return std::string("F31/")+char('0'+Pilot)+char('0'+(Away() ? Route:0))+
            (Careful ? '1':'0')+"/"+B.Encode();
    }
    template<class Prior,class... Others>
    bool Load(std::string_view S,PosadkaChapters::Reading& B,Prior& Previous,Others&... Rest)
    {
        Trip V;
        if (!S.starts_with("F31/"))
        {
            if (!Previous.Load(S,B,Rest...)) return false;
        }
        else
        {
            PosadkaChapters::Reading R;
            if (S.size()<9 || S[7]!='/' || (S[6]!='1' && S[6]!='0') ||
                !R.Decode(S.substr(8)) || R.Page!=31) return false;
            V.Pilot=S[4]-'0';V.Route=S[5]-'0';V.Careful=S[6]=='1';
            if (V.Pilot<1 || V.Pilot>2 || V.Route<0 || V.Route>4 ||
                V.Choice()>R.OptionsNow().Count() || (!V.Careful && !V.Patient())) return false;
            V.Cut(V.Route ? Phase::Run:Phase::Out);
            B=R;Previous={};((Rest={}),...);
        }
        *this=V;
        return true;
    }
};
inline int Shot(const Trip& V)
{
    return (V.Now==Phase::Split || (V.Now==Phase::Call && !V.Patient()) ||
            (V.Now==Phase::Arrival && V.T>=1.25)) ? 1:0;
}
}
