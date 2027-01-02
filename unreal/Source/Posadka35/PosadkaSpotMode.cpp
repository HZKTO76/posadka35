#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickSpot(float Dt)
{
    using PosadkaSpot::Phase;
    auto& V=Motel.Spot;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver && Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Decision(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{.Tab=Hit(EKeys::Tab)});
    const bool Act=Decision.Use,Back=Hit(EKeys::BackSpace);
    if (B.Page!=36 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && SpotOrder.Active()) {SpotOrder={};SaveChapters();return true;}
        if (Decision.Transfer)
        {
            if (CanPassKey()) PassKey();
            return true;
        }
        const auto DKPose=Car->GetActorLocation();
        if (!Act) return Decision.Conflict && CanPassKey();
        if (!ChapterRole() || !CanPassKey() ||
            !(PosadkaSpot::Distance(.01*DKPose.X,.01*DKPose.Y)<=PosadkaSpot::Road::Radius)) return false;
        Motel={};Motel.Number=36;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,SpotOrder);
        bSpotMissing=!StartStarlet();
        if (bSpotMissing) StopStarlet();
        else SpotSound(V.Sound());
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const bool Replay=Decision.Retry;
    const int Pick=Decision.Pick;
    const bool Accept=V.Ready() && Act;
    const auto Was=V.Now;
    if (Replay) {StopSpotSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Pick==SpotOrder.Pick && B.Record(V.Pick,true))
    {
        StopStarlet();SpotOrder={};SaveChapters();
        return true;
    }
    if (V.Pick!=SpotOrder.Pick) {SpotOrder.Pick=V.Pick;SaveChapters();}
    if ((V.Now!=Was || Replay) && V.Audible()) SpotSound(V.Sound());
    else if (Was==Phase::Miss && V.Now==Phase::Choose) StopSpotSound();
    return true;
}
