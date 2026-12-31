#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickSuite(float Dt)
{
    namespace X=PosadkaSuite;
    auto& V=Motel.Suite;
    auto& B=Chapters.Book;
    auto& O=SuiteOrder;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=60 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    const bool Tab=Hit(EKeys::Tab),Back=Hit(EKeys::BackSpace),Replay=Hit(EKeys::R);
    const int Keys=int(Hit(EKeys::One))+int(Hit(EKeys::Two))+int(Hit(EKeys::Three));
    const bool Act=Hit(EKeys::E) && !Tab && !Back && !Replay && !Keys;
    const int Pick=Tab || Keys!=1 || Hit(EKeys::E) ? 0:Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:0;
    const bool Friend=Story.Lead==PosadkaStory::Hero::Utyug;
    if (!V.Active())
    {
        if (Replay || !CanPassKey()) return false;
        if (Tab)
        {
            if (!Back && PassKey() && O.Active())
            {
                O.Swapped=O.Utug==(Story.Lead==PosadkaStory::Hero::Utyug);
                SaveChapters();
            }
            return true;
        }
        if (Back && O.Active()) {O={};SaveChapters();return true;}
        const auto P=Car->GetActorLocation();
        if (!Act || !(X::Distance(.01*P.X,.01*P.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=60;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O,Friend);
        bSuiteMissing=!StartStarlet();
        if (bSuiteMissing) StopStarlet();
        else if (V.Audible()) SuiteSound();
        return true;
    }
    if (Back) {StopStarlet();return true;}
    const auto Was=V.Now;
    const bool Accept=V.Ready() && Act;
    if (Replay && !Tab)
    {
        StopSuiteSound();
        V.Begin(B,{},Friend);
    }
    else if (!Accept) V.Advance(Dt,Pick,Act,Tab && !Replay && !Keys && !Hit(EKeys::E));
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Reply && V.Progress()==O && O.Valid(B) && B.Record(V.Pick,true))
    {
        B.SuiteKnock=V.Helped;
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (V.Now!=Was || (Replay && !Tab))
    {
        if (V.Audible()) SuiteSound();
        else StopSuiteSound();
    }
    return true;
}
