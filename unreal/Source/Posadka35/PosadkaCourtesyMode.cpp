#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickCourtesy(float Dt)
{
    namespace X=PosadkaCourtesy;
    using P=X::Phase;
    auto& V=Motel.Courtesy;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Tab=Hit(EKeys::Tab),Back=Hit(EKeys::BackSpace),Replay=Hit(EKeys::R);
    const bool Act=!Tab && Hit(EKeys::E);
    if (B.Page!=55 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    const bool Friend=Story.Lead==PosadkaStory::Hero::Utyug;
    if (!V.Active())
    {
        if (Back && CourtesyOrder.Active() && CanPassKey()) {CourtesyOrder={};SaveChapters();return true;}
        if (Tab)
        {
            if (!Replay && CanPassKey()) PassKey();
            return true;
        }
        const auto Parking=Car->GetActorLocation();
        if (!Act || Replay || Friend!=X::Partner(CourtesyOrder.Resume) || !CanPassKey() ||
            !(X::Distance(.01*Parking.X,.01*Parking.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=55;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,CourtesyOrder);
        bCourtesyMissing=!StartStarlet();
        if (bCourtesyMissing) StopStarlet();
        else if (V.Audible()) CourtesySound();
        return true;
    }
    if (Back || Friend!=X::Partner(V.Now)) {StopStarlet();return true;}
    if (!std::isfinite(Dt) || Dt<=0.f) return true;
    const bool Change=(Tab && V.Now==P::Switch && !Replay) || (Replay && Friend);
    if (Change)
    {
        // У сцены своя камера. UpdateStarlet проверяет её, пешку и обоих актёров.
        // В кадре они остаются на своих местах. Меняется только игрок и пилот машины.
        if (!UpdateStarlet()) {StopStarlet();return true;}
        const double Speed=Car->GetVelocity().Size()*.036;
        if (!Driver->HasAuthority() || !IsValid(Car->Pilot) || !Car->Pilot->HasRole(Friend) ||
            !Car->bGrounded || !(Speed<1.) ||
            !Story.Transfer(Speed,true,true,[this,Friend](){return Car->Pilot->SetPartner(!Friend);}))
        {
            bCourtesyMissing=true;
            return true;
        }
    }
    if (Change || Replay) bCourtesyMissing=false;
    const int Pick=Tab ? 0:Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:0;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopCourtesySound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act,Tab);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==CourtesyOrder && B.Record(V.Pick,true))
    {
        StopStarlet();CourtesyOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=CourtesyOrder)
    {
        CourtesyOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now!=Was || Replay)
    {
        bCourtesyMissing=false;
        if (V.Audible()) CourtesySound();
        else StopCourtesySound();
    }
    return true;
}
