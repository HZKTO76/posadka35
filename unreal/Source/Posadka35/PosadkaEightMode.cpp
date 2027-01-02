#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickEight(float Dt)
{
    namespace X=PosadkaEight;
    auto& V=Motel.Eight;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Back=Hit(EKeys::BackSpace),Enter=Hit(EKeys::Enter);
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Enter || Back,{.Tab=Hit(EKeys::Tab)});
    const bool Conflict=Controls.Conflict || (Back && Enter);
    const bool Cancel=Back && !Conflict;
    const bool Tab=Controls.Transfer,Act=Controls.Use,Replay=Controls.Retry;
    if (B.Page!=57 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Conflict && CanPassKey()) return true;
        if (Cancel && EightOrder.Active() && CanPassKey()) {EightOrder={};SaveChapters();return true;}
        if (Tab) return false;
        const auto Parking=Car->GetActorLocation();
        if (!Act || !ChapterRole() || !CanPassKey() ||
            !(X::Distance(.01*Parking.X,.01*Parking.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=57;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,EightOrder);
        bEightMissing=!StartStarlet();
        if (bEightMissing) StopStarlet();
        else if (V.Audible()) EightSound();
        return true;
    }
    if (Cancel || !ChapterRole()) {StopStarlet();return true;}
    const int Previous=V.Serial,Bar=V.Bar;
    const int Pick=Controls.Pick;
    const bool Accept=V.Ready() && Act;
    const auto Was=V.Now;
    if (Replay) {StopEightSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==EightOrder && B.Record(V.Pick,true))
    {
        StopStarlet();EightOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=EightOrder)
    {
        EightOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now!=Was || Bar!=V.Bar || Replay)
    {
        if (V.Audible()) EightSound();
        else StopEightSound();
    }
    if (!Replay && Previous!=V.Serial) EightTap(V.Last,V.Good);
    return true;
}
