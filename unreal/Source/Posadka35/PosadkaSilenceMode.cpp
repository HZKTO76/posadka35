#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickSilence(float Dt)
{
    namespace X=PosadkaSilence;
    auto& B=Chapters.Book;
    auto& V=Motel.Silence;
    auto& O=SilenceOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=76 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Key(EKeys::I) || Key(EKeys::F) ||
        Key(EKeys::G) || Key(EKeys::M) || Key(EKeys::PageDown) || Key(EKeys::F6))
    {
        if (!V.Active()) return false;
        StopStarlet();
        return true;
    }
    const bool Back=Key(EKeys::BackSpace),Tab=Key(EKeys::Tab),E=Key(EKeys::E),R=Key(EKeys::R);
    const bool One=Key(EKeys::One),Two=Key(EKeys::Two),Three=Key(EKeys::Three);
    const int N=int(One)+int(Two)+int(Three)>1 ? -1:One ? 1:Two ? 2:Three ? 3:0;
    const bool Act=E && !Tab && !R && !N;
    const bool Pass=Tab && !E && !R && !N;
    const bool Replay=R && !Tab && !E && !N;
    const bool Tsarev=Story.Lead==PosadkaStory::Hero::Tsarev;
    if (!V.Active())
    {
        if (Tab)
        {
            if (Pass && !Back && CanPassKey()) PassKey();
            return true;
        }
        if (Back && !E && !N && !R && O.Active() && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        const auto At=Car->GetActorLocation();
        if (Back || !Act || !Tsarev || !CanPassKey() ||
            !(X::Distance(.01*At.X,.01*At.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=76;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bSilenceMissing=!StartStarlet();
        if (bSilenceMissing) StopStarlet();
        else if (V.HasSound()) SilenceSound();
        return true;
    }
    if (V.Now==X::Phase::Choice && (Key(EKeys::Enter) || (Back && (E || R || Tab || N)))) return true;
    if (Back || !Tsarev) {StopStarlet();return true;}
    // Защитная пауза в конце очереди приостанавливает часы, но не явный повтор.
    if (!Replay && (!std::isfinite(Dt) || Dt<=0.f)) return true;
    const auto Was=V.Now;
    const int Previous=V.Monitor;
    const int Wash=V.WashCycle();
    const double Warn=V.Warning;
    const bool Accept=V.Ready() && Act;
    const bool Held=Was==X::Phase::Listen && Driver->IsInputKeyDown(EKeys::E);
    if (Replay) {StopSilenceSound();V.Begin(B,{});}
    else if (!Accept)
    {
        const bool Mixed=(R || Tab || E || Held) && N;
        V.Advance(Dt,Mixed ? -1:N,Act || (Held && !Tab && !R && !N),Pass);
    }
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Pick && B.Record(O.Pick,true))
    {
        B.KeyEcho=O.Marked;B.PrivateWords=O.PrivateWords;
        StopStarlet();O={};SaveChapters();
        return true;
    }
    if ((V.Now!=Was || Replay || V.Monitor!=Previous || V.WashCycle()!=Wash) && V.HasSound())
        SilenceSound();
    if (V.Now==X::Phase::Listen)
    {
        if (V.Warning>Warn) SilenceReject();
        SilenceGain(V.Gain());
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    return true;
}
