// №89. Поиск с Рокко и спасение на пристани. В файле осталось пять байт.
#pragma once
#include "PosadkaLandingCues.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaLanding
{
using PosadkaChapters::Reading;
struct Order
{
    Phase Now=Phase::Idle;
    int Pick=0;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool WantsFriend() const {return Now<=Phase::Signal;}
    bool operator==(const Order&) const=default;

    // Один код задаёт и фазу, и спасаемого. Для каждой фазы известен герой.
    inline static constexpr Phase Steps[]={Phase::Entry,Phase::Trail,Phase::Found,
        Phase::Signal,Phase::Distress,Phase::Choice,Phase::Aim,Phase::Pull,Phase::Review};
    int Code() const
    {
        for (int I=0;I<9;++I)
            if (Steps[I]==Now)
                return I<6 ? (!Pick ? I:-1):Pick>=1 && Pick<=3 ? 6+3*(I-6)+Pick-1:-1;
        return -1;
    }
    bool Valid(const Reading& B) const
    {
        return B.Page==89 && Code()>=0 && Pick<=B.OptionsNow().Count();
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        return Valid(B) ? std::string("S89")+char('A'+Code())+"/"+B.Encode():Prior;
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("S89"))
        {
            Reading R;
            if (S.size()<=5 || S.size()>128 || S[4]!='/' || S[3]<'A' || S[3]>'O' ||
                !R.Decode(S.substr(5))) return false;
            const int I=S[3]-'A';
            Next={Steps[I<6 ? I:6+(I-6)/3],I<6 ? 0:1+(I-6)%3};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;return true;
    }
};
inline constexpr double Cargo=7.5,Reach=9.,Margin=.65,Walk=1.65,Open=1.18,Close=1.82;
struct Take : Order
{
    int Signal=0;
    bool Crew=false,Witness=false;
    double T=0.,Clock=0.,Metres=0.,Speed=0.,Hint=0.,AtStop=0.;
    bool Radio() const {return Signal==2 && !Crew && Witness;}
    bool Both() const {return Signal==1 || Signal==3 || Crew || Radio();}
    bool AtCargo() const {return Now==Phase::Trail && Metres>=Cargo-Margin && Metres<=Cargo+Margin && std::abs(Speed)<=.25;}
    double Cycle() const {return std::fmod(T+1.e-6,Seconds);}
    bool Window() const {return Now==Phase::Aim && Cycle()>=Open && Cycle()<Close;}
    int Parts() const {return Now==Phase::Entry || Now==Phase::Distress ? 3:Now==Phase::Found ? 4:Now==Phase::Pull ? 5:0;}
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    bool Waiting() const {return Active() && Parts()==0;}
    Word Say(int I) const {return Cue(Now,I,Signal,Crew,Radio(),Pick);}
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Active();}
    static constexpr int WashSeconds=6;
    int WashCycle() const {return Waiting() ? int(std::fmod(T+1.e-6,600.)/WashSeconds):0;}
    Order Progress() const {return {Now,Pick};}
    void Cut(Phase P)
    {
        Now=P;T=Hint=Speed=0.;
        if (P<Phase::Aim) Pick=0;
        if (P<Phase::Found) Metres=0.;
        if (P>Phase::Found) Metres=Cargo;
        AtStop=Metres;
    }
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=89) return;
        Signal=B.Choice[87];Crew=B.First(88);Witness=B.PortWitness;
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        if (Now>=Phase::Found) Metres=Cargo;
        Cut(Active() ? Now:Phase::Entry);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        // Один зависший кадр не перемещает героя через весь настил и не закрывает окно броска.
        const double Step=std::min(Waiting() ? .1:Seconds,Dt);
        Clock+=Step;
        Hint=std::max(0.,Hint-Step);
        const bool Confirm=E && !Digit && !Tab,Pass=Tab && !Digit && !E;
        if (Now==Phase::Trail)
        {
            if (Confirm)
            {
                if (AtCargo()) {Cut(Phase::Found);return;}
                Hint=1.;
            }
            const double Goal=E || Tab ? 0.:Digit==1 ? Walk:Digit==2 ? -Walk:0.;
            const double Tau=.15,Decay=std::exp(-Step/Tau);
            Metres+=Goal*Step+(Speed-Goal)*Tau*(1.-Decay);
            Speed=Goal+(Speed-Goal)*Decay;
            if (Metres<=0. || Metres>=Reach)
            {
                Metres=std::clamp(Metres,0.,Reach);
                Speed=0.;
            }
        }
        else if (Now==Phase::Signal && Pass) {Cut(Phase::Distress);return;}
        else if (Now==Phase::Choice && !E && !Tab && Digit>=1 && Digit<=(Both() ? 3:2))
        {
            Pick=Digit;Cut(Phase::Aim);return;
        }
        else if ((Now==Phase::Aim || Ready()) && Pass) {Cut(Phase::Choice);return;}
        else if (Now==Phase::Aim && Confirm)
        {
            if (Window()) {Cut(Phase::Pull);return;}
            Hint=.85;
        }
        T+=Step;
        if (Now==Phase::Found)
        {
            const double U=std::min(T/.7,1.);
            Metres=AtStop+(Cargo-AtStop)*U*U*(3.-2.*U);
        }
        if (Parts() && T+1.e-6>=Seconds*Parts()) Cut(Phase(int(Now)+1));
    }
};
}
