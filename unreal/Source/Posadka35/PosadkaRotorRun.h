// №88. Держим створ на Кубене поперёк ветра. Вертолёт перемещается в пределах постановки.
#pragma once
#include "PosadkaRotorCues.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaRotor
{
using PosadkaChapters::Reading;
struct Order
{
    Phase Now=Phase::Idle;
    int Pick=0;
    bool Smooth=false;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool operator==(const Order&) const=default;
    bool Valid(const Reading& B) const
    {
        return B.Page==88 && Active() && Now<=Phase::Review && (Now>=Phase::Call || !Smooth) &&
            (Now>=Phase::After ? Pick==1 || Pick==2:Pick==0);
    }
    // 122 байта журнал + 6 байт контрольная точка. Старые префиксы читаем как раньше.
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("H88")+char((Smooth ? 'a':'A')+int(Now)-1)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("H88"))
        {
            Reading R;
            if (S.size()<=6 || S[5]!='/' || S[4]<'0' || S[4]>'2' || !R.Decode(S.substr(6))) return false;
            const bool Good=S[3]>='a';
            const int Stage=S[3]-(Good ? 'a':'A')+1;
            if (Stage<1 || Stage>int(Phase::Review)) return false;
            Next={Phase(Stage),S[4]-'0',Good};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;return true;
    }
};
inline constexpr double Reach=5.2,Margin=.85,Hold=.55;
struct Take : Order
{
    int Signal=0;
    double T=0.,Clock=0.,Offset=0.,Speed=0.,Steady=0.,Hint=0.;
    bool Edge=false;
    bool Waiting() const {return Now==Phase::Hover || Now==Phase::Choice || Ready();}
    static constexpr int WashSeconds=6;
    int WashCycle() const {return Waiting() ? int(std::fmod(T,600.)/WashSeconds):0;}
    int Parts() const {return Now==Phase::Cruise || Now==Phase::After ? 4:
        Now==Phase::Entry || Now==Phase::Board || Now==Phase::Call ? 3:0;}
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const {return Cue(Now,I,Signal,Pick,Smooth);}
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Active();}
    bool Aligned() const {return std::abs(Offset)<=Margin && std::abs(Speed)<=.42;}
    bool Locked() const {return Now==Phase::Hover && Steady+1.e-6>=Hold;}
    Order Progress() const {return {Now,Pick,Smooth};}
    void Cut(Phase P)
    {
        Now=P;T=Hint=Steady=Speed=0.;Edge=false;
        Offset=P==Phase::Hover ? 3.6:0.;
        if (P<Phase::After) Pick=0;
        if (P<Phase::Call) Smooth=false;
    }
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=88) return;
        Signal=B.Choice[87];
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        Cut(Active() ? Now:Phase::Entry);
    }
    void Trim(double Step,int N)
    {
        // Скорость стремится к заданной с постоянной времени 0,25 с.
        // После отпускания кнопки остаётся выбег. В спокойном створе помощник гасит ветер.
        const double Aim=N==1 ? -2.4:N==2 ? 2.4:0.;
        const double Drag=std::exp(-4.*Step);
        Offset+=Aim*Step+(Speed-Aim)*.25*(1.-Drag);
        Speed=Aim+(Speed-Aim)*Drag;
        if (std::abs(Offset)>=Reach)
        {
            Offset=std::copysign(Reach,Offset);
            Speed=0.;Edge=true;
        }
        Steady=Aligned() && !N ? std::min(Hold,Steady+Step):0.;
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(4.*Seconds,Dt);
        Clock+=Step;
        Hint=std::max(0.,Hint-Step);
        const bool Alone=!E && !Tab;
        if (Now==Phase::Hover)
        {
            if (E && !Digit && !Tab)
            {
                if (Locked()) {Smooth=!Edge && T+1.e-6<7.5;Cut(Phase::Call);return;}
                Hint=.85;
            }
            // Не засчитываем время зависшего кадра как удержание.
            const double ActiveTime=std::min(.1,Step);
            const int Steps=std::max(1,int(std::ceil(ActiveTime*120.-1.e-6)));
            for (int I=0;I<Steps;++I) Trim(ActiveTime/Steps,Alone ? Digit:0);
            T+=Step;
            return;
        }
        T+=Step;
        if (Now==Phase::Choice)
        {
            if (Alone && (Digit==1 || Digit==2)) {Pick=Digit;Cut(Phase::After);}
            return;
        }
        if (Ready())
        {
            if (Tab && !Digit && !E) Cut(Phase::Choice);
            return;
        }
        if (T+1.e-6>=Seconds*Parts()) Cut(Phase(int(Now)+1));
    }
};
}
