#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaPardonGuide.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickPardon(float Dt)
{
    using P=PosadkaPardon::Phase;
    auto& B=Chapters.Book;
    auto& V=Motel.Pardon;
    auto& O=PardonOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=90 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Key(EKeys::I) || Key(EKeys::F) ||
        Key(EKeys::G) || Key(EKeys::M) || Key(EKeys::PageDown) || Key(EKeys::F6))
    {
        if (!V.Active()) return B.Page==90 && Key(EKeys::Tab) && (Key(EKeys::M) ||
            Key(EKeys::I) || Key(EKeys::G) || Key(EKeys::E) || Key(EKeys::BackSpace) ||
            Key(EKeys::One) || Key(EKeys::Two) || Key(EKeys::Three));
        StopStarlet();
        return true;
    }
    const bool Back=Key(EKeys::BackSpace),Tab=Key(EKeys::Tab),E=Key(EKeys::E),R=Key(EKeys::R);
    const auto Digit=Key;
    const bool One=Digit(EKeys::One),Two=Digit(EKeys::Two),Three=Digit(EKeys::Three);
    const int N=int(One)+int(Two)+int(Three)>1 ? -1:One ? 1:Two ? 2:Three ? 3:0;
    const bool Hold=V.Now==P::Pass && Driver->IsInputKeyDown(EKeys::E);
    const bool Act=(E || Hold) && !Back && !Tab && !R && !N;
    const bool Pass=Tab && !Back && !E && !Hold && !R && !N;
    const bool Replay=R && !Back && !Tab && !E && !Hold && !N;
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
            !(PosadkaPardon::Distance(.01*At.X,.01*At.Y)<=PosadkaPardon::Radius)) return false;
        Motel={};Motel.Number=90;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bPardonMissing=!StartStarlet();
        if (bPardonMissing) StopStarlet();
        else
        {
            if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
            PardonSound();
        }
        return true;
    }
    if (Partner!=V.WantsFriend() || (Back && !Tab && !E && !R && !N)) {StopStarlet();return true;}
    if (!Replay && (!std::isfinite(Dt) || Dt<=0.f)) return true;

    // В постановке камера переходит с площади в пентхаус после задержания Царёва.
    // Синхронизируем и скрытого водителя для возврата в город после прерывания.
    const auto Change=[this](bool Utug)
    {
        return IsValid(Car->Pilot) && Story.Transfer(0.,true,true,[this,Utug]()
        {
            return Car->Pilot->SetPartner(Utug);
        });
    };
    const auto Was=V.Now;
    const int Wash=V.WashCycle(),Sample=V.Sample;
    const bool Accept=V.Ready() && Act;
    if (Replay) V.Begin(B,{});
    else if (!Accept)
    {
        const bool Mixed=(Back || R || Tab || E || Hold) && N;
        V.Advance(Dt,Mixed ? -1:N,Act,Pass);
    }
    const bool Switch=Partner!=V.WantsFriend();
    if (Switch && !Change(!Partner))
    {
        bPardonMissing=true;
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
        B.PardonClock=V.Heard;
        StopStarlet();O={};SaveChapters();
        return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (Was!=V.Now || Replay || V.WashCycle()!=Wash || Sample!=V.Sample) PardonSound();
    return true;
}
