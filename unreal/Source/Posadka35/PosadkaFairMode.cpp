#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickFair(float Dt)
{
    using PosadkaFair::Phase;
    using PosadkaFair::Foley::Event;
    auto& V=Fair;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Decision(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{false,false,false,Hit(EKeys::Tab)});
    const bool Act=Decision.Use;
    const int Pick=Decision.Pick;
    if (B.Page!=31) {V={};StopFairSound();return false;}
    const auto Leave=[&]()
    {
        if (V.Local()) V.Cut(V.Away() ? Phase::Run:Phase::Out);
        else if (V.Now==Phase::Review) V.Cut(Phase::Run);
        else if (V.Now==Phase::Driver) V={};
        StopFairSound();
    };
    if (V.Active() && Hit(EKeys::BackSpace))
    {
        if (V.Local() || V.Now==Phase::Review) Leave();
        else
        {
            const bool Saved=V.Pilot!=0;
            StopFairSound();V={};
            if (Saved) SaveChapters();
        }
        return true;
    }
    if (V.Active() && Hit(EKeys::I)) {Leave();return true;}
    const bool Valid=IsValid(Car) && Variant==PosadkaLineup::Torp;
    const int Lead=Story.Lead==PosadkaStory::Hero::Tsarev ? 1:2;
    const bool Parked=Valid && FairStopped();
    const bool Interrupted=Hit(EKeys::M) || Hit(EKeys::G) || Hit(EKeys::PageDown) || Hit(EKeys::F) || Hit(EKeys::F6);
    if (V.Now==Phase::Run && Valid && !Walker && Lead==V.Pilot)
    {
        const auto Vel=Car->GetVelocity();
        if (V.Drive(Dt,Vel.X*.01,Vel.Y*.01,Car->TyreState().Overturned)) SaveChapters();
    }
    if (!Valid || Walker || Interrupted || Pursuit.Stars || Car->TyreState().Overturned)
    {
        if (V.Active()) {Leave();V.Sampled=false;}
        return false;
    }
    if (!V.Active())
    {
        if (!Parked || Hit(EKeys::I)) return false;
        if (!Act) return Decision.Conflict;
        V.Cut(Phase::Driver);
        return true;
    }
    if (V.Now==Phase::Driver)
    {
        if (!Parked) {V={};return false;}
        if (Pick==1 || Pick==2)
        {
            if (Pick!=Lead && !PassKey()) return true;
            V.Pilot=Pick;V.Cut(Phase::Out);SaveChapters();
        }
        return true;
    }
    if (Lead!=V.Pilot)
    {
        if (V.Local() || V.Now==Phase::Review) Leave();
        V.Sampled=false;
        if (Act && Parked) PassKey();
        return Act || Decision.Transfer || Decision.Conflict;
    }
    if (Decision.Transfer && !V.Local() && V.Now!=Phase::Review)
    {
        if (Parked && PassKey())
        {
            V.Pilot=3-V.Pilot;
            V.Sampled=false;
            SaveChapters();
        }
        return true;
    }
    const auto P=Car->GetActorLocation();
    if (!Parked || !(V.Range(P.X*.01,P.Y*.01)<=PosadkaFair::Road::Radius))
    {
        if (V.Local() || V.Now==Phase::Review) Leave();
        return Decision.Conflict;
    }
    if (V.Now==Phase::Out || V.Now==Phase::Run)
    {
        if (!Act) return Decision.Conflict;
        V.Cut(V.Away() ? Phase::Review:Phase::Arrival);
        FairSound(V.Now==Phase::Arrival ? Event::Arrival:V.Patient() ? Event::Clinic:Event::Motel);
        return true;
    }
    if (V.Now==Phase::Review)
    {
        if (Act && B.Record(V.Choice(),true))
        {
            B.FairKey=V.Key();
            V={};StopFairSound();SaveChapters();
        }
        return true;
    }
    if (V.Now==Phase::Decide || V.Now==Phase::Split)
    {
        if (V.Choose(B,Pick))
            FairSound(V.Now==Phase::Split ? Event::Relay:V.Patient() ? Event::Stretcher:Event::Bag);
        return true;
    }
    if (V.Now==Phase::Miss && Pick==1)
    {
        V.Cut(Phase::Decide);
        FairSound(Event::Door);
        return true;
    }
    const auto Before=V.Now;
    V.Advance(Dt,Act);
    if (Before!=V.Now)
    {
        if (V.Now==Phase::Loaded) {SaveChapters();FairSound(Event::Good);}
        if (V.Now==Phase::Miss) FairSound(Event::Late);
        if (V.Now==Phase::Decide) FairSound(Event::Door);
        if (V.Now==Phase::Call) FairSound(V.Patient() ? Event::Stretcher:Event::Bag);
    }
    return true;
}
