// Город без заданий. За рулём и на правом сиденье используются роли
// после обработки F и Tab. Не запускаем съёмку, диалог или запись слота.
#include "PosadkaFreeRider.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaExpression.h"
#include "PosadkaHandset.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

void APosadkaMode::TickFreeRider(float Dt)
{
    // Эти же компоненты ставят кадр у вокзала и в главе с мешапом.
    if (!bFreeDuo || bStory || bChapters) return;
    const auto Hide=[this]()
    {
        if (IsValid(Passenger)) Passenger->SetVisibility(false,true);
        if (IsValid(HandsetMesh)) HandsetMesh->SetVisibility(false);
    };
    const bool bUtug=Story.Partner()==PosadkaStory::Hero::Utyug;
    if (Walker || bGarage || bTakingShots || bLeadPending || !Error.IsEmpty() ||
        Variant!=PosadkaLineup::Torp || !IsValid(Car) || !IsValid(Car->Body) ||
        !IsValid(Driver) || Driver->GetPawn()!=Car || Car->IsParked() ||
        !IsValid(Car->Pilot) || !Car->Pilot->HasRole(!bUtug))
    {
        if (FreeRiderRole!=INDEX_NONE) Hide();
        FreeRiderRole=INDEX_NONE;
        FreeRiderSeconds=FreeRiderIdle=0.;
        return;
    }

    const bool Replaced=(IsValid(Passenger) && Passenger->GetOwner()!=Car) ||
        (IsValid(HandsetMesh) && HandsetMesh->GetOwner()!=Car);
    if (Replaced)
    {
        Hide();
        Passenger=nullptr;
        HandsetMesh=nullptr;
    }
    const int32 Role=bUtug ? 1:0;
    const bool Fresh=Replaced || FreeRiderRole!=Role;
    if (Fresh)
    {
        FreeRiderRole=Role;
        FreeRiderSeconds=FreeRiderIdle=0.;
    }
    else
    {
        const double Step=!bMap && std::isfinite(Dt) ? std::clamp(double(Dt),0.,.1):0.;
        FreeRiderSeconds=std::fmod(FreeRiderSeconds+Step,2496.);
        FreeRiderIdle+=Step;
        // После ошибки ассета не грузим его каждый кадр. Смена роли и
        // новая посадка всегда идут сразу, даже при закрытии меню.
        if (FreeRiderIdle<0.) return;
        if (IsValid(Passenger) && IsValid(HandsetMesh) && Passenger->IsVisible() &&
            HandsetMesh->IsVisible() && FreeRiderIdle<1./24. && !Car->RoadFace.Reflex()) return;
        FreeRiderIdle=std::fmod(FreeRiderIdle,1./24.);
    }

    if (!IsValid(HandsetMesh)) HandsetMesh=PosadkaStory::MakeHandset(Car->Body);
    if (!IsValid(Passenger) && IsValid(HandsetMesh))
    {
        Passenger=NewObject<UPosadkaHero>(Car);
        Passenger->SetupAttachment(Car->Body);
        Passenger->SeatPassenger(bUtug);
        Passenger->RegisterComponent();
    }
    // В первом кадре точно та же опора кистей, что в конце посадки.
    // Утюг чуть раньше поднимает взгляд от экрана к другу.
    const float Seconds=float(FreeRiderSeconds);
    const auto Grip=PosadkaPassenger::Cruise(bUtug,Seconds);
    PosadkaFace::Cue Reaction{};
    Car->RoadFace.Blend(Reaction,true,bUtug);
    if (!IsValid(Passenger) || !IsValid(HandsetMesh) ||
        !Passenger->Photograph(bUtug,Grip,Seconds,&Reaction))
    {
        Hide();
        FreeRiderIdle=-1.;
        return;
    }
    HandsetMesh->SetRelativeLocationAndRotation(FVector(Grip.X,Grip.Y,Grip.Z),FRotator(Grip.Pitch,Grip.Yaw,Grip.Roll));
    if (!Passenger->IsVisible()) Passenger->SetVisibility(true,true);
    if (!HandsetMesh->IsVisible()) HandsetMesh->SetVisibility(true);
}
