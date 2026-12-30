// Подвижный реквизит пассажира без коллизии. MI_1 читает параметры поверхности из UV.
#include "PosadkaHandset.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace PosadkaStory
{
void UploadProp(UProceduralMeshComponent* Mesh,int Section,const Handset::Mesh& Model,bool bCreate)
{
    TArray<FVector> Positions,Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Indices;
    TArray<FVector2D> UV;
    TArray<FColor> Colours;
    const int32 Count=int32(Model.Vertices.size());
    Positions.Reserve(Count);
    Normals.Reserve(Count);
    Tangents.Reserve(Count);
    UV.Reserve(Count);
    Colours.Reserve(Count);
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
    if (!bCreate)
    {
        Mesh->UpdateMeshSection(Section,Positions,Normals,UV,Colours,Tangents);
        return;
    }
    Indices.Reserve(int32(Model.Indices.size()));
    for (const auto I:Model.Indices) Indices.Add(int32(I));
    Mesh->CreateMeshSection(Section,Positions,Indices,Normals,UV,Colours,Tangents,false);
}

UProceduralMeshComponent* MakeProp(USceneComponent* Parent,const Handset::Mesh& Model,
                                    const Handset::Mesh* Moving)
{
    if (!IsValid(Parent) || !IsValid(Parent->GetOwner())) return nullptr;
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/MI_1.MI_1"));
    if (!Material) return nullptr;
    auto* Mesh=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
    Mesh->SetupAttachment(Parent);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetVisibility(false);
    UploadProp(Mesh,0,Model,true);
    Mesh->SetMaterial(0,Material);
    if (Moving)
    {
        UploadProp(Mesh,1,*Moving,true);
        Mesh->SetMaterial(1,Material);
    }
    Mesh->RegisterComponent();
    return Mesh;
}

UProceduralMeshComponent* MakeHandset(USceneComponent* Parent)
{
    return MakeProp(Parent,Handset::Build(),nullptr);
}
}
