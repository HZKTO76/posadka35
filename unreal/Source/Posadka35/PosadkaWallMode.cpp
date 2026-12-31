#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickWall(float Dt)
{
    auto& V=Motel.Dub;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Act=Hit(EKeys::E),Back=Hit(EKeys::BackSpace);
    if (B.Page!=43 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && WallOrder.Active()) {WallOrder={};SaveChapters();return true;}
        if (Hit(EKeys::Tab))
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaWall::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaWall::Road::Radius)) return false;
        Motel={};Motel.Number=43;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,WallOrder);
        bWallMissing=!StartStarlet();
        if (bWallMissing) StopStarlet();
        else if (V.Audible()) WallSound(V.Sound());
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const bool Replay=Hit(EKeys::R);
    const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:Hit(EKeys::Three) ? 3:0;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopWallSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==WallOrder && B.Record(1,true))
    {
        B.ShortCut=V.Pick==2;
        StopStarlet();WallOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=WallOrder)
    {
        WallOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now!=Was || Replay)
    {
        if (V.Audible()) WallSound(V.Sound());
        else StopWallSound();
    }
    return true;
}
