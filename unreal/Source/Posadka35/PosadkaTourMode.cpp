#include "PosadkaMode.h"
#include "PosadkaCar.h"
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
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I) || !ChapterRole())
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    const bool Tab=Hit(EKeys::Tab),Back=Hit(EKeys::BackSpace),Replay=Hit(EKeys::R);
    const int Keys=int(Hit(EKeys::One))+int(Hit(EKeys::Two))+int(Hit(EKeys::Three));
    const bool Act=Hit(EKeys::E) && !Tab && !Back && !Replay && !Keys;
    const int Pick=Tab || Keys!=1 || Hit(EKeys::E) ? 0:Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:3;
    if (!V.Active())
    {
        if (Replay || Tab || !CanPassKey()) return false;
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
    if (Back) {StopStarlet();return true;}
    const auto Was=V.Now;
    const bool Accept=V.Ready() && Act;
    if (Replay && !Tab)
    {
        StopTourSound();
        V.Begin(B,{});
    }
    else if (!Accept) V.Advance(Dt,Pick,Act,Tab && !Replay && !Keys && !Hit(EKeys::E));
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Slip && V.Progress()==O && O.Valid(B) && B.Record(V.Pick,true))
    {
        B.TicketStub=V.Slip==1;
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (V.Now!=Was || (Replay && !Tab))
    {
        if (V.Audible() || V.Now==X::Phase::Stamp) TourSound();
        else StopTourSound();
    }
    return true;
}
