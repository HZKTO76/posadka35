#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickContract(float Dt)
{
    auto& V=Motel.Contract;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{.Tab=Hit(EKeys::Tab)});
    const bool Switching=Controls.Transfer,Act=Controls.Use,Back=Hit(EKeys::BackSpace);
    if (B.Page!=49 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        // В машине только одиночный Backspace может сбросить сохранённую сцену.
        const bool MixedBack=Back && (Switching || Act || Controls.Pick || Controls.Retry || Hit(EKeys::Enter));
        if ((Controls.Conflict || MixedBack) && CanPassKey()) return true;
        if (Back && ContractOrder.Active() && CanPassKey()) {ContractOrder={};SaveChapters();return true;}
        if (Switching)
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaContract::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaContract::Radius)) return false;
        Motel={};Motel.Number=49;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,ContractOrder);
        bContractMissing=!StartStarlet();
        if (bContractMissing) StopStarlet();
        else if (V.Audible()) ContractSound();
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    // Tab не меняет исполнителя и не останавливает ход сцены.
    const bool Replay=Controls.Retry;
    const int Pick=Controls.Pick;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopContractSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act,VoiceTail.Held>0.);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==ContractOrder && B.Record(V.Pick,true))
    {
        B.Waiver=V.Stamped;
        StopStarlet();ContractOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=ContractOrder)
    {
        ContractOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now!=Was || Replay)
    {
        if (V.Audible()) ContractSound();
        else StopContractSound();
    }
    return true;
}
