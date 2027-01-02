// Ручная посадка. Только на Читырке есть обмеренные траектории четырёх
// створок. Крепления, состояние кузова и владение машиной здесь не меняем.
#include "PosadkaDoorSwing.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace PosadkaDoorway
{
static Hinge TorpAxis(int I)
{
    constexpr int Id=PosadkaLineup::Torp;
    return Hinge::From(I,PosadkaPanels::Cut[PosadkaPanels::Profile(Id,PosadkaLineup::Cars[Id].Base)]);
}
}

// Determine which door each actor is next to once, before the pull. A
// failed sweep never changes the selected side or teleports a pawn.
unsigned APosadkaMode::DoorTargets(bool FromSeat,bool Both) const
{
    if (!IsValid(Car) || Car->VersionIndex()!=PosadkaLineup::Torp) return 0;
    FVector First;
    unsigned Mask=0;
    for (int I=0;I<(Both ? 2:1);++I)
    {
        FVector At;
        if (FromSeat)
        {
            if (!APosadkaWalker::PlanExit(Car,I!=0,At,I ? &First:nullptr)) break;
            if (!I) First=At;
        }
        else
        {
            const auto* Person=I ? Companion:Walker;
            if (!IsValid(Person)) continue;
            At=Person->GetActorLocation();
        }
        const auto P=Car->Body->GetComponentTransform().InverseTransformPosition(At);
        const auto Mark=PosadkaDoorway::Locate(PosadkaLineup::Torp,P.X,P.Y);
        if (FixedDoor(Mark) && std::hypot(Mark.X-P.X,Mark.Y-P.Y)<90.)
            Mask|=1u<<(Mark.Leaf()-8);
    }
    return Mask;
}

void APosadkaMode::TickDoorExit(float Dt,PosadkaDoorway::Action Previous,bool Pressed,bool Both)
{
    const unsigned Mask=Previous.Now==PosadkaDoorway::Phase::Unlatch ?
        Previous.Doors:DoorTargets(true,Both);
    if (Mask && (Driver->GetPawn()!=Car || Driver->GetViewTarget()!=Car || Driver->IsInputKeyDown(EKeys::W) ||
        Driver->IsInputKeyDown(EKeys::S) || Driver->WasInputKeyJustPressed(EKeys::E))) return;
    Boarding=Previous;
    if (!Boarding.StartExit(Dt,Pressed,Mask)) return;
    Boarding={};
    // Leave repeats ground, speed, capsule and possession checks at the
    // actual transfer. A moving obstacle may have occupied the landing.
    Walker=APosadkaWalker::Leave(Car,Driver,Both ? &Companion:nullptr,Story.Lead==PosadkaStory::Hero::Utyug);
    if (Walker) Boarding.Leave(Mask & DoorTargets(false,IsValid(Companion)));
}

FVector APosadkaMode::DoorHandle(const PosadkaDoorway::Mark& Mark,FVector& Inward) const
{
    Inward=FVector(0,0,0);
    const FVector Point(Mark.X,Mark.Y,Mark.Z);
    if (Car->VersionIndex()!=PosadkaLineup::Torp || !FixedDoor(Mark))
        return Car->GetActorTransform().TransformPosition(Point);
    const int I=Mark.Leaf();
    const auto D=Car->IsDamaged() ? Car->Bodies.Panels().Live(I,Car->Bodies.Grid,
        {Mark.X,Mark.Y,Mark.Z}):PosadkaDamage::Point{};
    // Includes suspension attitude, the actual limited angle and any
    // small deformation of the outer skin at the pull.
    const auto& Panel=Car->Skin[I]->GetComponentTransform();
    Inward=Panel.TransformVectorNoScale(FVector(0,Mark.Y<0. ? 1.:-1.,0));
    return Panel.TransformPosition(Point+FVector(D.X,D.Y,D.Z));
}

void APosadkaMode::ResetDoorPanels()
{
    Boarding={};
    UpdateDoorPanels(0.f,true);
}

void APosadkaMode::UpdateDoorPanels(float Dt,bool ResetNow)
{
    const bool Torp=IsValid(Car) && Car->VersionIndex()==PosadkaLineup::Torp;
    const bool Reset=ResetNow || !Torp || bGarage || !Error.IsEmpty() || !(Dt>=0.f && Dt<=.25f);
    for (int I=0;I<4;++I)
    {
        const int Id=I+8;
        const bool Requested=!Reset && (Boarding.Doors & (1u<<I));
        auto& Last=DoorTravel[I];
        if (!Requested && !Last) continue;
        auto* Part=Torp ? Car->Skin[Id]:nullptr;
        if (DoorOwner[I].Get()!=Part) Last=0.;
        DoorOwner[I]=Part;
        if (!IsValid(Part)) {Last=0.; continue;}
        auto& Rack=Car->Bodies.Panels();
        // A released leaf is already in the solver's frame. Never reset
        // a swinging or free panel to the local origin.
        if (Rack.Get(Id,{}).Mode!=0) {Last=0.; continue;}
        const double Step=Dt/PosadkaDoorway::Action::Swing;
        const double Goal=Requested ? Boarding.Stroke():0.;
        double T=Reset || Rack.Broken(Id) ? 0.:std::clamp(Goal,Last-Step,Last+Step);
        if (!T && !Last) continue;
        const auto Axis=PosadkaDoorway::TorpAxis(Id);
        const auto& Body=Car->Body->GetComponentTransform();
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaDoorSwing),false,Car);
        const auto Blocked=[&](const PosadkaDoorway::Bounds& B)
        {
            const FVector Low(B.Min.X,B.Min.Y,B.Min.Z),High(B.Max.X,B.Max.Y,B.Max.Z);
            const auto Centre=Body.TransformPosition((Low+High)*.5);
            return GetWorld()->OverlapBlockingTestByChannel(Centre,Body.GetRotation(),ECC_Pawn,
                FCollisionShape::MakeBox((High-Low)*.5),Query);
        };
        const double Want=PosadkaDoorway::Action::Ease(T);
        const double Free=Axis.Free(Want,Blocked);
        if (Free<Want)
        {
            // Keep the clock at the obstruction. If a pedestrian moves
            // away, the next frame continues from the actual opening.
            double Low=0.,High=1.;
            for (int K=0;K<20;++K)
            {
                const double Mid=.5*(Low+High);
                if (PosadkaDoorway::Action::Ease(Mid)<=Free) Low=Mid; else High=Mid;
            }
            T=Low;
        }
        if (Last!=T)
        {
            const FVector Pin(Axis.Pin.X,Axis.Pin.Y,Axis.Pin.Z);
            const auto Swing=FRotator(0.,Axis.Degrees(PosadkaDoorway::Action::Ease(T)),0.).Quaternion();
            Part->SetRelativeLocationAndRotation(Pin-Swing.RotateVector(Pin),Swing);
        }
        Last=T;
    }
}
