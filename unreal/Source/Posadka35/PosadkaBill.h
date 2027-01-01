// №27. Координаты в сантиметрах ФАПа. Оси свободно поворачивающихся
// колёс позволяют смещать каталку поперёк, не разворачивая на месте.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaTrolleyStep.h"

namespace PosadkaBill
{
enum class Phase { Closed,Entry,Push,Shots,Brake,Jam,Fork,Gate,Run,Shelter,Return,Bag,Echo,Review };
struct Input
{
    int Pick=0,Side=0;
    bool Gas=false,Brake=false,Act=false,Held=false;
};
inline double Ease(double V)
{
    V=std::clamp(V,0.,1.);
    return V*V*(3.-2.*V);
}
struct Take
{
    Phase Now=Phase::Closed;
    double T=0.,Clock=0.,Spare=0.,X=0.,Y=0.,VX=0.,VY=0.,Path=0.;
    double Pressure=0.,PressedAt=-1.,HitAt=-1.,StopY=0.;
    int Choice=0;
    bool Trusted=false,Hurt=false,Foundry=false,Violent=false,Caught=false,Stuck=false,InDoor=false;
    PosadkaTrolley::Steps Feet;
    bool Active() const {return Now!=Phase::Closed;}
    bool Ready() const {return Now==Phase::Review && Choice!=0;}
    double Center() const {return Choice==2 ? 125.:-125.;}
    double Limit() const {return Hurt ? 1.10:1.30;}
    bool Window() const {return Now==Phase::Shots && PressedAt<0. && T>=.5-1.e-6 && T<Limit()-1.e-6;}
    bool Aligned() const {return std::abs(X-Center())<=39.;}
    bool Holding() const {return Now<Phase::Return;}
    double Raise() const
    {
        if (Choice!=2 || Now<Phase::Gate) return 0.;
        return Now==Phase::Gate ? Ease(T/1.75):1.;
    }
    void Cut(Phase Next)
    {
        if (Next==Phase::Return) Feet={};
        Now=Next;T=0.;
    }
    void Begin(const PosadkaChapters::Reading& R)
    {
        *this={};
        if (R.Page!=27) return;
        Trusted=R.ShiftHelp;
        Hurt=R.Choice[21]==2;
        Foundry=R.Extra(26);
        Violent=R.Choice[26]==2;
        Cut(Phase::Entry);
    }
    static constexpr double Step=1./120.;
    static double Toward(double V,double Goal,double Rate)
    {
        return V+std::clamp(Goal-V,-Rate*Step,Rate*Step);
    }
    // Оставляем дистанцию на следующий такт и торможение с ускорением A.
    static double SafeSpeed(double Space,double A)
    {
        const double D=A*Step;
        return std::sqrt(2.*A*std::max(0.,Space)+D*D)-D;
    }
    // Колёса замедляются перед косяком и в конце хода. За 16 см до
    // опасной зоны запас уже включает ручки и ступни Утюга.
    void Roll(Input K)
    {
        const bool Driving=Now==Phase::Run;
        if (Driving)
        {
            // Вход в направляющую возможен только с запасом на боковой
            // выбег. Иначе тормозим перед простенком, не отбрасывая назад.
            const double Drift=VX*std::abs(VX)/840.+VX*Step;
            if (Y>=370. && Aligned() && std::abs(X+Drift-Center())<=39.)
                InDoor=true;
            const double Left=InDoor ? Center()-39.:-185.;
            const double Right=InDoor ? Center()+39.:185.;
            const int Side=K.Brake || Y>=679. ? 0:std::clamp(K.Side,-1,1);
            const double Margin=Side>0 ? Right-X:X-Left;
            const double Target=Side*std::min(92.,SafeSpeed(Margin,420.));
            VX=Toward(VX,Target,VX*Side>=0. && std::abs(Target)>std::abs(VX) ? 260.:470.);
            X=std::clamp(X+VX*Step,Left,Right);
            if (X<=Left || X>=Right || (Margin<.00001 && std::abs(VX)<.01)) VX=0.;
        }
        const double End=Driving ? (InDoor ? 883.:451.):132.;
        Stuck=Driving && !Aligned() && Y>=450.99;
        const double MaxSpeed=Driving ? SafeSpeed(End-Y,270.):128.;
        const double Goal=K.Gas && !K.Brake ? std::min(Driving ? 170.:128.,MaxSpeed):0.;
        VY=Toward(VY,Goal,K.Brake ? 520.:Goal<VY ? 290.:208.);
        Y=std::min(End,Y+VY*Step);
        if (!Driving && Y>=End) {Cut(Phase::Shots);return;}
        if (Driving && End-Y<.00001)
        {
            VY=0.;
            if (InDoor)
            {
                Y=883.;VX=0.;
                Cut(Phase::Shelter);
            }
        }
    }
    void Tick(Input K)
    {
        const double PX=X,PY=Y;
        const double Back=Now==Phase::Return ? Ease(T/2.45):1.;
        Clock+=Step;T+=Step;
        switch (Now)
        {
        case Phase::Entry:if (T>=2.4-1.e-7) Cut(Phase::Push);break;
        case Phase::Push:case Phase::Run:Roll(K);break;
        case Phase::Shots:
            VY=Toward(VY,Caught ? 0.:128.,Caught ? 355.:218.);
            Y+=Step*VY;
            if (T>=1.8-1.e-7)
            {
                HitAt=Clock;VY=0.;StopY=Y;
                Cut(Caught ? Phase::Brake:Phase::Jam);
            }
            break;
        case Phase::Brake:if (T>=1.75-1.e-7) Cut(Phase::Fork);break;
        case Phase::Jam:
            if (T<.3) Y=StopY-4.*Ease(T/.3);
            if (T>.6) Pressure=std::clamp(Pressure+Step*(K.Held ? (Hurt ? .8:1.25):-1.65),0.,1.);
            if (Pressure>=1.-1.e-7) {Pressure=1.;Cut(Phase::Fork);}
            break;
        case Phase::Gate:if (T>=1.85-1.e-7) Cut(Phase::Run);break;
        case Phase::Return:if (T>=2.5-1.e-7) Cut(Phase::Bag);break;
        case Phase::Bag:if (T>=2.8-1.e-7) Cut(Phase::Echo);break;
        case Phase::Echo:if (T>=3.25-1.e-7) Cut(Phase::Review);break;
        default:break;
        }
        Path+=std::hypot(X-PX,Y-PY);
        if (Holding()) Feet.Advance(X-PX,Y-PY);
        else Feet.Advance(0.,229.*((Now==Phase::Return ? Ease(T/2.45):1.)-Back));
    }
    void Advance(double Dt,Input K={})
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        if (Now==Phase::Shots && K.Act && PressedAt<0.)
        {
            Caught=Window();
            PressedAt=T;
        }
        else if (Now==Phase::Fork && (K.Pick==1 || (K.Pick==2 && Trusted)))
        {
            Choice=K.Pick;Cut(Phase::Gate);
        }
        else if (Now==Phase::Shelter && K.Act && T>=2.-1.e-6) Cut(Phase::Return);
        Spare+=std::min(Dt,.1);
        while (Spare>=Step-1.e-9){Spare-=Step;Tick(K);}
    }
};
inline const char* Who(const Take& V)
{
    switch (V.Now)
    {
    case Phase::Entry:return "БИЛЛ";
    case Phase::Brake:case Phase::Return:case Phase::Echo:return "УТЮГ";
    case Phase::Shelter:return V.Choice==2 ? "МЕДСЕСТРА":"ДАНК";
    case Phase::Bag:return "ДАНК";
    case Phase::Gate:return V.Choice==2 ? "ДАНК":"УТЮГ";
    default:return "";
    }
}
inline const char* Line(const Take& V)
{
    switch (V.Now)
    {
    case Phase::Entry:return V.Violent ? "Вики просила без драки. Вывези их.":
        V.Foundry ? "Ты с литейки? Бери за поручни. Быстро!":"За другом пришёл? Сперва вывези моих.";
    case Phase::Brake:return V.Hurt ? "Кисть держит. Давай!":"Поймал. Данк, куда?";
    case Phase::Gate:return V.Choice==2 ? "Поднимаю! Сестру я возьму.":"Все за мной, через приёмную!";
    case Phase::Shelter:return V.Choice==2 ? "Я цела. Билл остался там один.":"Последний вышел. Где доктор?";
    case Phase::Return:return V.Caught ? "Билл! Я за вами вернулся!":"Доктор! Простите, колесо заело…";
    case Phase::Bag:return "ТЕЙЗЕС ушли. Билл погиб. В сумке пусто.";
    case Phase::Echo:return V.Choice==2 ? "Царёв, ты слышишь? Есть адрес аптеки.":
        "Брат, я обещал вернуться с лекарством.";
    default:return "";
    }
}
}
