#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickDuet(float Dt)
{
    auto& V=Motel.Showcase;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Act=Hit(EKeys::E),Back=Hit(EKeys::BackSpace);
    if (B.Page!=41 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && DuetOrder.Active()) {DuetOrder={};SaveChapters();return true;}
        if (Hit(EKeys::Tab))
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaDuet::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaDuet::Road::Radius)) return false;
        Motel={};Motel.Number=41;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,DuetOrder,Story.Lead==PosadkaStory::Hero::Utyug);
        bDuetMissing=!StartStarlet();
        if (bDuetMissing) StopStarlet();
        else if (V.Audible()) DuetSound(V.Sound());
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const bool Replay=Hit(EKeys::R);
    const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:Hit(EKeys::Three) ? 3:0;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopDuetSound();V.Begin(B,{},Story.Lead==PosadkaStory::Hero::Utyug);}
    else if (!Accept) V.Advance(Dt,Pick,Act);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Edit && V.Progress()==DuetOrder && B.Record(V.Pick,true))
    {
        B.JointCall=V.Edit==1;
        StopStarlet();DuetOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=DuetOrder)
    {
        DuetOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now!=Was || Replay)
    {
        if (V.Audible()) DuetSound(V.Sound());
        else StopDuetSound();
    }
    return true;
}
