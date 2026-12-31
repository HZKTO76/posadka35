#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaBankYardSet.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

void APosadkaMode::ClearBankYard()
{
    if (IsValid(YardWorks)) YardWorks->Destroy();
    YardWorks=nullptr;
    YardRetryAt=0.;
}

void APosadkaMode::UpdateBankYard()
{
    namespace R=PosadkaBankYard::Road;
    namespace S=PosadkaBankYard::Set;
    static_assert(PosadkaBankYard::Limit==15., "Update temporary 15 km/h sign");
    if (!bChapters || !IsValid(Car)) {ClearBankYard();return;}
    const FVector Origin(R::Repair.X*100.,R::Repair.Y*100.,0.);
    const double Distance2=FVector::DistSquared2D(Car->GetActorLocation(),Origin);
    // Короткий и длинный пути сходятся у банка. Участок не исчезает сразу в зеркале.
    if (Distance2>14500.*14500. || (Chapters.Book.Page!=53 && Distance2>8500.*8500.))
    {
        ClearBankYard();return;
    }
    if (IsValid(YardWorks) || Chapters.Book.Page!=53 || Distance2>11000.*11000. ||
        bMap || bGarage || Walker || Distance2<850.*850.) return;
    auto* World=GetWorld();
    if (!World || World->GetTimeSeconds()<YardRetryAt) return;
    YardRetryAt=World->GetTimeSeconds()+1.;
    const double C=std::cos(R::RepairYaw),D=std::sin(R::RepairYaw);
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(BankYardFloor),true,Car);
    const auto Height=[&](double X,double Y,double& H)
    {
        const FVector P=Origin+FVector(X*C-Y*D,X*D+Y*C,0.);
        FHitResult Hit;
        if (!World->LineTraceSingleByObjectType(Hit,P+FVector(0.,0.,290.),P-FVector(0.,0.,90.),
            FCollisionObjectQueryParams(ECC_WorldStatic),Params) || Hit.bStartPenetrating ||
            !(Hit.ImpactNormal.Z>.95)) return false;
        H=Hit.ImpactPoint.Z;
        return true;
    };
    S::Ground Land;
    if (!Land.Survey(Height)) return;
    auto* Site=World->SpawnActor<AActor>();
    if (!IsValid(Site)) return;
    auto* Root=NewObject<USceneComponent>(Site);
    Site->SetRootComponent(Root);
    Root->SetWorldLocationAndRotation(Origin,FRotator(0.,FMath::RadiansToDegrees(R::RepairYaw),0.));
    Root->RegisterComponent();
    // MakeProp создаёт одну секцию без коллизии, перекрытий и изменений навигации.
    auto* Deck=PosadkaStory::MakeProp(Root,S::Build(Land),nullptr);
    if (!IsValid(Deck) || !Deck->GetProcMeshSection(0))
    {
        Site->Destroy();return;
    }
    Deck->SetVisibility(true);
    YardWorks=Site;
}
