#include "PosadkaMode.h"
#include "PosadkaBeatPose.h"
#include "PosadkaCar.h"
#include "PosadkaHandset.h"
#include "PosadkaHero.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

// Режимы «Два ключа» и глав взаимоисключающие. Используем одно
// пассажирское место, штатное крепление телефона и выбранный костюм.
void APosadkaMode::TickBeatRider(float Dt)
{
    if (!bChapters || Chapters.Book.Page!=18 || !BeatRide.Taken || Walker || bGarage ||
        !IsValid(Car) || Variant!=PosadkaLineup::Torp || Car->IsParked() ||
        Story.Lead!=PosadkaStory::Hero::Utyug || !IsValid(Car->Pilot) ||
        !Car->Pilot->HasRole(true) || Driver->GetPawn()!=Car)
    {
        if (bBeatRider) HidePassenger();
        bBeatRider=false;
        RiderClock=0.;
        return;
    }
    const bool NewPhone=!IsValid(HandsetMesh);
    if (NewPhone) HandsetMesh=PosadkaStory::MakeHandset(Car->Body);
    if (!IsValid(Passenger) && IsValid(HandsetMesh))
    {
        Passenger=NewObject<UPosadkaHero>(Car);
        Passenger->SetupAttachment(Car->Body);
        Passenger->SeatPassenger(false);
        Passenger->RegisterComponent();
    }
    if (std::isfinite(Dt) && Dt>0.f) RiderClock=std::fmod(RiderClock+Dt,2512.);
    const auto Grip=PosadkaBeat::Hands(BeatRide,float(RiderClock));
    auto Cue=PosadkaBeat::Expression(BeatRide,false,BeatRide.Track(Chapters.Book));
    Car->RoadFace.Blend(Cue,true,false);
    if (!IsValid(Passenger) || !IsValid(HandsetMesh) ||
        !Passenger->Photograph(false,Grip,float(RiderClock),&Cue))
    {
        HidePassenger();
        bBeatRider=false;
        return;
    }
    HandsetMesh->SetRelativeLocationAndRotation(FVector(Grip.X,Grip.Y,Grip.Z),FRotator(Grip.Pitch,Grip.Yaw,Grip.Roll));
    if (NewPhone || !bBeatRider || !Passenger->IsVisible())
    {
        Passenger->SetVisibility(true,true);
        HandsetMesh->SetVisibility(true);
    }
    bBeatRider=true;
}
