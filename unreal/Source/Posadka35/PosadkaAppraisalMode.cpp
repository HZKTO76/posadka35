#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickAppraisal(float Dt)
{
    auto& V=Motel.Appraisal;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Act=Hit(EKeys::E),Back=Hit(EKeys::BackSpace);
    if (B.Page!=39 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && AppraisalOrder.Active()) {AppraisalOrder={};SaveChapters();return true;}
        if (Hit(EKeys::Tab))
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaAppraisal::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaAppraisal::Road::Radius)) return false;
        Motel={};Motel.Number=39;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,AppraisalOrder);
        bAppraisalMissing=!StartStarlet();
        if (bAppraisalMissing) StopStarlet();
        else if (V.Audible()) AppraisalSound(V.Sound());
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const bool Replay=Hit(EKeys::R);
    const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:Hit(EKeys::Three) ? 3:0;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopAppraisalSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Pick==AppraisalOrder.Pick && B.Record(V.Pick,true))
    {
        B.ScaleMark=V.Step==2;
        StopStarlet();AppraisalOrder={};SaveChapters();
        return true;
    }
    if (V.Pick!=AppraisalOrder.Pick || V.Step!=AppraisalOrder.Step)
    {
        AppraisalOrder=V.Progress();
        SaveChapters();
    }
    if ((V.Now!=Was || Replay) && V.Audible()) AppraisalSound(V.Sound());
    return true;
}
