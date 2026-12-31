#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickFund(float Dt)
{
    namespace X=PosadkaFund;
    auto& V=Motel.Pool;
    auto& B=Chapters.Book;
    auto& O=FundOrder;
    auto& S=FundSignal;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Tab=Hit(EKeys::Tab),Back=Hit(EKeys::BackSpace),Replay=Hit(EKeys::R);
    const int Keys=int(Hit(EKeys::One))+int(Hit(EKeys::Two))+int(Hit(EKeys::Three));
    const bool Act=Hit(EKeys::E) && !Tab && !Back && !Replay && !Keys;
    const int Pick=Tab || Keys!=1 || Hit(EKeys::E) ? 0:Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:3;
    if (B.Page!=59 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        S={};
        if (O.Trip) StopFundSound();
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        const bool Park=CanPassKey();
        if (Replay || !Park) {S={};if (O.Trip) StopFundSound();return false;}
        if (Tab) {S={};StopFundSound();if (!Back) PassKey();return true;}
        if (Back && O.Active())
        {
            S={};
            StopFundSound();
            if (O.Trip) {O.Trip=false;O.Signals=0;}
            else O={};
            SaveChapters();return true;
        }
        const auto P=Car->GetActorLocation();
        if (O.Trip)
        {
            if (Story.Lead!=PosadkaStory::Hero::Utyug ||
                !(std::hypot(P.X*.01-X::Stadium.X,P.Y*.01-X::Stadium.Y)<=X::MeetRadius))
            {
                S={};StopFundSound();return false;
            }
            const int Reply=O.Signals+1;
            const bool Playing=S.Live;
            if (S.Step(O,Dt,Pick,Act)) {FundHorn(Reply);SaveChapters();}
            else if (Playing && S.Miss) FundHorn(0);
            return Keys || Act;
        }
        if (!Act || !ChapterRole() || !(X::Distance(.01*P.X,.01*P.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=59;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bFundMissing=!StartStarlet();
        if (bFundMissing) StopStarlet();
        else if (V.Audible()) FundSound();
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    if (V.Now==X::Phase::Choose && Pick==3 && !V.Rally && !Replay)
    {
        O=V.Progress();O.Trip=true;S={};
        StopStarlet();SaveChapters();return true;
    }
    const auto Was=V.Now;
    const bool Accept=V.Ready() && Act;
    if (Replay && !Tab)
    {
        StopFundSound();
        X::Order Start;
        Start.Rally=V.Rally;
        V.Begin(B,Start);
    }
    else if (!Accept) V.Advance(Dt,Pick,Act,Tab);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==O && O.Valid(B) && B.Record(V.Pick,V.Rally))
    {
        StopStarlet();O={};S={};SaveChapters();return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (V.Now!=Was || (Replay && !Tab))
    {
        if (V.Audible()) FundSound();
        else StopFundSound();
    }
    return true;
}
