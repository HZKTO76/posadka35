#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickDelivery(float Dt)
{
    using PosadkaDelivery::Phase;
    using PosadkaDelivery::Event;
    auto& V=Delivery;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Away=Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp || Pursuit.Stars ||
        Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::F6) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::PageDown) || Hit(EKeys::R);
    if (Away)
    {
        if (V.Active()) {V.Interrupt();StopDeliverySound();}
        return false;
    }
    const bool Parked=CanPassKey(),Act=Hit(EKeys::E);
    if (V.Active() && Hit(EKeys::BackSpace))
    {
        const bool Cancel=V.Now==Phase::Drive;
        if (Cancel) {V={};SaveChapters();}
        else V.Interrupt();
        StopDeliverySound();
        return true;
    }
    if (Hit(EKeys::Tab) && Parked)
    {
        if (V.Now==Phase::Idle || V.Now==Phase::Drive) PassKey();
        return true;
    }
    const auto P=Car->GetActorLocation();
    const bool Near=V.Distance(.01*P.X,.01*P.Y)<=PosadkaDelivery::Road::Radius;
    if (V.Now==Phase::Idle)
    {
        if (!Act || !Near || !Parked || !ChapterRole() || Hit(EKeys::I)) return false;
        V.Cut(Phase::Offer);
        return true;
    }
    if (!std::isfinite(Dt) || Dt<=0.f) return true;
    if (V.Now==Phase::Drive)
    {
        V.T=std::min(7.,V.T+Dt);
        const auto Velocity=Car->GetVelocity();
        if (!V.Loose && V.StrapLoad.Shake(Dt,.01*Velocity.X,.01*Velocity.Y))
        {
            V.Loose=true;DeliverySound(Event::Loose);SaveChapters();
            return false;
        }
        // Ремень можно поправить на любой безопасной остановке. Сдать
        // груз сможет только Царёв, даже если вёл его лучший друг.
        if (!Act || !Parked || (!V.Loose && (!Near || !ChapterRole()))) return false;
        V.Cut(V.Loose ? Phase::Repair:Phase::Receipt);
        DeliverySound(V.Sound());
        return true;
    }
    if (!Parked || (!V.Loose && (!Near || !ChapterRole())))
    {
        V.Interrupt();StopDeliverySound();
        return false;
    }
    if (V.Now==Phase::Offer)
    {
        const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:Hit(EKeys::Three) ? 3:0;
        if (Pick && Pick<=B.OptionsNow().Count())
        {
            V.Plan=Pick;V.Cut(Phase::Strap);DeliverySound(Event::Load);
        }
    }
    else if (V.Timing())
    {
        if (V.Belt(Dt,Act)) SaveChapters();
        else if (V.Now==Phase::Miss) StopDeliverySound();
    }
    else if (V.Now==Phase::Miss && Act)
    {
        V.Cut(V.Loose ? Phase::Repair:Phase::Strap);
        DeliverySound(V.Sound());
    }
    else if (V.Now==Phase::Receipt)
    {
        if (V.Ready() && Act)
        {
            if (V.Plan==3 && !V.Second)
            {
                V.Second=true;V.Cut(Phase::Drive);
            }
            else if (B.Record(V.Plan,true)) V={};
            SaveChapters();
        }
        else V.T=std::min(2.,V.T+Dt);
    }
    return true;
}
