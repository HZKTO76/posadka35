#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaHero.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickRelay(float Dt)
{
    namespace X=PosadkaRelay;
    using P=X::Phase;
    auto& B=Chapters.Book;
    auto& V=Motel.Relay;
    auto& O=RelayOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Back=Key(EKeys::BackSpace),Enter=Key(EKeys::Enter);
    const int Exit=int(Key(EKeys::F))+int(Key(EKeys::G))+int(Key(EKeys::M))+
        int(Key(EKeys::F6))+int(Key(EKeys::PageDown))+int(Key(EKeys::I));
    const int Other=Exit+int(Back)+int(Enter);
    const PosadkaChapters::EarlyChoice Controls(Key(EKeys::One),Key(EKeys::Two),Key(EKeys::Three),
        Key(EKeys::E),Key(EKeys::R),Other!=0,{.Tab=Key(EKeys::Tab)});
    const bool Conflict=Controls.Conflict || Other>1;
    if (B.Page!=71 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || (Exit && !Conflict))
    {
        if (!V.Active()) return false;
        StopStarlet();
        return true;
    }
    const bool Tsarev=Story.Lead==PosadkaStory::Hero::Tsarev;
    if (!V.Active())
    {
        if (Conflict) return true;
        if (Controls.Transfer)
        {
            if (CanPassKey()) PassKey();
            return true;
        }
        if (Back && O.Active() && Tsarev && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        const auto At=Car->GetActorLocation();
        if (!Controls.Use || !Tsarev || !CanPassKey() ||
            !(X::Distance(.01*At.X,.01*At.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=71;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bRelayMissing=!StartStarlet();
        if (bRelayMissing) StopStarlet();
        else if (V.Parts() || V.Now==P::Listen) RelaySound();
        return true;
    }
    if ((Back && !Conflict) || !Tsarev) {StopStarlet();return true;}
    if (!std::isfinite(Dt) || Dt<=0.f) return true;
    const auto Was=V.Now;
    const bool Accept=V.Ready() && Controls.Use;
    if (Controls.Retry) {StopRelaySound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Controls.Pick,Controls.Use,Controls.Transfer);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Pick && B.Record(O.Pick,true))
    {
        B.RadioMark=!O.Assisted;
        StopStarlet();O={};SaveChapters();
        return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (V.Now!=Was || Controls.Retry)
    {
        if (V.Parts() || V.Now==P::Listen) RelaySound();
        else StopRelaySound();
    }
    return true;
}
