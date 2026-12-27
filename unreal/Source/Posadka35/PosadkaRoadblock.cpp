// Пост ДПС. Твёрдые блоки участвуют в MoveSwept, лента касается только шин.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaRoadblock.h"
#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

namespace PosadkaRoadblock
{
static FVector Cm(Vec V) { return FVector(V.X,V.Y,V.Z)*100.; }

static void Geometry(UProceduralMeshComponent* Mesh,bool Needles,double T)
{
    const bool First=Mesh->GetNumSections()==0;
    TArray<FVector> Positions,Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<int32> Indices;
    TArray<FVector2D> UV;
    TArray<FColor> Colours;
    auto Emit=[&](Vec A,Vec B,Vec C,unsigned RGB)
    {
        const FVector U=Cm(B)-Cm(A),V=Cm(C)-Cm(A);
        const FVector N=FVector::CrossProduct(U,V).GetSafeNormal();
        const FProcMeshTangent Tangent(U.GetSafeNormal(),false);
        if (First)
        {
            const int32 I=Positions.Num();
            Indices.Append({I,I+2,I+1});
        }
        for (const auto P:{A,B,C})
        {
            Positions.Add(Cm(P));
            Normals.Add(N);
            Tangents.Add(Tangent);
            if (First)
            {
                // MI_1 читает шероховатость и долю металла из отрицательных UV.
                const bool Steel=RGB==0x8a949c;
                UV.Emplace(Steel ? -12.32 : -12.56,Steel ? -12.78 : -12.04);
                Colours.Emplace(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB),255);
            }
        }
    };
    if (Needles) Strip(T,Emit);
    else Barriers(Emit);
    if (First) Mesh->CreateMeshSection(0,Positions,Indices,Normals,UV,Colours,Tangents,false);
    else Mesh->UpdateMeshSection(0,Positions,Normals,UV,Colours,Tangents);
}

static bool Terrain(UWorld* World,const Pose& At,FTransform& Result)
{
    const FVector Anchor(100.*At.X,100.*At.Y,0.);
    const FVector Forward(std::cos(At.Heading),std::sin(At.Heading),0.);
    const FVector Right(-Forward.Y,Forward.X,0.);
    const auto Ground=[&](double X,double Y,FVector& P)
    {
        const FVector Q=Anchor+(Forward*X+Right*Y)*100.;
        const FVector Ray(0,0,500.);
        FHitResult Hit;
        if (!World->LineTraceSingleByObjectType(Hit,Q+Ray,Q-Ray,FCollisionObjectQueryParams(ECC_WorldStatic),
            FCollisionQueryParams(SCENE_QUERY_STAT(PoliceStrip),true)) || Hit.ImpactNormal.Z<.86) return false;
        P=Hit.ImpactPoint;
        return true;
    };
    FVector A,L,R,Shoulder;
    if (!Ground(0.,0.,A) || !Ground(StripX,EndY,L) || !Ground(StripX,StartY,R) ||
        !Ground(0.,Centre(1).Y,Shoulder)) return false;
    // Опорная плоскость проходит через оба конца шипов. Отбрасываем тротуары,
    // канавы и места с перепадом высоты поперёк полосы.
    const FVector N=FVector::CrossProduct(A-L,R-L).GetSafeNormal();
    if (N.Z<.97 || FMath::Abs(FVector::DotProduct(Shoulder-A,N))>9.) return false;
    Result=FTransform(FRotationMatrix::MakeFromZX(N,Forward).ToQuat(),A+N*.5);
    return true;
}

static UProceduralMeshComponent* AddMesh(AActor* Owner,UMaterialInterface* Material)
{
    auto* M=NewObject<UProceduralMeshComponent>(Owner);
    M->SetupAttachment(Owner->GetRootComponent());
    M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    M->SetCanEverAffectNavigation(false);
    M->SetMaterial(0,Material);
    M->RegisterComponent();
    return M;
}

