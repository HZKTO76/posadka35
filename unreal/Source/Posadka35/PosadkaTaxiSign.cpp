// Съёмная шашка на штатном кузове. Одно сечение MI_1 без коллизии.
#include "PosadkaTaxiSign.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace PosadkaStory
{
UProceduralMeshComponent* MakeTaxiSign(UStaticMeshComponent* Body)
{
    if (!IsValid(Body) || !IsValid(Body->GetOwner())) return nullptr;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/MI_1.MI_1"));
    if (!Material) return nullptr;
    TArray<FVector> Positions,Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Indices;
    TArray<FVector2D> UV;
    TArray<FColor> Colours;
    using TaxiSign::Vertex;
    TaxiSign::Build([&](Vertex A,Vertex B,Vertex C,TaxiSign::Finish F)
    {
        for (const auto P:{A,B,C})
        {
            const FVector N(P.NX,P.NY,P.NZ);
            const FVector U=FMath::Abs(P.NZ)>.95 ? FVector::ForwardVector : FVector::UpVector;
            Indices.Add(Positions.Num());
            Positions.Emplace(P.X,P.Y,P.Z);
            Normals.Add(N);
            Tangents.Emplace(FVector::CrossProduct(U,N).GetSafeNormal(),false);
            UV.Emplace(-12.f-F.Rough,-12.f-F.Metal);
            Colours.Emplace(uint8(F.RGB>>16),uint8(F.RGB>>8),uint8(F.RGB),255);
        }
    });
    auto* Mesh=NewObject<UProceduralMeshComponent>(Body->GetOwner());
    Mesh->SetupAttachment(Body);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetVisibility(false);
    Mesh->CreateMeshSection(0,Positions,Indices,Normals,UV,Colours,Tangents,false);
    Mesh->SetMaterial(0,Material);
    Mesh->RegisterComponent();
    return Mesh;
}
}
