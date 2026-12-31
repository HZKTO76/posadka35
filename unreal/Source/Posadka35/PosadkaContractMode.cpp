#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickContract(float Dt)
{
    auto& V=Motel.Contract;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Switching=Hit(EKeys::Tab);
    const bool Act=!Switching && Hit(EKeys::E),Back=Hit(EKeys::BackSpace);
    if (B.Page!=49 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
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
    const bool Replay=!Switching && Hit(EKeys::R);
    const int Pick=Switching ? 0:Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:Hit(EKeys::Three) ? 3:0;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopContractSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act);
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
