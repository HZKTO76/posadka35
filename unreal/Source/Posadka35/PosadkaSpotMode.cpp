#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickSpot(float Dt)
{
    using PosadkaSpot::Phase;
    auto& V=Motel.Spot;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Act=Hit(EKeys::E),Back=Hit(EKeys::BackSpace);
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
        if (Hit(EKeys::Tab))
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto DKPose=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaSpot::Distance(.01*DKPose.X,.01*DKPose.Y)<=PosadkaSpot::Road::Radius)) return false;
        Motel={};Motel.Number=36;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,SpotOrder);
        bSpotMissing=!StartStarlet();
        if (bSpotMissing) StopStarlet();
        else SpotSound(V.Sound());
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const bool Replay=Hit(EKeys::R);
    const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:0;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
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
    return true;
}
