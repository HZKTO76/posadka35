#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickHome(float Dt)
{
    using PosadkaHome::Event;
    auto& B=Chapters.Book;
    auto& V=Motel.Home;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Act=Hit(EKeys::E),Back=Hit(EKeys::BackSpace);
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
        const bool Replay=Hit(EKeys::R);
        const auto Was=V.Now;
        const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:Hit(EKeys::Three) ? 3:0;
        const bool Accept=Act && V.Confirm() && !Pick && !Replay;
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
        if (!AtStop || !CanPassKey() || Hit(EKeys::R)) {ReturnRide={};StopHomeSound();return false;}
        if (ReturnRide.Turning)
        {
            ReturnRide.Turn(Dt,Act);
            if (ReturnRide.Stalled) HomeSound(Event::Miss);
            else if (ReturnRide.Fired) SaveChapters();
        }
        else if (Act) {ReturnRide.Begin();HomeSound(Event::Start);}
        else if (Hit(EKeys::Tab) && PassKey())
        {
            ReturnRide.Stalled=false;ReturnRide.Fired=2;
            HomeSound(Event::Start);SaveChapters();
        }
        return true;
    }
    if (Hit(EKeys::Tab))
    {
        if (CanPassKey()) PassKey();
        return true;
    }
    if (!Act || !AtStop || !CanPassKey() || Hit(EKeys::R)) return false;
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
