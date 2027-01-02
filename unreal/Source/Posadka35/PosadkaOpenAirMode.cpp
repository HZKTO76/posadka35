#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickOpenAir(float Dt)
{
    auto& V=Motel.Concert;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver && Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{.Tab=Hit(EKeys::Tab)});
    const bool Switching=Controls.Transfer;
    const bool Act=Controls.Use,Back=Hit(EKeys::BackSpace);
    if (B.Page!=48 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && ConcertOrder.Active() && CanPassKey()) {ConcertOrder={};SaveChapters();return true;}
        if (Controls.Conflict && CanPassKey()) return true;
        if (Switching)
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaOpenAir::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaOpenAir::Radius)) return false;
        Motel={};Motel.Number=48;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,ConcertOrder);
        bConcertMissing=!StartStarlet();
        if (bConcertMissing) StopStarlet();
        else if (V.Audible() || V.Now==PosadkaOpenAir::Phase::Review) OpenAirSound();
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    // Tab не меняет исполнителя и не останавливает ход музыки.
    const bool Replay=Controls.Retry;
    const int Pick=Controls.Pick;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopOpenAirSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==ConcertOrder && B.Record(V.Pick,true))
    {
        B.BothNamed=V.Deal==1;
        StopStarlet();ConcertOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=ConcertOrder)
    {
        ConcertOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now!=Was || Replay)
    {
        if (V.Audible() || V.Now==PosadkaOpenAir::Phase::Review) OpenAirSound();
        else StopOpenAirSound();
    }
    return true;
}
