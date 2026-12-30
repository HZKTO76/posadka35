// Пешая пара. Проверка маршрута не перемещает персонажа и не меняет мир.
#include "PosadkaWalker.h"
#include "PosadkaCar.h"
#include "PosadkaLineup.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"

void APosadkaWalker::GuideCompanion(float Dt,APosadkaWalker* Leader)
{
    using namespace PosadkaFollow;
    const auto AsPoint=[](FVector P){return Point{P.X,P.Y,P.Z};};
    auto* Movement=GetCharacterMovement();
    const FVector Here=GetActorLocation();
    if (!GetController()) ConsumeMovementInputVector();
    if (!IsValid(Leader) || !IsValid(Leader->ParkedCollision) || GetController())
    {
        Route.Reset();
        Movement->bRunPhysicsWithNoController=false;
        return;
    }
    auto* Vehicle=Cast<APosadkaCar>(Leader->ParkedCollision->GetOwner());
    const FVector There=Leader->GetActorLocation();
    const bool Near=FVector::DistSquared(Here,There)<=CallRange*CallRange;
    const bool Following=Route.Following() && Near && IsValid(Vehicle) && Vehicle->IsParked();
    // Не симулируем свободное падение оставленного героя при выгрузке
    // его квартала вдали от игрока. После команды «Подожди» сначала тормозим.
    Movement->bRunPhysicsWithNoController=Following || (Near && GetVelocity().SizeSquared()>1.);
    if (Following && Movement->MovementMode==MOVE_None) Movement->SetDefaultMovementMode();
    const bool Grounded=Leader->GetCharacterMovement()->IsMovingOnGround();
    Stops Car;
    bool AtCar=false,Ready=false;
    if (Following && FVector::DistSquared2D(Here,Vehicle->GetActorLocation())<900.*900.)
    {
        AtCar=Grounded && Leader->CanReturn(Vehicle);
        Ready=AtCar && CanReturn(Vehicle);
        const auto& Box=PosadkaLineup::Layout(Vehicle->VersionIndex()).Parked;
        const auto Frame=Vehicle->GetActorTransform();
        Car.Available=true;
        for (int I=0;I<4;++I)
        {
            const double X=I<2 ? 1.:-1.,Y=I%2 ? 1.:-1.;
            Car.Corners[I]=AsPoint(Frame.TransformPosition({X*(Box.X+75.),Y*(Box.Y+75.),89.}));
            Car.Doors[I]=AsPoint(Frame.TransformPosition({X*55.,Y*(Box.Y+70.),89.}));
        }
    }
    bool FloorChecked=false,HasFloor=false;
    double StartZ=0.;
    auto Clear=[&](Point From,Point& To)
    {
        // Остальные персонажи, борта машины и ограды блокируют канал Pawn.
        // Точка ведущего допустима как направление. Дистанцию держит Trail.
        FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaFollow),false,this);
        Query.AddIgnoredActor(Leader);
        const auto* Capsule=GetCapsuleComponent();
        const double Half=Capsule->GetScaledCapsuleHalfHeight();
        const FVector A(From.X,From.Y,From.Z),B(To.X,To.Y,To.Z);
        const int32 Samples=FMath::Max(1,FMath::CeilToInt(float(FVector::Dist2D(A,B)/55.)));
        if (!FloorChecked)
        {
            FloorChecked=true;
            FHitResult Start;
            const FVector Foot=A-FVector(0,0,Half);
            HasFloor=GetWorld()->LineTraceSingleByChannel(Start,Foot+FVector(0,0,12.),Foot-FVector(0,0,12.),
                ECC_Pawn,Query) && !Start.bStartPenetrating && Start.ImpactNormal.Z>=.75 && Start.GetActor()!=Vehicle;
            if (HasFloor) StartZ=Start.ImpactPoint.Z;
        }
        if (!HasFloor) return false;
        double FloorZ=StartZ;
        for (int32 I=1;I<=Samples;++I)
        {
            const double T=double(I)/Samples;
            FVector P=A+(B-A)*T;
            P.Z=FloorZ+36.1;
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,72.2),ECC_Pawn,Query) ||
                Hit.bStartPenetrating || Hit.ImpactNormal.Z<.75 || Hit.GetActor()==Vehicle ||
                FMath::Abs(Hit.ImpactPoint.Z-FloorZ)>36.) return false;
            FloorZ=Hit.ImpactPoint.Z;
        }
        if (FMath::Abs(FloorZ+Half-B.Z)>38.) return false;
        To.Z=FloorZ+Half;
        // Нижняя полоса под пороги и бордюры. Окончательный шаг выполняет
        // полная капсула CharacterMovement с учётом новых препятствий.
        const auto Body=FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),float(Half-12.));
        return !GetWorld()->SweepTestByChannel(A+FVector(0,0,12.),FVector(To.X,To.Y,To.Z+12.),
            FQuat::Identity,ECC_Pawn,Body,Query);
    };
    const auto Command=Route.Step(Dt,AsPoint(Here),AsPoint(There),Grounded,AtCar,Ready,Car,Clear);
    if (!Following || !(Command.Speed>0.) || Movement->IsFalling()) return;
    Movement->MaxWalkSpeed=float(Command.Speed);
    AddMovementInput(FVector(Command.Direction.X,Command.Direction.Y,0.),1.f,true);
}
