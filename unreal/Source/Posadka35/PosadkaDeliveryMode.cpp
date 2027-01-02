#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickDelivery(float Dt)
{
    using PosadkaDelivery::Phase;
    using PosadkaDelivery::Event;
    auto& V=Delivery;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver && Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Decision(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{.Tab=Hit(EKeys::Tab)});
    const bool Away=!Driver || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Hit(EKeys::F) || Hit(EKeys::F6) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::PageDown) || Decision.Retry;
    if (Away)
    {
        if (V.Active()) {V.Interrupt();StopDeliverySound();}
        return false;
    }
    // Погоня запрещает сдачу и ремонт, но стойки всё ещё лежат в багажнике.
    // При перевороте крепление проверяем даже без горизонтального рывка.
    const bool Rolled=Car->TyreState().Overturned;
    if (Pursuit.Stars || Rolled)
    {
        if (V.Active())
        {
            if (V.Now!=Phase::Drive) V.Interrupt();
            StopDeliverySound();
            if (V.Now==Phase::Drive)
            {
                const auto Speed=Car->GetVelocity();
                if (V.CheckLoad(Dt,.01*Speed.X,.01*Speed.Y,Rolled))
                {
                    V.WarnWhenSafe=true;
                    SaveChapters();
                }
            }
        }
        return V.Active() && Decision.Conflict && Hit(EKeys::R);
    }
    const bool Parked=CanPassKey(),Act=Decision.Use;
    if (V.Active() && Hit(EKeys::BackSpace))
    {
        const bool Cancel=V.Now==Phase::Drive;
        if (Cancel) {V={};SaveChapters();}
        else V.Interrupt();
        StopDeliverySound();
        return true;
    }
    if (Decision.Transfer && Parked && (V.Now==Phase::Idle || V.Now==Phase::Drive))
    {
        PassKey();
        return true;
    }
    const auto P=Car->GetActorLocation();
    const bool Near=V.Distance(.01*P.X,.01*P.Y)<=PosadkaDelivery::Road::Radius;
    if (V.Now==Phase::Idle)
    {
        if (!Act) return Decision.Conflict && Parked;
        if (!Near || !Parked || !ChapterRole() || Hit(EKeys::I)) return false;
        V.Cut(Phase::Offer);
        return true;
    }
    if (!std::isfinite(Dt) || Dt<=0.f) return true;
    if (V.Now==Phase::Drive)
    {
        V.T=std::min(7.,V.T+Dt);
        const auto Velocity=Car->GetVelocity();
        if (V.CheckLoad(Dt,.01*Velocity.X,.01*Velocity.Y,false))
        {
            DeliverySound(Event::Loose);SaveChapters();
            return Decision.Conflict && Hit(EKeys::R);
        }
        if (V.WarnWhenSafe)
        {
            V.WarnWhenSafe=false;
            if (!(Act && Parked)) DeliverySound(Event::Loose);
        }
        // Ремень можно поправить на любой безопасной остановке. Сдать
        // груз сможет только Царёв, даже если вёл его лучший друг.
        if (!Act) return Decision.Conflict && (Parked || Hit(EKeys::R));
        if (!Parked || (!V.Loose && (!Near || !ChapterRole()))) return false;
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
        const int Pick=Decision.Pick;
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
