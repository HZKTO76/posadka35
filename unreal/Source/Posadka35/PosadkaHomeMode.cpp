#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickHome(float Dt)
{
    using PosadkaHome::Event;
    auto& B=Chapters.Book;
    auto& V=Motel.Home;
    const auto Hit=[this](const FKey& K){return Driver && Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Decision(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{.Tab=Hit(EKeys::Tab)});
    const bool Act=Decision.Use,Back=Hit(EKeys::BackSpace);
    const bool Leave=Hit(EKeys::I) || Hit(EKeys::PageDown) || Hit(EKeys::F) || Hit(EKeys::F6) ||
        Hit(EKeys::M) || Hit(EKeys::G);
    if (B.Page!=34 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Leave)
    {
        if (V.Active()) {StopStarlet();return true;}
        if (ReturnRide.Turning || ReturnRide.Stalled) {ReturnRide={};StopHomeSound();}
        return false;
    }
    if (V.Active())
    {
        if (Back) {StopStarlet();return true;}
        const bool Replay=Decision.Retry;
        const auto Was=V.Now;
        const int Pick=Decision.Pick;
        const bool Accept=Act && V.Confirm();
        if (Replay) {StopHomeSound();V.Begin(B,ReturnRide.Fired);}
        else if (!Accept) V.Step(Dt,Pick,Act);
        Motel.T=V.T;Motel.Clock=V.Clock;
        if (!UpdateStarlet()) {StopStarlet();return true;}
        if (Accept && B.Record(V.Choice,true))
        {
            StopStarlet();
            ReturnRide={};SaveChapters();
        }
        else if ((V.Now!=Was || Replay) && V.Audible()) HomeSound(V.Cue());
        else if (Was==PosadkaHome::Phase::Miss && V.Now==PosadkaHome::Phase::Plan) StopHomeSound();
        return true;
    }
    if (Back && ReturnRide.Active())
    {
        const bool Saved=ReturnRide.Fired!=0;
        ReturnRide={};StopHomeSound();
        if (Saved) SaveChapters();
        return true;
    }
    const auto At=Car->GetActorLocation();
    const bool AtStop=ReturnRide.Distance(B,.01*At.X,.01*At.Y)<=PosadkaHome::Road::Radius;
    if (ReturnRide.Turning || ReturnRide.Stalled)
    {
        if (!AtStop || !CanPassKey() || Decision.Retry) {ReturnRide={};StopHomeSound();return false;}
        if (ReturnRide.Turning)
        {
            ReturnRide.Turn(Dt,Act);
            if (ReturnRide.Stalled) HomeSound(Event::Miss);
            else if (ReturnRide.Fired) SaveChapters();
        }
        else if (Act) {ReturnRide.Begin();HomeSound(Event::Start);}
        else if (Decision.Transfer && PassKey())
        {
            ReturnRide.Stalled=false;ReturnRide.Fired=2;
            HomeSound(Event::Start);SaveChapters();
        }
        return true;
    }
    if (Decision.Transfer)
    {
        if (CanPassKey()) PassKey();
        return true;
    }
    if (!Act) return Decision.Conflict && CanPassKey() && (AtStop || ReturnRide.Active());
    if (!AtStop || !CanPassKey()) return false;
    if (!ReturnRide.Fired)
    {
        ReturnRide.Begin();HomeSound(Event::Start);
    }
    else
    {
        Motel={};Motel.Number=34;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,ReturnRide.Fired);
        if (!StartStarlet()) StopStarlet();
        else HomeSound(V.Cue());
    }
    return true;
}
