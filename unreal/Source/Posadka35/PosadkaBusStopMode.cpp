#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickBusStop(float Dt)
{
    auto& V=Motel.BusStop;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Switching=Hit(EKeys::Tab);
    const bool Act=!Switching && Hit(EKeys::E),Back=Hit(EKeys::BackSpace);
    if (B.Page!=54 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && BusStopOrder.Active() && CanPassKey()) {BusStopOrder={};SaveChapters();return true;}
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
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    // На выборе Tab повторяет проверку, при съёмке позволяет передумать.
    const bool Replay=!Switching && Hit(EKeys::R);
    const int Pick=Switching ? 0:Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:Hit(EKeys::Three) ? 3:0;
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
