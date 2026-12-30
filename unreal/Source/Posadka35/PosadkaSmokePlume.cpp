// Локальный эффект окна для №20. Один прозрачный меш, один точечный
// источник без динамической тени. Карта погоды и материалы мира не меняются.
#include "PosadkaMode.h"
#include "PosadkaSmokePlume.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

void APosadkaMode::SmokePlume(float Dt,bool Enabled)
{
    namespace P=PosadkaSmoke::Plume;
    const auto Clear=[this]()
    {
        AActor* Part=IsValid(SmokeMist) ? SmokeMist->GetOwner():
            IsValid(SmokeLight) ? SmokeLight->GetOwner():nullptr;
        if (IsValid(Part)) Part->Destroy();
        SmokeMist=nullptr;
        SmokeLight=nullptr;
        SmokeSeconds=0.;
    };
    if (!Enabled || !IsValid(Driver) || !GetWorld() || GetNetMode()==NM_DedicatedServer)
    {
        Clear();
        return;
    }
    // При отсутствии запечённого материала не опрашивать диск на каждом кадре.
    if (SmokeSeconds<0.) return;
    FVector Eye;
    FRotator Rotation;
    Driver->GetPlayerViewPoint(Eye,Rotation);
    const P::Point Relative=P::Relative({Eye.X,Eye.Y,Eye.Z});
    if (Relative.Squared()>=5200.*5200.)
    {
        Clear();
        return;
    }
    if (!IsValid(SmokeMist) || !IsValid(SmokeLight))
    {
        Clear();
        auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/M_Rain.M_Rain"));
        if (!Material)
        {
            SmokeSeconds=-1.;
            return;
        }
        auto* Part=GetWorld()->SpawnActor<AActor>();
        if (!IsValid(Part)) return;
        SmokeMist=NewObject<UProceduralMeshComponent>(Part);
        Part->SetRootComponent(SmokeMist);
        SmokeMist->SetMobility(EComponentMobility::Movable);
        SmokeMist->SetGenerateOverlapEvents(false);
        SmokeMist->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SmokeMist->SetCanEverAffectNavigation(false);
        SmokeMist->SetCastShadow(false);
        SmokeMist->SetTranslucentSortPriority(1);
        SmokeMist->SetMaterial(0,Material);
        SmokeMist->SetWorldLocationAndRotation(FVector(P::Origin.X,P::Origin.Y,P::Origin.Z),
            FRotator(0.,FMath::RadiansToDegrees(P::Yaw),0.));
        SmokeMist->RegisterComponent();
        SmokeLight=NewObject<UPointLightComponent>(Part);
        SmokeLight->SetupAttachment(SmokeMist);
        SmokeLight->SetMobility(EComponentMobility::Movable);
        SmokeLight->SetRelativeLocation(FVector(31.,0.,-8.));
        SmokeLight->SetSourceRadius(24.f);
        SmokeLight->SetIntensityUnits(ELightUnits::Lumens);
        SmokeLight->SetAttenuationRadius(610.f);
        SmokeLight->SetLightColor(FLinearColor(1.f,.208f,.039f));
        SmokeLight->SetCastShadows(false);
        SmokeLight->RegisterComponent();
    }

    SmokeSeconds=P::Time(SmokeSeconds,Dt);
    const auto Field=P::Sample(SmokeSeconds,Relative,Weather.Read().SunLux);
    SmokeLight->SetIntensity(float(Field.Lumens));
    constexpr int32 Size=P::Count*4;
    TArray<FVector> Positions;
    TArray<FColor> Tints;
    TArray<FVector2D> UV,Properties;
    Positions.Reserve(Size);
    Tints.Reserve(Size);
    UV.Reserve(Size);
    Properties.Reserve(Size);
    for (const auto& Q:Field.Sprites)
    {
        for (int J=0;J<4;++J)
        {
            const bool Right=J==1 || J==2,Top=J>=2;
            const auto V=Q.Corner(J);
            const auto& C=Top ? Q.High:Q.Low;
            Positions.Emplace(V.X,V.Y,V.Z);
            Tints.Add(FLinearColor(float(C.R),float(C.G),float(C.B),float(C.Opacity)).ToFColor(false));
            UV.Emplace(Right ? 1.:0.,Top ? 1.:0.);
            Properties.Emplace(double(Q.Mask),Q.Energy);
        }
    }
    if (!SmokeMist->GetNumSections())
    {
        TArray<int32> Triangles;
        Triangles.Reserve(P::Count*6);
        for (int32 J=0;J<Size;J+=4) Triangles.Append({J,J+1,J+2,J,J+2,J+3});
        SmokeMist->CreateMeshSection(0,Positions,Triangles,{},UV,Properties,{},{},Tints,{},false);
    }
    else SmokeMist->UpdateMeshSection(0,Positions,{},UV,Properties,{},{},Tints,{});
}
