// №90. На странице передачи у длинной истории остаётся четыре байта.
// "90" и одна буква. Позиция ленты и рука возвращаются к началу фазы.
#pragma once
#include "PosadkaPardonCues.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaPardon
{
using PosadkaChapters::Reading;

struct Order
{
    Phase Now=Phase::Idle;
    int Pick=0;
    bool Heard=false;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool WantsFriend() const {return Now==Phase::Raid || Ready();}
    bool operator==(const Order&) const=default;
    inline static constexpr std::string_view Codes="ABCDEFGHIJKLMNOPQRSTUVWXYZabc";
    inline static constexpr Phase Later[]={Phase::Message,Phase::Pass,Phase::Trap,Phase::Switch,Phase::Raid,Phase::Review};
    static Order From(size_t I)
    {
        if (I>=Codes.size()) return {};
        if (I<2) return {I ? Phase::Scan:Phase::Call,0,false};
        if (I==2) return {Phase::Clue,0,true};
        if (I<5) return {Phase::Choice,0,I==4};
        I-=5;
        return {Later[I/4],1+int(I%2),bool(I&2)};
    }
    int Code() const
    {
        for (size_t I=0;I<Codes.size();++I) if (*this==From(I)) return int(I);
        return -1;
    }
    bool Valid(const Reading& B) const {return B.Page==90 && Code()>=0;}
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        return Valid(B) ? std::string("90")+Codes[Code()]+B.Encode():Prior;
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("90"))
        {
            if (S.size()<=3 || S.size()>128) return false;
            Next=From(Codes.find(S[2]));
            Reading R;
            if (!Next.Active() || !R.Decode(S.substr(3)) || !Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;
        return true;
    }
};
inline int Shore(const Reading& B)
{
    if (!B.Extra(89)) return B.First(89) ? 1:2;
    return B.PortWitness && B.Choice[87]==2 && B.Choice[88]==2 ? 4:3;
}
struct Take : Order
{
    bool Roma=false;
    int Rescue=0,Sample=0;
    double T=0.,Clock=0.,Hint=0.,Held=0.;
    // Снимаем пики прямо с отправленного в очередь стерео, по 50 мс.
    // В журнал они не попадают. У каждой записи свой масштаб.
    std::array<float,60> Peaks{};
    void Analyse(std::span<const int16_t> Audio)
    {
        Peaks.fill(0.f);
        if (Now!=Phase::Scan || Audio.size()!=3*48000*2) return;
        const size_t Span=Audio.size()/Peaks.size();
        for (size_t I=0;I<Peaks.size();++I)
            for (auto SampleValue:Audio.subspan(I*Span,Span))
                Peaks[I]=std::max(Peaks[I],std::abs(float(SampleValue)));
        const float Top=*std::max_element(Peaks.begin(),Peaks.end());
        if (Top>0.f) for (auto& Peak:Peaks) Peak/=Top;
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Call:return 6;
        case Phase::Clue:return 2;
        case Phase::Message:return 3;
        case Phase::Trap:case Phase::Raid:return 4;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    bool Waiting() const {return Active() && !Parts();}
    Word Say(int I) const {return Cue(Now,I,Rescue,Roma,Heard,Pick);}
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Active();}
    static constexpr int WashSeconds=6;
    int WashCycle() const {return Waiting() ? int(std::fmod(T+1.e-6,600.)/(Now==Phase::Scan ? 3:6)):0;}
    Order Progress() const {return {Now,Pick,Heard};}
    void Cut(Phase P)
    {
        Now=P;T=Hint=Held=0.;
        if (P<=Phase::Choice) Pick=0;
        if (P<=Phase::Scan) Heard=false;
        if (P!=Phase::Scan) Sample=0;
    }
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=90) return;
        Rescue=Shore(B);Roma=B.Extra(86);
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        Cut(Active() ? Now:Phase::Call);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(Waiting() ? .1:Seconds,Dt);
        Clock+=Step;
        Hint=std::max(0.,Hint-Step);
        const bool Act=E && !Digit && !Tab,Swap=Tab && !Digit && !E;
        if (Now==Phase::Scan)
        {
            if (!E && !Tab && (Digit==1 || Digit==2))
            {
                Sample=(Sample+(Digit==1 ? 2:1))%3;
                T=Hint=0.;Peaks.fill(0.f);
                return;
            }
            if (!E && !Tab && Digit==3) {Cut(Phase::Choice);return;}
            if (Act)
            {
                if (Sample==1 && T+1.e-6>=1.65) {Heard=true;Cut(Phase::Clue);return;}
                Hint=1.25;
            }
        }
        else if (Now==Phase::Choice && !E && !Tab && (Digit==1 || Digit==2))
        {
            Pick=Digit;Cut(Phase::Message);return;
        }
        else if ((Now==Phase::Pass || Ready()) && Swap) {Cut(Phase::Choice);return;}
        else if (Now==Phase::Pass)
        {
            Held=std::clamp(Held+Step*(Act ? 1.:-2.),0.,1.);
            if (Held+1.e-6>=1.) {Cut(Phase::Trap);return;}
        }
        else if (Now==Phase::Switch && Swap) {Cut(Phase::Raid);return;}
        T+=Step;
        if (Parts() && T+1.e-6>=Seconds*Parts()) Cut(Phase(int(Now)+1));
    }
};
}
