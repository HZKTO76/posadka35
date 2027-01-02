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
inline double Fade(double T,double A,double B)
{
    const double K=std::clamp((T-A)/(B-A),0.,1.);
    return K*K*(3.-2.*K);
}
inline double Peak(double T,double A,double B,double C,double D)
{
    return Fade(T,A,B)*(1.-Fade(T,C,D));
}
struct Take:Order
{
    bool Called=false,CopyHeld=false,Roma=false,Rhythm=false,Starlet=false;
    WallReply Reply;
    // SoundCue сообщает результат ввода в этот такт. ImpactCue звучит на
    // контакте пальцев с трубой. Оба относятся только к текущей попытке.
    int SoundCue=0,ImpactCue=0;
    int Strike=0,PendingPick=0;
    bool PendingCopy=false;
    bool LateMiss=false;
    static constexpr double Downswing=.1,Rebound=.144;
    double T=0.,Clock=0.,Turn=0.,Hint=0.,SinceStrike=1.;
    // Turn определяет ввод и момент перехода. При реверсе гасятся
    // только смещение и скорость бумаги относительно этой шкалы.
    double SheetOffset=0.,SheetRate=1.;
    // Состояние рук на последней показанной позе, в долях пути к предмету.
    // При отмене прослушивания в середине движения берём текущую долю.
    double FromPipe=0.,FromPhone=0.,FromSheet=0.,FromEdge=0.;
    double PaperPosition() const
    {
        if (Now==Phase::Paper)
        {
            const double Free=Fade(std::min(Turn,1.-Turn),0.,.30);
            return Turn+SheetOffset*Free;
        }
        return Turn+FromSheet*(1.-Fade(T,.03,.76));
    }
    double EdgeReach() const
    {
        if (Now==Phase::Paper) return 1.;
        if (Now==Phase::Exit) return 1.-Fade(T,.08,.91);
        if (Now==Phase::Answer && T>10.) return Fade(T,10.69,12.);
        return FromEdge*(1.-Fade(T,0.,.53))*(1.-PipeReach());
    }
    bool ShowReply() const
    {
        return Now==Phase::Choice && Reply.Active() &&
            (!Reply.Matched() || (Strike==3 && SinceStrike<.72));
    }
    double PipeReach() const
    {
        if (Now==Phase::Choice && Reply.Active())
        {
            if (!Reply.Matched()) return 1.;
            if (Strike==3) return 1.-Fade(SinceStrike,.72,1.32);
        }
        if (Now==Phase::Answer && Pick==1 && !Matched)
        {
            // Без тренировки рука ещё у стола. Первый удар фонограммы
            // в 150 мс. Если уже держим кисть у трубы, не отводим её.
            const double Reach=FromPipe+(1.-FromPipe)*Fade(T,0.,.15);
            return Reach*(1.-Fade(T,.68,1.48));
        }
        return FromPipe*(1.-Fade(T,0.,.60));
    }
    double PhoneReach() const
    {
        const double Start=FromPhone*(1.-Fade(T,0.,.38));
        const double Reach=Now==Phase::Copy ?
            Peak(T,0.,.44,.57,1.31)+.39*Peak(T,6.34,6.96,7.58,8.62):
            Now==Phase::Answer && Pick==3 ? Peak(T,.14,.94,2.32,2.97):0.;
        return Reach+Start*(1.-Reach);
    }
    void MoveSheet(double Step,bool Held)
    {
        const double Rate=Held ? 1.:-2.;
        Turn=std::clamp(Turn+Step*Rate,0.,1.);
        if (!Turn) {SheetOffset=0.;SheetRate=1.;return;}
        // Критически затухающая пружина в системе движущейся цели.
        constexpr double K=18.;
        const double Speed=SheetRate-Rate;
        const double C=Speed+K*SheetOffset;
        const double W=std::exp(-K*Step);
        SheetOffset=(SheetOffset+C*Step)*W;
        SheetRate=Rate+(Speed-K*C*Step)*W;
    }
    void BeatHand(double Step)
    {
        if (SoundCue==1)
        {
            // Новый пример за стеной отменяет оба движения игрока.
            SinceStrike=1.;Strike=0;LateMiss=false;ImpactCue=1;
            return;
        }
        if (Strike && SinceStrike<0. && SinceStrike+Step>=-1.e-6)
        {
            // Даже на длинном кадре показываем касание вместе с ударом.
            SinceStrike=0.;
            ImpactCue=Strike;
        }
        else SinceStrike+=Step;
        // Слишком ранний повтор уже оценён как промах. Дадим кисти
        // завершить первый удар и отскочить, прежде чем показать срыв.
        if (SoundCue==4) LateMiss=true;
        if (SoundCue==2 || SoundCue==3 || (LateMiss && SinceStrike>=Rebound))
        {
            Strike=LateMiss ? 4:SoundCue;
            SinceStrike=-Downswing;
            LateMiss=false;
        }
    }
    // Не режем в другой план посередине удара. Дождёмся также
    // скольжения при промахе или первого отражения от стены при успехе.
    bool InFlight() const
    {
        return LateMiss || (Strike && SinceStrike<(Strike==4 ? .35:Strike==3 ? .411:Rebound));
    }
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
    Order Progress() const
    {
        // Если уйти во время отскока, продолжим с уже выбранной фазы.
        // Для этого достаточно прежних кодов, без сохранения таймера кисти.
        if (PendingPick) return {Phase::Answer,PendingPick,PendingPick==1 && Matched};
        if (PendingCopy) return {Phase::Copy,0,Matched};
        return {Now,Pick,Matched};
    }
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
        // При возврате по Tab отпускаем лист в фактическом положении.
        const bool Return=(Now==Phase::Paper && P==Phase::Choice) ||
            ((Now==Phase::Choice || Now==Phase::Copy) && (P==Phase::Choice || P==Phase::Copy || P==Phase::Answer));
        const double Edge=Return ? EdgeReach():0.;
        FromSheet=Return ? PaperPosition():0.;
        FromEdge=Edge;
        FromPipe=Return ? PipeReach():0.;
        FromPhone=Return ? PhoneReach():0.;
        PendingPick=0;PendingCopy=false;
        SheetOffset=0.;SheetRate=1.;
        Now=P;T=Hint=0.;SinceStrike=1.;Reply={};SoundCue=ImpactCue=Strike=0;LateMiss=false;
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
        SoundCue=ImpactCue=0;
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        // В речи таймер идёт вместе со звуком даже на длинном кадре.
        // Для жеста и ритма один кадр не заменяет удержание.
        const double Step=std::min(Waiting() ? .1:Seconds,Dt);
        Clock+=Step;Hint=std::max(0.,Hint-Step);
        const bool Single=int(Digit!=0)+int(E)+int(Tab)+int(Enter)==1;
        if (Now==Phase::Choice)
        {
            if (!PendingPick && !PendingCopy && Single)
            {
                if (Digit>=1 && Digit<=3)
                {
                    if (Digit!=3 || CopyHeld) PendingPick=Digit;
                    else Hint=1.2;
                }
                if (Enter && CanPlay()) PendingCopy=true;
            }
            if (Rhythm)
            {
                SoundCue=Reply.Step(Step,Single && E && !PendingPick && !PendingCopy);
                BeatHand(Step);
                Matched=Reply.Matched();
            }
            if (!InFlight())
            {
                if (PendingCopy) {Cut(Phase::Copy);return;}
                if (PendingPick)
                {
                    Pick=PendingPick;Matched=Pick==1 && Reply.Matched();
                    Cut(Phase::Answer);
                    return;
                }
            }
        }
        else if (Now==Phase::Copy && Single && Enter) {Cut(Phase::Choice);return;}
        else if ((Now==Phase::Paper || Ready()) && Single && Tab) {Cut(Phase::Choice);return;}
        else if (Now==Phase::Paper)
        {
            MoveSheet(Step,Single && E);
            if (Turn+1.e-6>=1.) {Cut(Phase::Exit);return;}
        }
        T+=Step;
        if (Parts() && T+1.e-6>=Seconds*Parts())
            Cut(Now==Phase::Entry || Now==Phase::Copy ? Phase::Choice:
                Now==Phase::Answer ? Phase::Paper:Phase::Review);
    }
};
}
