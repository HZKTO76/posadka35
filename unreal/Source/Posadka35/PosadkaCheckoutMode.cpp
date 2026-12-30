#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickCheckout(float Dt)
{
    using PosadkaCheckout::Phase;
    using PosadkaCheckout::Foley::Event;
    auto& B=Chapters.Book;
    auto& V=Motel.Escape;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Act=Hit(EKeys::E);
    const bool Leave=Hit(EKeys::I) || Hit(EKeys::PageDown) || Hit(EKeys::F) || Hit(EKeys::F6) ||
        Hit(EKeys::M) || Hit(EKeys::G);
    if (B.Page!=33 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Leave)
    {
        if (V.Local()) {StopStarlet();return true;}
        return false;
    }
    if (V.Local())
    {
        if (Hit(EKeys::BackSpace)) {StopStarlet();return true;}
        const auto Was=V.Now;
        const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:Hit(EKeys::Three) ? 3:0;
        if (Hit(EKeys::R)) {StopCheckoutSound();V.Begin(B);}
        else V.Advance(Dt,B,Pick,Act);
        Motel.T=V.T;Motel.Clock=V.Clock;
        // Не зачитываем эвакуацию, если в последнем кадре потеряна камера.
        const bool Done=V.Now==Phase::Drive;
        if (Done) {V.Now=Phase::Clear;Motel.T=V.T=2.3;}
        if (!UpdateStarlet()) {StopStarlet();return true;}
        if (Done)
        {
            Evac.Choice=V.Choice;Evac.Talk=0.;
            StopStarlet();
            SaveChapters();
        }
        else if (V.Now!=Was || Hit(EKeys::R)) CheckoutSound(V.Sound());
        return true;
    }
    if (Evac.Active()) Evac.Listen(Dt);
    if (Evac.Active() && Hit(EKeys::BackSpace))
    {
        Evac={};StopCheckoutSound();SaveChapters();
        return true;
    }
    // Вне сцены остаются обычные педали, карта и смена водителя на стоянке.
    if (Hit(EKeys::Tab))
    {
        if (CanPassKey()) PassKey();
        return true;
    }
    if (!Act || Hit(EKeys::R) || !CanPassKey()) return false;
    const auto P=Car->GetActorLocation();
    if (!(Evac.Range(P.X*.01,P.Y*.01)<=PosadkaDawn::Road::Radius)) return false;
    if (!Evac.Active())
    {
        Motel={};Motel.Number=33;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B);
        if (!StartStarlet()) StopStarlet();
        else CheckoutSound(V.Sound());
        return true;
    }
    if (Evac.Meeting())
    {
        Evac.Met=true;Evac.Talk=0.;SaveChapters();
        CheckoutSound(Evac.Choice==2 ? Event::Bag:Event::Clear);
        return true;
    }
    if (B.Record(Evac.Choice,true))
    {
        Evac={};SaveChapters();CheckoutSound(Event::Home);
    }
    return true;
}
