#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaSmokeGate.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

namespace
{
void YardBlock(USceneComponent* Parent,FVector Middle,FVector Half)
{
    auto* Box=NewObject<UBoxComponent>(Parent->GetOwner());
    Box->SetupAttachment(Parent);
    Box->InitBoxExtent(Half);
    Box->SetRelativeLocation(Middle);
    Box->SetGenerateOverlapEvents(false);
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Box->SetCollisionObjectType(ECC_WorldStatic);
    Box->SetCollisionResponseToAllChannels(ECR_Block);
    Box->RegisterComponent();
}
}

void APosadkaMode::ClearSmokeWorld()
{
    if (IsValid(YardFence)) YardFence->Destroy();
    YardFence=nullptr;
    YardGrip=YardLeaf=nullptr;
    AshYard.Ready=false;
    SmokeAmbience(false,0.f,0.f);
    SmokePlume(0.f,false);
}

void APosadkaMode::UpdateSmokeWorld(float Dt)
{
    using PosadkaSmoke::Wicket;
    auto& V=AshYard;
    V.Ready=V.Foot=V.AtDoor=V.AtGate=V.AtExit=V.Walking=false;
    if (!IsValid(Car)) {ClearSmokeWorld();return;}
    const auto C=Car->GetActorLocation(),F=Car->GetActorForwardVector();
    const bool Foot=IsValid(Walker);
    const auto Person=Foot ? Walker->GetActorLocation():C;
    const double X=C.X*.01,Y=C.Y*.01,P=Person.X*.01,Q=Person.Y*.01;
    const double ToCar=Wicket.Range(X,Y),ToFoot=Wicket.Range(P,Q);
    const double Range=std::min(ToCar,ToFoot);
    const int N=Chapters.Book.Page;
    const bool Here=PosadkaSmoke::Page(N);
    if (Range>110.) {ClearSmokeWorld();return;}
    if (YardFence && (!IsValid(YardFence) || !IsValid(YardLeaf) || !IsValid(YardGrip))) ClearSmokeWorld();
    // Держим створку и огонь в кадре и после звонка из палаты, пока не уйдём.
    const bool Live=!bMap && !bGarage && !Chapters.Open;
    const bool Fire=Live && (Here || (N==21 && IsValid(YardFence))) && ToFoot<60.;
    const auto Caller=V.Neighbour();
    SmokeAmbience(Fire,float(Caller.X),float(Caller.Y));
    SmokePlume(Dt,Fire);
    if (!Live) return;
    if (Here && Range<85. && !YardFence && ToCar>4.3 && (!Foot || ToFoot>2.3))
    {
        auto* World=GetWorld();
        const double Co=std::cos(Wicket.Yaw),Si=std::sin(Wicket.Yaw);
        double Z=0.;
        for (double Side:{-165.,-63.,63.,165.})
        {
            const FVector L(100.*Wicket.X-Si*Side,100.*Wicket.Y+Co*Side,-3.28);
            FHitResult Hit;
            if (!World->LineTraceSingleByObjectType(Hit,L+FVector(0,0,100),L-FVector(0,0,100),
                FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(SCENE_QUERY_STAT(SmokeGround),true,Car)) ||
                Hit.bStartPenetrating || !(Hit.ImpactNormal.Z>=.83) ||
                !std::isfinite(Hit.ImpactPoint.Z) || std::abs(Hit.ImpactPoint.Z-L.Z)>15.) return;
            if (std::abs(Side)==63.) Z+=.5*Hit.ImpactPoint.Z;
        }
        YardFence=World->SpawnActor<AActor>();
        if (!IsValid(YardFence)) {YardFence=nullptr;return;}
        auto* Root=NewObject<USceneComponent>(YardFence);
        YardFence->SetRootComponent(Root);
        Root->SetWorldLocationAndRotation(FVector(100.*Wicket.X,100.*Wicket.Y,Z),
            FRotator(0.,FMath::RadiansToDegrees(Wicket.Yaw),0.));
        Root->RegisterComponent();
        auto* Panels=PosadkaStory::MakeProp(Root,PosadkaSmoke::Posts(),nullptr);
        YardLeaf=PosadkaStory::MakeProp(Root,PosadkaSmoke::Leaf(false),nullptr);
        if (!IsValid(Panels) || !IsValid(YardLeaf)) {ClearSmokeWorld();return;}
        YardGrip=PosadkaStory::MakeProp(YardLeaf,PosadkaSmoke::Grip(),nullptr);
        if (!IsValid(YardGrip)) {ClearSmokeWorld();return;}
        YardGrip->SetRelativeLocation(FVector(0.,106.,100.));
        YardGrip->SetVisibility(true);
        Panels->SetVisibility(true);
        YardLeaf->SetVisibility(true);
        YardLeaf->SetRelativeLocation(FVector(0.,-56.,0.));
        for (const double Sign:{-1.,1.})
        {
            YardBlock(Root,FVector(-4.,114.*Sign,68.),FVector(7.,56.,68.));
            YardBlock(Root,FVector(-4.,63.*Sign,164.),FVector(7.,6.,28.));
        }
        YardBlock(YardLeaf,FVector(-2.,56.,95.),FVector(6.,55.,89.));
    }
    if (!IsValid(YardLeaf)) return;
    // Пока человек в секторе хода, не вращать ни сетку, ни её дочерний коллайдер.
    const double A=Wicket.Ahead(P,Q),R=Wicket.Right(P,Q);
    const bool Swept=Foot && A>-.40 && R>-1.16 && std::hypot(A,R+.56)<1.56;
    V.Blocked=Swept || ToCar<=3.8;
    if (!Here) return;
    V.Ready=true;
    if (Foot)
    {
        FVector Eye;
        FRotator View;
        Driver->GetPlayerViewPoint(Eye,View);
        const bool Ground=Driver->GetPawn()==Walker && Walker->HasHero() &&
            Walker->GetCharacterMovement()->IsMovingOnGround() &&
            std::abs(Person.Z-YardFence->GetActorLocation().Z)<166.;
        V.Walk({X,Y,std::atan2(F.Y,F.X)},P,Q,V.Insert() ? Wicket.Yaw-3.14159265359:
            FMath::DegreesToRadians(double(View.Yaw)),
            Ground,Walker->GetVelocity().SizeSquared()<100.);
    }
}

void APosadkaMode::PoseSmokeGate()
{
    if (bGarage || bMap || Chapters.Open || !IsValid(YardLeaf) || !IsValid(YardGrip)) return;
    const auto& V=AshYard;
    const int N=Chapters.Book.Page;
    const bool Here=PosadkaSmoke::Page(N);
    YardGrip->SetRelativeRotation(FRotator(0.,0.,Here ? V.Roll():0.));
    if (!V.Blocked)
        YardLeaf->SetRelativeRotation(FRotator(0.,Here ? V.Angle():N>20 ? -98.:0.,0.));
}
