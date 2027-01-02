#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickTour(float Dt)
{
    namespace X=PosadkaTour;
    auto& V=Motel.Tour;
    auto& B=Chapters.Book;
    auto& O=TourOrder;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=62 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I) || (V.Active() && !ChapterRole()))
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    const bool Back=Hit(EKeys::BackSpace),Enter=Hit(EKeys::Enter);
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Enter || Back,{.Tab=Hit(EKeys::Tab)});
    const bool Conflict=Controls.Conflict || (Back && Enter);
    const bool Tab=Controls.Transfer,Act=Controls.Use,Replay=Controls.Retry;
    const int Pick=Controls.Pick;
    if (!V.Active())
    {
        if (Replay || !CanPassKey()) return false;
        if (Conflict) return true;
        if (Tab || !ChapterRole()) return false;
        if (Back && O.Active()) {O={};SaveChapters();return true;}
        const auto At=Car->GetActorLocation();
        if (!Act || !(PosadkaSuite::Distance(.01*At.X,.01*At.Y)<=PosadkaSuite::Radius)) return false;
        Motel={};Motel.Number=62;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bTourMissing=!StartStarlet();
        if (bTourMissing) StopStarlet();
        else if (V.Audible()) TourSound();
        return true;
    }
    if (Back && !Conflict) {StopStarlet();return true;}
    const auto Was=V.Now;
    const bool Accept=V.Ready() && Act;
    if (Replay)
    {
        StopTourSound();
        V.Begin(B,{});
    }
    else if (!Accept) V.Advance(Dt,Pick,Act,Tab);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Slip && V.Progress()==O && O.Valid(B) && B.Record(V.Pick,true))
    {
        B.TicketStub=V.Slip==1;
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (V.Now!=Was || Replay)
    {
        if (V.Audible() || V.Now==X::Phase::Stamp) TourSound();
        else StopTourSound();
    }
    return true;
}
