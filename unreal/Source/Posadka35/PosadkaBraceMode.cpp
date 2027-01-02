#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickBrace(float Dt)
{
    namespace X=PosadkaBrace;
    auto& V=Motel.Brace;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Back=Hit(EKeys::BackSpace),Enter=Hit(EKeys::Enter);
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Enter || Back,{.Tab=Hit(EKeys::Tab)});
    const bool Conflict=Controls.Conflict || (Back && Enter);
    const bool Cancel=Back && !Conflict;
    const bool Tab=Controls.Transfer,Act=Controls.Use,Replay=Controls.Retry;
    if (B.Page!=56 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Conflict && CanPassKey()) return true;
        if (Cancel && BraceOrder.Active() && CanPassKey()) {BraceOrder={};SaveChapters();return true;}
        if (Tab)
        {
            if (CanPassKey()) PassKey();
            return true;
        }
        const auto Parking=Car->GetActorLocation();
        if (!Act || !ChapterRole() || !CanPassKey() ||
            !(X::Distance(.01*Parking.X,.01*Parking.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=56;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,BraceOrder);
        bBraceMissing=!StartStarlet();
        if (bBraceMissing) StopStarlet();
        else if (V.Audible()) BraceSound();
        return true;
    }
    if (Cancel || !ChapterRole()) {StopStarlet();return true;}
    const int Previous=V.Pick,Last=V.Detent();
    const int Pick=Controls.Pick;
    const bool Accept=V.Ready() && Act;
    const auto Was=V.Now;
    if (Replay) {StopBraceSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act,!Tab && !Conflict && Driver->IsInputKeyDown(EKeys::E));
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==BraceOrder && B.Record(V.Pick,true))
    {
        B.ExitedFirst=static_cast<unsigned char>(V.Priority);
        StopStarlet();BraceOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=BraceOrder)
    {
        BraceOrder=V.Progress();
        SaveChapters();
    }
    if (V.Detent()>Last) BraceRatchet(V.Detent());
    else if (V.Now!=Was || Previous!=V.Pick || Replay)
    {
        if (V.Audible()) BraceSound();
        else StopBraceSound();
    }
    return true;
}
