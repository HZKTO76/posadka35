#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaLandingGuide.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickLanding(float Dt)
{
    using P=PosadkaLanding::Phase;
    auto& B=Chapters.Book;
    auto& V=Motel.Landing;
    auto& O=LandingOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=89 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Key(EKeys::I) || Key(EKeys::F) ||
        Key(EKeys::G) || Key(EKeys::M) || Key(EKeys::PageDown) || Key(EKeys::F6))
    {
        if (!V.Active()) return B.Page==89 && Key(EKeys::Tab) && (Key(EKeys::M) ||
            Key(EKeys::I) || Key(EKeys::G) || Key(EKeys::E) || Key(EKeys::BackSpace) ||
            Key(EKeys::One) || Key(EKeys::Two) || Key(EKeys::Three));
        StopStarlet();
        return true;
    }
    const bool Back=Key(EKeys::BackSpace),Tab=Key(EKeys::Tab),E=Key(EKeys::E),R=Key(EKeys::R);
    const auto Digit=[&](const FKey& K){return Key(K) || (V.Now==P::Trail && Driver->IsInputKeyDown(K));};
    const bool One=Digit(EKeys::One),Two=Digit(EKeys::Two),Three=Digit(EKeys::Three);
    const int N=int(One)+int(Two)+int(Three)>1 ? -1:One ? 1:Two ? 2:Three ? 3:0;
    const bool Act=E && !Back && !Tab && !R && !N;
    const bool Pass=Tab && !Back && !E && !R && !N;
    const bool Replay=R && !Back && !Tab && !E && !N;
    const bool Partner=Story.Lead==PosadkaStory::Hero::Utyug;
    if (!V.Active())
    {
        if (Tab)
        {
            if (Pass && CanPassKey()) PassKey();
            return true;
        }
        if (Back && !E && !N && !R && O.Active() && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        const auto At=Car->GetActorLocation();
        if (!Act || Partner!=O.WantsFriend() || !CanPassKey() ||
            !(PosadkaLanding::Distance(.01*At.X,.01*At.Y)<=PosadkaLanding::Radius)) return false;
        Motel={};Motel.Number=89;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bLandingMissing=!StartStarlet();
        if (bLandingMissing) StopStarlet();
        else
        {
            if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
            LandingSound();
        }
        return true;
    }
    if (Partner!=V.WantsFriend() || (Back && !Tab && !E && !R && !N)) {StopStarlet();return true;}
    if (!Replay && (!std::isfinite(Dt) || Dt<=0.f)) return true;

    // В постановке камера уже на пристани. Оба актёра остаются на своих местах.
    // Синхронизируем и скрытого водителя для возврата в город после прерывания.
    const auto Change=[this](bool Utug)
    {
        return IsValid(Car->Pilot) && Story.Transfer(0.,true,true,[this,Utug]()
        {
            return Car->Pilot->SetPartner(Utug);
        });
    };
    const auto Was=V.Now;
    const int Wash=V.WashCycle();
    const bool Accept=V.Ready() && Act;
    if (Replay) V.Begin(B,{});
    else if (!Accept)
    {
        const bool Mixed=(Back || R || Tab || E) && N;
        V.Advance(Dt,Mixed ? -1:N,Act,Pass);
    }
    const bool Switch=Partner!=V.WantsFriend();
    if (Switch && !Change(!Partner))
    {
        bLandingMissing=true;
        StopStarlet();
        return true;
    }
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet())
    {
        if (Switch) Change(Partner);
        StopStarlet();
        return true;
    }
    if (Accept && V.Progress()==O && O.Valid(B) && O.Ready() && B.Record(V.Pick,true))
    {
        StopStarlet();O={};SaveChapters();
        return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (Was!=V.Now || Replay || V.WashCycle()!=Wash) LandingSound();
    return true;
}
