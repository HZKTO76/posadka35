#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaRotorGuide.h"
#include "PosadkaHero.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickRotor(float Dt)
{
    auto& B=Chapters.Book;
    auto& V=Motel.Rotor;
    auto& O=RotorOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=88 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Key(EKeys::I) || Key(EKeys::F) ||
        Key(EKeys::G) || Key(EKeys::M) || Key(EKeys::PageDown) || Key(EKeys::F6))
    {
        if (!V.Active()) return B.Page==88 && Key(EKeys::Tab) && (Key(EKeys::M) ||
            Key(EKeys::I) || Key(EKeys::G) || Key(EKeys::E) || Key(EKeys::BackSpace) ||
            Key(EKeys::One) || Key(EKeys::Two) || Key(EKeys::Three));
        StopStarlet();
        return true;
    }
    const bool Back=Key(EKeys::BackSpace),Tab=Key(EKeys::Tab),E=Key(EKeys::E),R=Key(EKeys::R);
    const auto Digit=[&](const FKey& K)
    {
        return Key(K) || (V.Now==PosadkaRotor::Phase::Hover && Driver->IsInputKeyDown(K));
    };
    const bool One=Digit(EKeys::One),Two=Digit(EKeys::Two),Three=Digit(EKeys::Three);
    const int N=int(One)+int(Two)+int(Three)>1 ? -1:One ? 1:Two ? 2:Three ? 3:0;
    const bool Act=E && !Back && !Tab && !R && !N;
    const bool Pass=Tab && !Back && !E && !R && !N;
    const bool Replay=R && !Back && !Tab && !E && !N;
    const bool Partner=Story.Lead==PosadkaStory::Hero::Utyug;
    if (!V.Active())
    {
        if (Tab)
        {
            if (Pass && CanPassKey()) PassKey();
            return true;
        }
        if (Back && !E && !N && !R && O.Active() && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        const auto At=Car->GetActorLocation();
        if (Back || !Act || Partner || !ChapterRole() || !CanPassKey() ||
            !(PosadkaRotor::Distance(.01*At.X,.01*At.Y)<=PosadkaRotor::Radius)) return false;
        Motel={};Motel.Number=88;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bRotorMissing=!StartStarlet();
        if (bRotorMissing) StopStarlet();
        else
        {
            if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
            RotorSound();
        }
        return true;
    }
    if (Partner || (Back && !Tab && !E && !R && !N)) {StopStarlet();return true;}
    // Защитная пауза в конце очереди приостанавливает часы, но не явный повтор.
    if (!Replay && (!std::isfinite(Dt) || Dt<=0.f)) return true;
    const auto Was=V.Now;
    const int Wash=V.WashCycle();
    const bool Accept=V.Ready() && Act;
    if (Replay) {StopRotorSound();V.Begin(B,{});}
    else if (!Accept)
    {
        const bool Mixed=(Back || R || Tab || E) && N;
        V.Advance(Dt,Mixed ? -1:N,Act,Pass);
    }
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Ready() && B.Record(V.Pick,true))
    {
        StopStarlet();O={};SaveChapters();
        return true;
    }
    // Пишем контрольную точку до запуска следующей очереди звука.
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if ((V.Now!=Was || Replay || V.WashCycle()!=Wash) && V.HasSound())
        RotorSound();
    if (Was==PosadkaRotor::Phase::Hover && V.Now==PosadkaRotor::Phase::Call) RotorCue();
    return true;
}
