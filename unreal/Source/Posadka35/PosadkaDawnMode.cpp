#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaDawnRoad.h"
#include "PosadkaDawnCues.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

// Если сессию прервала потеря камеры, машины или контроллера, лекарства
// остаются у Утюга. Возврат по E начинается со стука, без старых попаданий.
void APosadkaMode::LeaveDawn()
{
    auto Journey=Motel.Trip;
    StopStarlet();
    Journey.Room();
    Journey.Cut(PosadkaDawn::Phase::Home);
    Motel.Trip=Journey;
}

bool APosadkaMode::TickDawn(float Dt)
{
    using PosadkaDawn::Phase;
    namespace Road=PosadkaDawn::Road;
    auto& V=Motel.Trip;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Decision(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter));
    const int Pick=Decision.Pick;
    const bool Act=Decision.Use;
    const bool Exit=Hit(EKeys::BackSpace) || Hit(EKeys::I);
    const bool Safe=IsValid(Car) && !Pursuit.Stars && !Car->TyreState().Overturned &&
        ChapterRole() && Variant==PosadkaLineup::Torp;
    const bool Interrupt=Hit(EKeys::F) || Hit(EKeys::F6) || Hit(EKeys::PageDown) ||
        Hit(EKeys::G) || Hit(EKeys::M) || Hit(EKeys::Tab);
    if (B.Page!=28)
    {
        if (V.Inside()) StopStarlet();
        V={};
        return false;
    }
    if (V.Inside())
    {
        if (!Safe || Exit || Interrupt || Walker)
        {
            LeaveDawn();
            return true;
        }
        const auto Before=V.Now;
        const bool Again=Decision.Retry;
        if (Again) {StopDawnSound();V.Room();}
        else V.Advance(Dt,Pick,Act);
        Motel.T=V.T;Motel.Clock=V.Clock;
        if (!UpdateStarlet()) {LeaveDawn();return true;}
        if (!Again && Act && Before==Phase::Review)
        {
            const int Result=V.Choice();
            const bool Echo=V.Duet();
            StopStarlet();
            if (B.Record(Result,true)) {B.DawnEcho=Echo;SaveChapters();}
            return true;
        }
        if (Again || Before!=V.Now)
            if (const auto Sound=PosadkaDawn::Cue(V)) DawnSound(*Sound);
        return true;
    }
    if (V.Active() && Exit)
    {
        if (Hit(EKeys::BackSpace))
        {
            const bool Saved=V.Route!=0;
            V={};
            if (Saved) SaveChapters();
        }
        else if (!V.Route) V={};
        return true;
    }
    // При выборе поездки не передавать E+R общему сбросу автомобиля.
    if (Safe && !Interrupt && Decision.EntryConflict &&
        (V.Now==Phase::Offer || V.Now==Phase::Collect || CanEnterStarlet())) return true;
    if (!Safe || Interrupt || Hit(EKeys::R))
    {
        if (V.Now==Phase::Collect) V.Cut(Phase::Outbound);
        if (V.Now==Phase::Offer) V={};
        // Tab возможен из загруженного слота за Царёва. В пути за лекарством
        // не даём раненому внезапно сменить водителя.
        return V.Route && ChapterRole() && Hit(EKeys::Tab);
    }
    const bool Stopped=!Walker && CanPassKey();
    if (!V.Active())
    {
        if (!Act || !(Stopped || (Walker && CanEnterStarlet()))) return false;
        V.Cut(Phase::Offer);
        return true;
    }
    V.Advance(Dt,0,false);
    if (V.Now==Phase::Offer)
    {
        if (!Stopped && !Walker) {V={};return false;}
        if (Pick && V.Choose(B,Pick)) SaveChapters();
        return Pick || Act;
    }
    const auto P=Car->GetActorLocation();
    if (!Stopped || Road::Distance({P.X*.01,P.Y*.01},V.Destination())>Road::Radius)
    {
        if (V.Now==Phase::Collect) V.Cut(Phase::Outbound);
        return false;
    }
    if (V.Now==Phase::Collect)
    {
        if (Pick==V.Seal())
        {
            V.Cut(Phase::Home);
            V.Wait=0.;
            SaveChapters();
        }
        else if (Pick) V.Wait=1.5;
        return Pick || Act;
    }
    if (!Act) return false;
    if (V.Now==Phase::Outbound) {V.Cut(Phase::Collect);return true;}
    Motel.Number=28;Motel.T=Motel.Clock=0.;
    Motel.Now=PosadkaStarlet::Step::Bed;
    V.Room();
    if (!StartStarlet())
    {
        LeaveDawn();
        return true;
    }
    DawnSound(PosadkaDawn::Foley::Event::Knock);
    return true;
}
