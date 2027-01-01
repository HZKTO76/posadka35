// №91. Максимальная запись на входе — 125 байт. При возобновлении
// перематываем текущую фразу к началу фазы, сохраняем принятый ритм.
#pragma once
#include "PosadkaDeskCues.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaDesk
{
using PosadkaChapters::Reading;
using PosadkaChapters::WallReply;
struct Order
{
    Phase Now=Phase::Idle;
    int Pick=0;
    bool Matched=false;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool WantsFriend() const {return true;}
    bool operator==(const Order&) const=default;
    inline static constexpr std::string_view Codes="ABCDEFGHIJKLMNOPQRSTU";
    inline static constexpr Phase Later[]={Phase::Answer,Phase::Paper,Phase::Exit,Phase::Review};
    static Order From(size_t I)
    {
        if (I>=Codes.size()) return {};
        if (!I) return {Phase::Entry};
        if (I<=2) return {Phase::Choice,0,I==2};
        if (I==3 || I==20) return {Phase::Copy,0,I==20};
        I-=4;
        return {Later[I/4],I%4==3 ? 1:1+int(I%4),I%4==3};
    }
    int Code() const
    {
        for (size_t I=0;I<Codes.size();++I) if (*this==From(I)) return int(I);
        return -1;
    }
    bool Valid(const Reading& B) const
    {
        return B.Page==91 && Code()>=0 && (!Matched || B.CanReply()) &&
            ((Pick!=3 && Now!=Phase::Copy) || B.HasLawyerCall());
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        return Valid(B) ? std::string("91")+Codes[Code()]+B.Encode():Prior;
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("91"))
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
struct Take:Order
{
    bool Called=false,CopyHeld=false,Roma=false,Rhythm=false,Starlet=false;
    WallReply Reply;
    int SoundCue=0;
    double T=0.,Clock=0.,Turn=0.,Hint=0.,SinceStrike=1.;
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:return 6;
        case Phase::Copy:case Phase::Exit:return 3;
        case Phase::Answer:return 4;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    bool Waiting() const {return Active() && !Parts();}
    Word Say(int I) const {return Cue(Now,I,Pick,Matched,Roma,Called,Starlet);}
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool Talking() const
    {
        if (!Audible()) return false;
        if (Now==Phase::Entry && !Part()) return T+1.e-6<2.3;
        if (Now==Phase::Answer && Pick==1 && !Matched && !Part()) return T+1.e-6>=.7;
        return true;
    }
    bool HasSound() const {return Active();}
    static constexpr int WashSeconds=6;
    int WashCycle() const {return Waiting() ? int(std::fmod(T+1.e-6,600.)/WashSeconds):0;}
    Order Progress() const {return {Now,Pick,Matched};}
    bool CanPlay() const
    {
        using S=WallReply::State;
        return Now==Phase::Choice && CopyHeld && Reply.Now!=S::Example && Reply.Now!=S::First;
    }
    void Cut(Phase P)
    {
        // Прослушивание после ответа не заставляет повторять стук.
        const bool Keep=Matched && ((Now==Phase::Choice && P==Phase::Copy) ||
            (Now==Phase::Copy && P==Phase::Choice));
        Now=P;T=Hint=0.;SinceStrike=1.;Reply={};SoundCue=0;
        Turn=P==Phase::Exit || P==Phase::Review ? 1.:0.;
        if (P<=Phase::Copy) {Pick=0;Matched=Keep;}
        if (Keep && P==Phase::Choice) Reply.Now=WallReply::State::Matched;
    }
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=91) return;
        Called=B.First(90);CopyHeld=B.HasLawyerCall();Roma=B.Extra(86);
        Rhythm=B.CanReply();Starlet=B.Extra(29);
        if (!O.Valid(B)) {Cut(Phase::Entry);return;}
        Cut(O.Now);Pick=O.Pick;Matched=O.Matched;
        if (Matched && Now==Phase::Choice) Reply.Now=WallReply::State::Matched;
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false,bool Enter=false)
    {
        SoundCue=0;
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        // В речи таймер идёт вместе со звуком даже на длинном кадре.
        // Для жеста и ритма один кадр не заменяет удержание.
        const double Step=std::min(Waiting() ? .1:Seconds,Dt);
        Clock+=Step;SinceStrike+=Step;Hint=std::max(0.,Hint-Step);
        const bool Single=int(Digit!=0)+int(E)+int(Tab)+int(Enter)==1;
        if (Now==Phase::Choice)
        {
            if (Single && Digit>=1 && Digit<=3)
            {
                if (Digit!=3 || CopyHeld)
                {
                    Pick=Digit;Matched=Digit==1 && Reply.Matched();Cut(Phase::Answer);
                    return;
                }
                Hint=1.2;
            }
            if (Single && Enter && CanPlay()) {Cut(Phase::Copy);return;}
            if (Rhythm)
            {
                SoundCue=Reply.Step(Step,Single && E);
                if (SoundCue>=2) SinceStrike=0.;
                Matched=Reply.Matched();
            }
        }
        else if (Now==Phase::Copy && Single && Enter) {Cut(Phase::Choice);return;}
        else if ((Now==Phase::Paper || Ready()) && Single && Tab) {Cut(Phase::Choice);return;}
        else if (Now==Phase::Paper)
        {
            Turn=std::clamp(Turn+Step*(Single && E ? 1.:-2.),0.,1.);
            if (Turn+1.e-6>=1.) {Cut(Phase::Exit);return;}
        }
        T+=Step;
        if (Parts() && T+1.e-6>=Seconds*Parts())
            Cut(Now==Phase::Entry || Now==Phase::Copy ? Phase::Choice:
                Now==Phase::Answer ? Phase::Paper:Phase::Review);
    }
};
}
