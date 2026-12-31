#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickBrace(float Dt)
{
    namespace X=PosadkaBrace;
    auto& V=Motel.Brace;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Tab=Hit(EKeys::Tab),Back=Hit(EKeys::BackSpace),Replay=Hit(EKeys::R);
    const bool Act=!Tab && Hit(EKeys::E);
    if (B.Page!=56 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && BraceOrder.Active() && CanPassKey()) {BraceOrder={};SaveChapters();return true;}
        if (Tab)
        {
            if (!Replay && CanPassKey()) PassKey();
            return true;
        }
        const auto Parking=Car->GetActorLocation();
        if (!Act || Replay || !ChapterRole() || !CanPassKey() ||
            !(X::Distance(.01*Parking.X,.01*Parking.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=56;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,BraceOrder);
        bBraceMissing=!StartStarlet();
        if (bBraceMissing) StopStarlet();
        else if (V.Audible()) BraceSound();
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const int Previous=V.Pick,Last=V.Detent();
    const int Pick=Tab ? 0:Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:0;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopBraceSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act,!Tab && Driver->IsInputKeyDown(EKeys::E));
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
