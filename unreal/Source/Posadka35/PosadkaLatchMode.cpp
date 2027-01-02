#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickLatch(float Dt)
{
    auto& V=Motel.Knock;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver && Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Decision(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{.Tab=Hit(EKeys::Tab)});
    const bool Act=Decision.Use,Back=Hit(EKeys::BackSpace);
    if (B.Page!=44 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && LatchOrder.Active()) {LatchOrder={};SaveChapters();return true;}
        if (Decision.Transfer)
        {
            if (CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act) return Decision.Conflict && CanPassKey();
        if (!ChapterRole() || !CanPassKey() ||
            !(PosadkaLatch::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaLatch::Road::Radius)) return false;
        Motel={};Motel.Number=44;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,LatchOrder);
        bLatchMissing=!StartStarlet();
        if (bLatchMissing) StopStarlet();
        else if (V.Audible()) LatchSound(V.Sound(),V.Neighbour);
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const bool Replay=Decision.Retry;
    const int Pick=Decision.Pick;
    const bool Accept=V.Ready() && Act;
    const auto Was=V.Now;
    if (Replay) {StopWallSound();StopLatchSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==LatchOrder && B.Record(V.Pick,true))
    {
        StopStarlet();LatchOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=LatchOrder)
    {
        LatchOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now!=Was || Replay)
    {
        if (Was==PosadkaLatch::Phase::Replay) StopWallSound();
        if (V.Now==PosadkaLatch::Phase::Replay)
            WallSound(V.Edited ? PosadkaWall::Event::Edit:PosadkaWall::Event::Full);
        if (V.Audible()) LatchSound(V.Sound(),V.Neighbour);
        else StopLatchSound();
    }
    return true;
}
