#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickFamiliar(float Dt)
{
    using PosadkaFamiliar::Phase;
    auto& V=Familiar;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Decision(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{false,false,false,Hit(EKeys::Tab)});
    const bool Act=Decision.Use;
    if (B.Page!=32 || Walker || Variant!=PosadkaLineup::Torp || !IsValid(Car) ||
        Car->TyreState().Overturned || !CanPassKey() || Hit(EKeys::M) || Hit(EKeys::G) ||
        Decision.Retry || Hit(EKeys::PageDown) || Hit(EKeys::F) || Hit(EKeys::F6) || Hit(EKeys::I))
    {
        if (V.Active()) {V={};StopFamiliarSound();}
        return false;
    }
    if (!V.Active())
    {
        if (!Act) return Decision.Conflict;
        V.First=Story.Lead==PosadkaStory::Hero::Tsarev ? 1:2;
        V.Late=B.StepsLate;
        V.Cut(Phase::Ring);
        FamiliarSound();
        return true;
    }
    if (Hit(EKeys::BackSpace)) {V={};StopFamiliarSound();return true;}
    const auto Before=V.Now;
    const int Pick=Decision.Pick;
    switch (Before)
    {
    case Phase::Pass:
        if (Decision.Transfer && PassKey()) V.Cut(Phase::Answer);
        else if (Pick==1) V.Cut(Phase::Decide);
        break;
    case Phase::Miss:
        if (Act) V.Cut(V.Retry ? Phase::Answer:Phase::Listen);
        else if (Pick==1) V.Cut(Phase::Decide);
        break;
    case Phase::Decide:
        if (Pick && Pick<=B.OptionsNow().Count()) {V.Pick=Pick;V.Cut(Phase::Reply);}
        break;
    case Phase::Reply:
        if (Pick==1) {V.Pick=0;V.Cut(Phase::Decide);}
        else if (Act && V.Ready() && B.Record(V.Pick,true))
        {
            B.Relay32=V.Relay;
            V={};
            SaveChapters();
        }
        else V.Tick(Dt,false);
        break;
    default: V.Tick(Dt,Act);break;
    }
    // Смена плана прерывает ответ. Третий удар уже прозвучал в конце дуэта.
    if (Before==Phase::Reply && V.Now==Phase::Decide) StopFamiliarSound();
    else if (Before!=V.Now) FamiliarSound();
    return true;
}
