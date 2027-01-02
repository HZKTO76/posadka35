#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "PosadkaSidingSound.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickSiding(float Dt)
{
    using PosadkaSiding::Phase;
    using PosadkaSiding::Event;
    const auto Hit=[this](const FKey& K){return Driver && Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{.Tab=Hit(EKeys::Tab)});
    auto& B=Chapters.Book;
    auto& V=Siding;
    const bool Back=Hit(EKeys::BackSpace),Act=Controls.Use,Reset=Controls.Retry;
    const auto Stop=[&]()
    {
        StopSidingSound();V={};
    };
    const bool Safe=B.Page==46 && !Walker && IsValid(Car) && Variant==PosadkaLineup::Torp &&
        !Pursuit.Stars && !Car->TyreState().Overturned && CanPassKey();
    if (!V.Active() && Safe && Back && SidingOrder.Active())
    {
        SidingOrder={};SaveChapters();return true;
    }
    if (!V.Active() && Safe && Controls.Conflict) return true;
    if (!V.Active() && Safe && Controls.Transfer)
    {
        if (!Reset) PassKey();
        return true;
    }
    const auto AtStop=[&]()
    {
        const auto P=Car->GetActorLocation();
        return PosadkaSiding::Distance(.01*P.X,.01*P.Y)<=PosadkaSiding::Road::Radius;
    };
    if (!Safe || !ChapterRole() || Back || Controls.Transfer || Hit(EKeys::F6) || Hit(EKeys::PageDown) ||
        Hit(EKeys::M) || Hit(EKeys::I) || Hit(EKeys::F) || Hit(EKeys::G) || !AtStop())
    {
        if (!V.Active()) return false;
        Stop();return true;
    }
    const auto Was=V.Now;
    const int BeforePart=V.Tape() ? V.Part():-1;
    const int Pick=Controls.Pick;
    if (!V.Active())
    {
        if (!Act || Reset) return false;
        V.Begin(B,SidingOrder);
    }
    else if (Reset) V.Begin(B,{});
    else if (V.Ready() && Act && !Pick && V.Progress()==SidingOrder && B.Record(V.Pick,true))
    {
        Stop();SidingOrder={};SaveChapters();return true;
    }
    else V.Advance(Dt,Pick,Act);
    if (V.Progress()!=SidingOrder)
    {
        SidingOrder=V.Progress();
        SaveChapters();
    }
    if (Was!=V.Now || Reset || (V.Tape() && BeforePart!=V.Part()))
    {
        StopSidingSound();
        if (V.Tape()) SidingSound(!V.Part() ? Event::Lead:V.Muted() ? Event::Gap:Event::Reply);
        else if (V.Now==Phase::Call) SidingSound(Event::Call);
        else if (V.Now==Phase::Hold) SidingSound(Event::Hold);
        else if (V.Now==Phase::Answer)
            SidingSound(V.Pick==1 ? Event::Card:V.Pick==2 ? Event::Keep:Event::Number);
    }
    return true;
}
