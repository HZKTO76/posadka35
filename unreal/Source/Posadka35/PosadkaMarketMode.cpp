#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickMarket(float Dt)
{
    auto& V=Motel.Market;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Act=Hit(EKeys::E),Back=Hit(EKeys::BackSpace);
    if (B.Page!=38 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && MarketOrder.Active()) {MarketOrder={};SaveChapters();return true;}
        if (Hit(EKeys::Tab))
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaMarket::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaMarket::Road::Radius)) return false;
        Motel={};Motel.Number=38;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,MarketOrder,Story.Lead==PosadkaStory::Hero::Utyug);
        bMarketMissing=!StartStarlet();
        if (bMarketMissing) StopStarlet();
        else if (V.Audible()) MarketSound(V.Sound());
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const bool Replay=Hit(EKeys::R);
    const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:Hit(EKeys::Three) ? 3:0;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    const int Sign=V.Focus;
    if (Replay) {StopMarketSound();V.Begin(B,{},V.Partner);}
    else if (!Accept) V.Advance(Dt,Pick,Act);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Pick==MarketOrder.Pick && B.Record(V.Pick,true))
    {
        StopStarlet();MarketOrder={};SaveChapters();
        return true;
    }
    if (V.Pick!=MarketOrder.Pick || V.Seen!=MarketOrder.Seen)
    {
        MarketOrder=V.Progress();
        SaveChapters();
    }
    if ((V.Now!=Was || Sign!=V.Focus || Replay) && V.Audible()) MarketSound(V.Sound());
    return true;
}
