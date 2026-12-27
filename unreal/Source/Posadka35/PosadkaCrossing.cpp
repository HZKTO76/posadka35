// Четыре стойки у перекрёстка Энергетиков. Сигналы меняются по часам трафика.
#include "PosadkaCrossing.h"

#include "PosadkaSignal.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

APosadkaCrossing::APosadkaCrossing()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Crossing")));
    GetRootComponent()->SetMobility(EComponentMobility::Static);
}

void APosadkaCrossing::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    UStaticMesh* Head = LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/Posadka/Meshes/SM_signal_head.SM_signal_head"));
    UStaticMesh* Glass[] = {
        LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Posadka/Meshes/SM_signal_red.SM_signal_red")),
        LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Posadka/Meshes/SM_signal_yellow.SM_signal_yellow")),
        LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Posadka/Meshes/SM_signal_green.SM_signal_green"))
    };
    if (!Head) return;
    // По экземпляру на пару встречных направлений. Не меняем общие MI города.
    for (int32 Axis = 1; Axis <= 2; ++Axis)
    {
        for (UStaticMesh* Mesh : Glass)
        {
            if (!Mesh || Mesh->GetStaticMaterials().Num() != 1 || !Mesh->GetMaterial(0)) return;
            auto* Material = UMaterialInstanceDynamic::Create(Mesh->GetMaterial(0), this);
            if (!Material) return;
            Lenses.Add(Material);
        }
    }
    Update(0.);

    auto Place = [this](USceneComponent* Parent, UStaticMesh* Model, FVector Point, double Yaw,
                        UMaterialInstanceDynamic* Material)
    {
        auto* Part = NewObject<UStaticMeshComponent>(this);
        Part->SetMobility(EComponentMobility::Static);
        Part->SetupAttachment(Parent);
        Part->SetRelativeLocationAndRotation(Point, FRotator(0., Yaw, 0.));
        Part->SetStaticMesh(Model);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCastShadow(!Material);
        if (Material) Part->SetMaterial(0, Material);
        Part->RegisterComponent();
        return Part;
    };
    for (const auto& P : PosadkaSignal::Posts)
    {
        auto* Pole = Place(GetRootComponent(), Head, FVector(P.X,P.Y,P.Z), P.Yaw, nullptr);
        for (int32 I = 0; I < 3; ++I)
        {
            const FVector Offset(PosadkaSignal::LensX, 0., PosadkaSignal::LensZ[I]);
            Place(Pole, Glass[I], Offset, 0., Lenses[3*(P.Axis-1)+I].Get());
        }
        // Та же опора, что в Light.addBox. Мелкие детали и козырьки не блокируют путь.
        auto* Obstacle = NewObject<UBoxComponent>(this);
        Obstacle->SetMobility(EComponentMobility::Static);
        Obstacle->SetupAttachment(Pole);
        Obstacle->SetRelativeLocation(FVector(0.,0.,155.));
        Obstacle->InitBoxExtent(FVector(7.,7.,155.));
        Obstacle->SetGenerateOverlapEvents(false);
        Obstacle->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Obstacle->SetCollisionObjectType(ECC_WorldStatic);
        Obstacle->SetCollisionResponseToAllChannels(ECR_Block);
        Obstacle->RegisterComponent();
    }
}

void APosadkaCrossing::Update(double Seconds)
{
    if (!Ready()) return;
    using namespace PosadkaSignal;
    const int32 Active = Lamps(At(Seconds,1)) | (Lamps(At(Seconds,2)) << 3);
    if (Active == Previous) return;
    // M_Surface умножает Emission на цвет вершин. В экспорте цвет линзы
    // приглушён в 12 раз, чтобы выключенные секции не светились на солнце.
    static const FName Emission(TEXT("Emission"));
    static constexpr float Strength[] = {1620.f,1450.f,1550.f};
    for (int32 I = 0; I < Lenses.Num(); ++I)
    {
        const int32 Bit = 1 << I;
        if (Previous < 0 || ((Active ^ Previous) & Bit))
            Lenses[I]->SetScalarParameterValue(Emission, (Active & Bit) ? Strength[I%3] : 0.f);
    }
    Previous = Active;
}