static void AddBarriers(AActor* Owner,UMaterialInterface* Material)
{
    Geometry(AddMesh(Owner,Material),false,0.);
    for (int I=0;I<Blocks;++I)
    {
        auto* B=NewObject<UBoxComponent>(Owner);
        B->SetupAttachment(Owner->GetRootComponent());
        B->SetRelativeLocation(Cm(Centre(I)));
        B->SetBoxExtent(Cm(Half),false);
        B->SetCollisionObjectType(ECC_WorldDynamic);
        B->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        B->SetCollisionResponseToAllChannels(ECR_Block);
        B->SetGenerateOverlapEvents(false);
        B->SetCanEverAffectNavigation(false);
        B->RegisterComponent();
        auto* Lamp=NewObject<UPointLightComponent>(Owner);
        Lamp->SetupAttachment(Owner->GetRootComponent());
        Lamp->SetRelativeLocation(Cm({-.08,Centre(I).Y+(I ? .465 : -.465),.945}));
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetIntensityUnits(ELightUnits::Lumens);
        Lamp->SetIntensity(330.f);
        Lamp->SetLightColor(FLinearColor(1.f,.28f,.015f));
        Lamp->SetSourceRadius(5.f);
        Lamp->SetAttenuationRadius(300.f);
        Lamp->SetCastShadows(false);
        Lamp->RegisterComponent();
    }
}
}

void APosadkaMode::UpdateRoadblock(float Dt,bool Restart)
{
    const auto Remove=[&]()
    {
        if (IsValid(Barricade)) Barricade->Destroy();
        SpikeMesh=nullptr;
        Barricade=nullptr;
        BlockDistance=-1.;
    };
    if (Restart || bGarage || !Car || Walker || Pursuit.Stars<3)
    {
        if (Roadblock.Active() || Roadblock.Wait>0. || Barricade)
        {
            Roadblock.Reset();
            Remove();
        }
        return;
    }
    if (GetWorld()->IsPaused() || Dt<=0.) return;
    const FVector P=Car->GetActorLocation()*.01;
    const PosadkaTraffic::Occupant Player{P.X,P.Y,FMath::DegreesToRadians(Car->GetActorRotation().Yaw),
                                         Car->Drive.Vx,Car->Drive.Vy};
    Roadblock.Advance(Dt,Traffic,Pursuit,Player,[&](const PosadkaTraffic::Pose& At)
    {
        FTransform Transform;
        if (!PosadkaRoadblock::Terrain(GetWorld(),At,Transform)) return false;
        auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/MI_1.MI_1"));
        if (!Material) return false;
        Barricade=GetWorld()->SpawnActor<AActor>();
        if (!Barricade) return false;
        auto* Mount=NewObject<USceneComponent>(Barricade);
        Barricade->SetRootComponent(Mount);
        Mount->SetWorldTransform(Transform);
        Mount->RegisterComponent();
        PosadkaRoadblock::AddBarriers(Barricade,Material);
        SpikeMesh=PosadkaRoadblock::AddMesh(Barricade,Material);
        return true;
    });
    if (!Roadblock.Active() || !IsValid(Barricade) || !IsValid(SpikeMesh))
    {
        if (Roadblock.Active()) Roadblock.Reset(1.);
        if (Barricade) Remove();
        return;
    }
    BlockDistance=Roadblock.Distance;
    Roadblock.SlowTraffic(Traffic);
    TInlineComponentArray<UPointLightComponent*> Warnings(Barricade);
    for (auto* Light:Warnings)
    {
        const bool Flash=FMath::Fmod(Roadblock.Age+(Light->GetRelativeLocation().Y>150. ? .45 : 0.),.9)<.24;
        if (Light->IsVisible()!=Flash) Light->SetVisibility(Flash);
    }
    if (!SpikeMesh->GetNumSections() || Roadblock.Reach!=Roadblock.PreviousReach)
        PosadkaRoadblock::Geometry(SpikeMesh,true,Roadblock.Reach);
    const auto& Local=Barricade->GetActorTransform();
    for (int32 I=0;I<4;++I)
    {
        const auto Wheel=Local.InverseTransformPosition(Car->Wheels[I]->GetComponentLocation())*.01;
        const bool Contact=Car->ContactPatch[I] && Wheel.Z>.08 && Wheel.Z<.57;
        const double Radius=Car->Drive.Spec.WheelRadius*(1.-Car->Drive.Tyres.Collapse(I));
        const double Gap=Car->Drive.Tyres.Overturned || Wheel.Z<.08 ? -1. : FMath::Max(0.,Wheel.Z-Radius);
        if (Roadblock.Crossed(I,{Wheel.X,Wheel.Y,Contact,Gap})) Car->Drive.Tyres.Pierce(I);
    }
}
