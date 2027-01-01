// №92. Вход со стоянки после допроса. Журнал и его короткий вариант
// остаются доступны без запуска постановки.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaPardonGuide.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickClash(float Dt)
{
    using P=PosadkaBend::Phase;
    auto& V=Motel.Clash;
    const auto& Book=Chapters.Book;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (!V.Active() && Book.Page==92 && Key(EKeys::Tab) &&
        (Key(EKeys::I) || Key(EKeys::M) || Key(EKeys::G) || Key(EKeys::E) || Key(EKeys::BackSpace) ||
         Key(EKeys::Enter) || Key(EKeys::One) || Key(EKeys::Two) || Key(EKeys::Three))) return true;
    if (Book.Page!=92 || Chapters.Open || Walker || !IsValid(Car) || !IsValid(Car->Pilot) ||
        Variant!=PosadkaLineup::Torp || Pursuit.Stars || Car->TyreState().Overturned ||
        Key(EKeys::F) || Key(EKeys::F6) || Key(EKeys::PageDown) || Key(EKeys::M) || Key(EKeys::G))
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    if (Motel.Terms.Active())
    {
        if ((Story.Lead==PosadkaStory::Hero::Utyug)!=V.WantsFriend()) {StopStarlet();return true;}
        TickTerms(Dt);
        return true;
    }
    const bool E=Key(EKeys::E),Tab=Key(EKeys::Tab),R=Key(EKeys::R);
    const bool Back=Key(EKeys::BackSpace),Read=Key(EKeys::I);
    const bool Single=int(E)+int(Tab)+int(R)+int(Back)+int(Read)+int(Key(EKeys::One))+
        int(Key(EKeys::Two))+int(Key(EKeys::Three))+int(Key(EKeys::Enter))==1;
    const bool Utug=Story.Lead==PosadkaStory::Hero::Utyug;
    if (!V.Active())
    {
        const auto At=Car->GetActorLocation();
        if (!Single || !E || !CanPassKey() || Motel.Active() ||
            !(PosadkaPardon::Distance(.01*At.X,.01*At.Y)<=PosadkaPardon::Radius)) return false;
        StopBendSound();StopSpoolSound();Chapters.Bend={};
        Motel={};Motel.Now=PosadkaStarlet::Step::Bed;Motel.Number=92;
        V.Begin(Book,Utug);
        bClashMissing=!StartClashWorld();
        if (bClashMissing) StopStarlet();
        else BendSound(7);
        return true;
    }
    if (Single && (Back || Read))
    {
        StopStarlet();
        if (Read) Chapters.Open=true;
        return true;
    }
    if (Utug!=V.WantsFriend()) {StopStarlet();return true;}
    int Cue=0;
    if (Single && R) {StopBendSound();V.Begin(Book,Utug);Cue=7;}
    else if (Dt>0.f && std::isfinite(Dt))
    {
        // Камера сейчас на дороге. Смена водителя допускается только после
        // проверки этой камеры и владения прежней машиной в UpdateClashWorld.
        const bool Handover=Single && Tab && V.Transfer();
        Cue=V.Advance(Dt,Single && E);
        if (Handover)
        {
            if (!UpdateClashWorld()) {StopStarlet();return true;}
            Story.Transfer(0.,true,true,[this,Utug](){return Car->Pilot->SetPartner(!Utug);});
            V.Switch(Story.Lead==PosadkaStory::Hero::Utyug);
            if (V.Game.Now==P::Pull) Cue=8;
        }
    }
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateClashWorld()) {StopStarlet();return true;}
    if (Cue) BendSound(Cue);
    if (Cue==4) BendSound(9);
    if (V.Game.Now==P::Done && V.T>=1.8)
    {
        Motel.Terms.Begin(V,Book);
        if (Motel.Terms.Active() && StartTermsWorld()) TermsSound();
        else {StopStarlet();Chapters.Open=true;}
    }
    return true;
}
