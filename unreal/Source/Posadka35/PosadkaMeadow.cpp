// Соседние клетки собираются в участки 32×32 м и используют общий пул компонентов.
#include "PosadkaMeadow.h"
#include "PosadkaNorthGrass.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

APosadkaMeadow::APosadkaMeadow()
{
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("MeadowRoot")));
}

bool APosadkaMeadow::Load(const TSharedPtr<FJsonObject>& WorldData)
{
    TArray<uint8> Map;
    const auto Path=FPaths::ProjectContentDir()/TEXT("PosadkaData/runtime/flora.bin");
    const TArray<TSharedPtr<FJsonValue>>* Keys=nullptr;
    if (!WorldData->TryGetArrayField(TEXT("meadow"),Keys) || Keys->Num()!=6 ||
        !FFileHelper::LoadFileToArray(Map,*Path) || !Lawn.Load(Map.GetData(),Map.Num(),PosadkaFlora::NorthGrass)) return false;
    for (const auto& Item:*Keys)
    {
        const auto Id=Item->AsString();
        const auto Asset=FString::Printf(TEXT("/Game/Posadka/Meshes/SM_%s.SM_%s"),*Id,*Id);
        UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,*Asset);
        if (!Mesh) return false;
        Models.Add(Mesh);
    }
    return true;
}

void APosadkaMeadow::Install(int32 Slot,int32 Kind,const std::vector<PosadkaFlora::Plant>& Plants)
{
    if (Slot>=Batches.Num()) Batches.SetNumZeroed(Slot+1);
    auto*& Cluster=Batches[Slot];
    if (!Cluster)
    {
        Cluster=NewObject<UInstancedStaticMeshComponent>(this);
        Cluster->SetupAttachment(GetRootComponent());
        Cluster->SetMobility(EComponentMobility::Movable);
        Cluster->SetCanEverAffectNavigation(false);
        Cluster->SetGenerateOverlapEvents(false);
        Cluster->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Cluster->SetStaticMesh(Models[Kind]);
        // Пределы в сантиметрах, поле ветра смещает лишь верхушки.
        Cluster->SetBoundsScale(1.12f);
        Cluster->SetCullDistances(Kind==4 ? 7700 : Kind==5 ? 2400 : 3900,100*PosadkaFlora::CullRadius(Kind));
        Cluster->RegisterComponent();
    }
    TArray<FTransform> Transforms;
    Transforms.Reserve(int32(Plants.size()));
    for (const auto& P:Plants)
        Transforms.Emplace(FRotator(0,FMath::RadiansToDegrees(P.Yaw),0),
            FVector(P.X*100.,P.Y*100.,P.Z*100.),FVector(P.Width,P.Width,P.Height));
    Cluster->AddInstances(Transforms,false,true,false);
    Instances+=Transforms.Num();
}

void APosadkaMeadow::Follow(const FVector& Location,bool Force)
{
    if (!Force && FVector::DistSquared2D(Location,LastLocation)<600.*600.) return;
    LastLocation=Location;
    Window.Update(Lawn,Location.X*.01,Location.Y*.01,
        [this](int Slot,int){
            auto* Cluster=Batches[Slot];
            Instances-=Cluster->GetInstanceCount();
            Cluster->ClearInstances();
        },
        [this](int Slot,int Kind,const std::vector<PosadkaFlora::Plant>& Plants){
            Install(Slot,Kind,Plants);
        });
}
