#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickAdvance(float Dt)
{
    auto& V=Motel.Fund;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Back=Hit(EKeys::BackSpace);
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter) || Back,{.Tab=Hit(EKeys::Tab)});
    const bool Switching=Controls.Transfer,Act=Controls.Use;
    if (B.Page!=52 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Controls.Conflict && CanPassKey()) return true;
        if (Back && !Hit(EKeys::Enter) && AdvanceOrder.Active() && CanPassKey()) {AdvanceOrder={};SaveChapters();return true;}
        if (Switching)
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaAdvance::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaAdvance::Radius)) return false;
        Motel={};Motel.Number=52;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,AdvanceOrder);
        bAdvanceMissing=!StartStarlet();
        if (bAdvanceMissing) StopStarlet();
        else if (V.Audible()) AdvanceSound();
        return true;
    }
    if ((Back && !Controls.Conflict && !Hit(EKeys::Enter)) || !ChapterRole()) {StopStarlet();return true;}
    // У верстака Tab меняет предмет. У входа в эфир возвращает к выбору источника денег.
    const bool Replay=Controls.Retry;
    const int Pick=Controls.Pick;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopAdvanceSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act,Switching,VoiceTail.Held>0.);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==AdvanceOrder && B.Record(V.Pick,true))
    {
        StopStarlet();AdvanceOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=AdvanceOrder)
    {
        AdvanceOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now!=Was || Replay)
    {
        if (V.Audible()) AdvanceSound();
        else StopAdvanceSound();
    }
    return true;
}
