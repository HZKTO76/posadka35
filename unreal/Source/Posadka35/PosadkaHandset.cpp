// Подвижный реквизит пассажира без коллизии. MI_1 читает параметры поверхности из UV.
#include "PosadkaHandset.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace PosadkaStory
{
UProceduralMeshComponent* MakeHandset(USceneComponent* Parent)
{
    if (!IsValid(Parent) || !IsValid(Parent->GetOwner())) return nullptr;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/MI_1.MI_1"));
    if (!Material) return nullptr;
    const auto Model=Handset::Build();
    TArray<FVector> Positions,Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Indices;
    TArray<FVector2D> UV;
    TArray<FColor> Colours;
    for (const auto& V:Model.Vertices)
    {
        const FVector N(V.Normal[0],V.Normal[1],V.Normal[2]);
        const FVector U=FMath::Abs(N.Z)>.95 ? FVector::ForwardVector : FVector::UpVector;
        Positions.Emplace(V.Position[0],V.Position[1],V.Position[2]);
        Normals.Add(N);
        Tangents.Emplace(FVector::CrossProduct(U,N).GetSafeNormal(),false);
        UV.Emplace(V.UV[0],V.UV[1]);
        Colours.Emplace(V.Color[0],V.Color[1],V.Color[2],V.Color[3]);
    }
    for (const auto I:Model.Indices) Indices.Add(int32(I));
    auto* Mesh=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
    Mesh->SetupAttachment(Parent);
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
