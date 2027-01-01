// Царёв и Утюг меняются местами только после успешной передачи ключей.
// Обе фигуры и телефон двигаются вместе с подрессоренным кузовом.
#include "PosadkaPhoneClose.h"
#include "PosadkaDelivery.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaCivilCar.h"
#include "PosadkaHandset.h"
#include "PosadkaHero.h"
#include "PosadkaKros.h"
#include "Components/StaticMeshComponent.h"
#include "ProceduralMeshComponent.h"

void APosadkaMode::HidePassenger()
{
    PhoneTake={};
    bPhoneInsert=false;
    if (IsValid(Passenger)) Passenger->SetVisibility(false,true);
    if (IsValid(HandsetMesh)) HandsetMesh->SetVisibility(false);
}

void APosadkaMode::TickPassenger(float Dt)
{
    if (!bStory || !PhoneTake.Seated(Story) || Walker || IsValid(Kros) || bGarage ||
        Variant!=PosadkaLineup::Torp || !IsValid(Car) || Car->IsParked() ||
        !IsValid(Car->Pilot) || !Car->Pilot->HasRole(Story.Lead==PosadkaStory::Hero::Utyug))
    {
        if (PhoneTake.Active) HidePassenger();
        return;
    }

    float Horizontal=PhoneTake.Yaw,Vertical=PhoneTake.Pitch;
    if (Story.Mode==PosadkaStory::Phase::Brake)
    {
        const int Index=StationPickup.Target(Traffic);
        if (Civilians.IsValidIndex(Index) && IsValid(Civilians[Index]) && IsValid(Civilians[Index]->Body))
        {
            using PosadkaStory::StationLens;
            const auto& Cab=Car->Body->GetComponentTransform();
            const auto& Taxi=Civilians[Index]->Body->GetComponentTransform();
            const auto Target=Taxi.TransformPosition(FVector(StationLens::X(Story.Framing),0,StationLens::CentreZ));
            const auto Local=Cab.InverseTransformPosition(Target)-FVector(8,30,115);
            if (Local.X>0)
            {
                const auto Look=Local.Rotation();
                Horizontal=float(Look.Yaw);
                Vertical=float(Look.Pitch);
            }
        }
    }
    const bool bFresh=!PhoneTake.Active || PhoneTake.Actor!=Story.Partner();
    const bool bInsert=PosadkaPassenger::PhoneInsert(Story);
    const bool bReact=Story.Mode==PosadkaStory::Phase::Travel && !bInsert && Car->RoadFace.Active();
    // 1,9 с крупного плана следуют за временем сцены без ограничения покоя 24 Гц.
    if (!PhoneTake.Tick(Story,Dt,Horizontal,Vertical) && !bInsert && !bPhoneInsert &&
        !(bReact && Car->RoadFace.Reflex())) return;
    bPhoneInsert=bInsert;
    const bool bUtug=PhoneTake.Actor==PosadkaStory::Hero::Utyug;
    if (bFresh)
    {
        if (!IsValid(HandsetMesh)) HandsetMesh=PosadkaStory::MakeHandset(Car->Body);
        if (!IsValid(Passenger) && IsValid(HandsetMesh))
        {
            Passenger=NewObject<UPosadkaHero>(Car);
            Passenger->SetupAttachment(Car->Body);
            Passenger->SeatPassenger(bUtug);
            Passenger->RegisterComponent();
        }
    }
    if (!IsValid(HandsetMesh) || !IsValid(Passenger)) return;
    if (!bFresh && !Passenger->IsVisible()) return;
    const auto Grip=bInsert ? PosadkaPassenger::ShowPrint(bUtug,float(Story.Time)) :
        PosadkaPassenger::At(bUtug,PhoneTake.Raise(),PhoneTake.Yaw,PhoneTake.Pitch,PhoneTake.Seconds,PhoneTake.Turn);
    auto Reaction=Story.Mode==PosadkaStory::Phase::Travel ?
        PosadkaFace::Passing(Story,Story.Partner(),Talk) :
        PosadkaFace::Story(Story,Story.Partner(),
            Dispute.Open() ? Dispute.Exchange(Story):PosadkaStory::CurrentLine(Story,Reel.Solved,Order.Copied),
            Dispute.Open() ? Dispute.Time:Story.Time,Dispute.Open());
    if (bReact) Car->RoadFace.Blend(Reaction,true,bUtug);
    if (!Passenger->Photograph(bUtug,Grip,PhoneTake.Seconds,&Reaction))
    {
        // При нехватке ассетов не оставляем копию водителя или висящий предмет.
        Passenger->SetVisibility(false,true);
        HandsetMesh->SetVisibility(false);
        return;
    }
    HandsetMesh->SetRelativeLocationAndRotation(FVector(Grip.X,Grip.Y,Grip.Z),FRotator(Grip.Pitch,Grip.Yaw,Grip.Roll));
    if (bFresh)
    {
        Passenger->SetVisibility(true,true);
        HandsetMesh->SetVisibility(true);
    }
}
