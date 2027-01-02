#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickWarm(float Dt)
{
    auto& V=Motel.Warm;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver && Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Decision(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{.Tab=Hit(EKeys::Tab)});
    const bool Act=Decision.Use,Back=Hit(EKeys::BackSpace);
    if (B.Page!=37 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && WarmOrder.Active()) {WarmOrder={};SaveChapters();return true;}
        if (Decision.Transfer)
        {
            if (CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act) return Decision.Conflict && CanPassKey();
        if (!ChapterRole() || !CanPassKey() ||
            !(PosadkaWarm::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaWarm::Road::Radius)) return false;
        Motel={};Motel.Number=37;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,WarmOrder);
        bWarmMissing=!StartStarlet();
        if (bWarmMissing) StopStarlet();
        else WarmSound(V.Sound());
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const bool Replay=Decision.Retry;
    const int Pick=Decision.Pick;
    const bool Accept=V.Ready() && Act;
    const auto Was=V.Now;
    if (Replay) {StopWarmSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Pick==WarmOrder.Pick && B.Record(V.Pick,true))
    {
        StopStarlet();WarmOrder={};SaveChapters();
        return true;
    }
    if (V.Pick!=WarmOrder.Pick) {WarmOrder.Pick=V.Pick;SaveChapters();}
    if ((V.Now!=Was || Replay) && V.Audible()) WarmSound(V.Sound());
    else if (Was==PosadkaWarm::Phase::Miss && V.Now==PosadkaWarm::Phase::Choose) StopWarmSound();
    return true;
}
