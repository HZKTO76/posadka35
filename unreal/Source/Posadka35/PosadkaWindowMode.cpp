#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickWindow(float Dt)
{
    auto& V=Motel.Window;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{.Tab=Hit(EKeys::Tab)});
    const bool Switching=Controls.Transfer,Act=Controls.Use,Back=Hit(EKeys::BackSpace);
    if (B.Page!=50 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        // В машине только одиночный Backspace может сбросить сохранённую сцену.
        const bool MixedBack=Back && (Switching || Act || Controls.Pick || Controls.Retry || Hit(EKeys::Enter));
        if ((Controls.Conflict || MixedBack) && CanPassKey()) return true;
        if (Back && WindowOrder.Active() && CanPassKey()) {WindowOrder={};SaveChapters();return true;}
        if (Switching)
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaWindow::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaWindow::Radius)) return false;
        Motel={};Motel.Number=50;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,WindowOrder);
        bWindowMissing=!StartStarlet();
        if (bWindowMissing) StopStarlet();
        else if (V.Audible()) WindowSound();
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    // Tab не меняет исполнителя и не останавливает ход сцены.
    const bool Replay=Controls.Retry;
    const int Pick=Controls.Pick;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    const int PreviousRow=V.Row;
    if (Replay) {StopWindowSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act,VoiceTail.Held>0.);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==WindowOrder && B.Record(V.Pick,true))
    {
        StopStarlet();WindowOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=WindowOrder)
    {
        WindowOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now==PosadkaWindow::Phase::Scan && V.Row!=PreviousRow) WindowSound();
    else if (V.Now!=Was || Replay)
    {
        if (V.Audible()) WindowSound();
        else StopWindowSound();
    }
    return true;
}
