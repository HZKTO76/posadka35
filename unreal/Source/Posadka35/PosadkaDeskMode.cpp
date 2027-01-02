#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaPardonGuide.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickDesk(float Dt)
{
    using P=PosadkaDesk::Phase;
    auto& B=Chapters.Book;
    auto& V=Motel.Desk;
    auto& O=DeskOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=91 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Key(EKeys::I) || Key(EKeys::F) ||
        Key(EKeys::G) || Key(EKeys::M) || Key(EKeys::PageDown) || Key(EKeys::F6))
    {
        if (!V.Active()) return B.Page==91 && Key(EKeys::Tab) && (Key(EKeys::M) ||
            Key(EKeys::I) || Key(EKeys::Enter) || Key(EKeys::G) || Key(EKeys::E) || Key(EKeys::BackSpace) ||
            Key(EKeys::One) || Key(EKeys::Two) || Key(EKeys::Three));
        StopStarlet();
        return true;
    }
    const bool Back=Key(EKeys::BackSpace),Tab=Key(EKeys::Tab),E=Key(EKeys::E),R=Key(EKeys::R);
    const bool Enter=Key(EKeys::Enter);
    const bool One=Key(EKeys::One),Two=Key(EKeys::Two),Three=Key(EKeys::Three);
    const bool Hold=V.Now==P::Paper && Driver->IsInputKeyDown(EKeys::E);
    const bool Act=E || Hold;
    const bool Single=int(One)+int(Two)+int(Three)+int(Act)+int(Back)+int(Tab)+int(R)+int(Enter)==1;
    const int N=Single ? (One ? 1:Two ? 2:Three ? 3:0):0;
    const bool Replay=Single && R;
    const bool Partner=Story.Lead==PosadkaStory::Hero::Utyug;
    if (!V.Active())
    {
        if (Tab)
        {
            if (Single && CanPassKey()) PassKey();
            return true;
        }
        if (Single && Back && O.Active() && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        const auto At=Car->GetActorLocation();
        if (!Single || !Act || !Partner || !CanPassKey() ||
            !(PosadkaPardon::Distance(.01*At.X,.01*At.Y)<=PosadkaPardon::Radius)) return false;
        Motel={};Motel.Number=91;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bDeskMissing=!StartStarlet();
        if (bDeskMissing) StopStarlet();
        else
        {
            if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
            DeskSound();
        }
        return true;
    }
    // Переход от стола к соседней камере меняет только план, без передачи ключей.
    if (!Partner || (Single && Back)) {StopStarlet();return true;}
    if (!Replay && (!std::isfinite(Dt) || Dt<=0.f)) return true;
    const auto Was=V.Now;
    const int Wash=V.WashCycle();
    const bool Accept=V.Ready() && Single && Act;
    if (Replay) V.Begin(B,{});
    else if (!Accept) V.Advance(Dt,N,Single && Act,Single && Tab,Single && Enter);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Ready() && B.Record(V.Pick,true))
    {
        B.Answered=V.Pick==1 && V.Matched;
        StopStarlet();O={};SaveChapters();
        if (B.Answered) SpoolKnockSound(3);
        return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (Was==P::Choice && (V.Now!=Was || Replay)) StopSpoolSound();
    if (Was!=V.Now || Replay || V.WashCycle()!=Wash) DeskSound();
    if (V.ImpactCue) SpoolKnockSound(V.ImpactCue);
    return true;
}
