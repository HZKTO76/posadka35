#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickBusStop(float Dt)
{
    auto& V=Motel.BusStop;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Back=Hit(EKeys::BackSpace);
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter) || Back,{.Tab=Hit(EKeys::Tab)});
    const bool Switching=Controls.Transfer,Act=Controls.Use;
    if (B.Page!=54 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Controls.Conflict && CanPassKey()) return true;
        if (Back && !Hit(EKeys::Enter) && BusStopOrder.Active() && CanPassKey()) {BusStopOrder={};SaveChapters();return true;}
        if (Switching)
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto Parking=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaBusStop::Distance(.01*Parking.X,.01*Parking.Y)<=PosadkaBusStop::Radius)) return false;
        Motel={};Motel.Number=54;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,BusStopOrder);
        bBusStopMissing=!StartStarlet();
        if (bBusStopMissing) StopStarlet();
        else if (V.Audible()) BusStopSound();
        return true;
    }
    if ((Back && !Controls.Conflict && !Hit(EKeys::Enter)) || !ChapterRole()) {StopStarlet();return true;}
    // На выборе Tab повторяет проверку, при съёмке позволяет передумать.
    const bool Replay=Controls.Retry;
    const int Pick=Controls.Pick;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopBusStopSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act,Switching);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==BusStopOrder && B.Record(V.Pick,true))
    {
        StopStarlet();BusStopOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=BusStopOrder)
    {
        BusStopOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now!=Was || Replay)
    {
        if (V.Audible()) BusStopSound();
        else StopBusStopSound();
    }
    return true;
}
