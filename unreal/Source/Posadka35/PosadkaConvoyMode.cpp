#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "PosadkaSoundcheckSound.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickConvoy(float Dt)
{
    namespace C=PosadkaConvoy;
    using C::Leg,C::Cue;
    using Event=PosadkaSoundcheck::Foley::Event;
    auto& B=Chapters.Book;
    auto& O=ConvoyOrder;
    auto& V=Convoy;
    const auto Hit=[this](const FKey& K){return Driver && Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{.Tab=Hit(EKeys::Tab)});
    const bool Back=Hit(EKeys::BackSpace),Act=Controls.Use,Tab=Controls.Transfer;
    const int Lead=Story.Lead==PosadkaStory::Hero::Tsarev ? 1:2;
    const bool Safe=IsValid(Car) && !Walker && Variant==PosadkaLineup::Torp &&
        !Pursuit.Stars && !Car->TyreState().Overturned;
    const bool Parked=Safe && CanPassKey();
    if (O.Active() && Back && Parked)
    {
        O={};V={};StopConvoySound();ClearConvoy();SaveChapters();return true;
    }
    if (V.Phase!=O.Step)
    {
        V.Resume(O.Step);
        if (O.Step==Leg::Review && O.Pick==3) V.At=C::End()-8.5;
        // После загрузки нужно заново зацепиться на той же стоянке.
        if (O.Step==Leg::Haul) {O.Step=V.Phase=Leg::Hook;V.Slack=true;}
    }
    if (!Safe || Hit(EKeys::G) || Hit(EKeys::F) || Hit(EKeys::F6) || Hit(EKeys::PageDown) ||
        Hit(EKeys::M) || Controls.Retry)
    {
        if (V.Playing!=Cue::None) {V.Sound(Cue::None);StopConvoySound();}
        V.Speed=0.;return false;
    }
    if (Controls.Conflict && !O.Active() && Parked) return true;
    if (Tab && (!O.Active() || O.Driver()!=Lead))
    {
        if (Parked) PassKey();
        return true;
    }
    const auto P=Car->GetActorLocation(),F=Car->GetActorForwardVector();
    const C::Point CarPoint{P.X*.01,P.Y*.01};
    const auto Close=[&](double D){return C::Distance(CarPoint,V.Target())<=D;};
    if (O.Active() && O.Driver()!=Lead) {V.Speed=0.;return Act || Controls.Conflict;}
    if (!ConvoyPresent()) return O.Active() && (Act || Tab || Controls.Conflict);
    const auto Before=O;
    const auto Was=V.Playing;
    const double Delta=std::isfinite(Dt) ? std::clamp(double(Dt),0.,.1):0.;
    V.Tick(Delta);
    const int Pick=Controls.Pick;
    if (!V.Busy())
    {
        switch (V.Phase)
        {
        case Leg::Idle:
            if (!Parked || !Act || !Close(3.5) || Hit(EKeys::I)) return false;
            O.First=Lead;V.Phase=Leg::First;V.Sound(Cue::Start);break;
        case Leg::First:case Leg::Second:case Leg::Haul:
            V.Drive(Delta,CarPoint,ConvoyClear());
            break;
        case Leg::Change:
            if (Tab && Parked && Close(4.) && PassKey())
            {
                V.Phase=Leg::Second;V.Sound(Cue::Swap);
            }
            break;
        case Leg::Pass:
            if (Close(7.)) V.Phase=Leg::Decide;
            break;
        case Leg::Decide:
            if (Pick && Parked && Close(7.) && Pick<=B.OptionsNow().Count())
            {
                O.Pick=Pick;
                V.Phase=Pick==1 ? Leg::Return:Pick==2 ? Leg::Finish:Leg::Hook;
                if (Pick==2) V.Sound(Cue::Solo);
            }
            break;
        case Leg::Return:
            if (Act && Parked && Close(2.))
            {
                V.Phase=Leg::Finish;V.Sound(Cue::Rescue);
            }
            break;
        case Leg::Hook:
            if (Act && Parked && Close(1.4))
            {
                const auto HeadingAtHook=C::Place(V.At);
                if (F.X*std::cos(HeadingAtHook.Yaw)+F.Y*std::sin(HeadingAtHook.Yaw)>.92)
                {
                    V.Hitch(CarPoint);
                }
            }
            break;
        case Leg::Finish:
            if (Parked && Close(3.5)) {V.Phase=Leg::Review;V.Sound(Cue::Finish);}
            break;
        case Leg::Review:
            if (Act && Parked && Close(3.5) && B.Record(O.Pick,true))
            {
                O={};V.Speed=0.;StopConvoySound();SaveChapters();return true;
            }
            break;
        }
    }
    O.Step=V.Phase;
    if (O!=Before) SaveChapters();
    if (V.Playing!=Was && V.Playing!=Cue::None)
    {
        StopConvoySound();
        constexpr Event Events[]={Event::Start,Event::Signal,Event::Swap,Event::Breakdown,
            Event::Rescue,Event::Solo,Event::Crew,Event::Finish};
        ConvoySound(Events[int(V.Playing)-1]);
    }
    return O.Active() && (Act || Tab || Pick || Controls.Conflict || Hit(EKeys::I) || Back);
}
