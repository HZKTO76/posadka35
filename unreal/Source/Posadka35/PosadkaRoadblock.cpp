// Пост ДПС. Твёрдые блоки участвуют в MoveSwept, лента касается только шин.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaLineup.h"
#include "PosadkaRoadblock.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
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

static bool Terrain(UWorld* World,const Pose& At,const FVector& Eye,double HalfWidth,FTransform& Result)
{
    const FVector Anchor(100.*At.X,100.*At.Y,0.);
    const FVector Forward(std::cos(At.Heading),std::sin(At.Heading),0.);
    const FVector Right(-Forward.Y,Forward.X,0.);
    const FCollisionObjectQueryParams Static(ECC_WorldStatic);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(PoliceStrip),true);
    const auto Ground=[&](double X,double Y,FVector& P)
    {
        const FVector Q=Anchor+(Forward*X+Right*Y)*100.;
        const FVector Ray(0,0,500.);
        FHitResult Hit;
        if (!World->LineTraceSingleByObjectType(Hit,Q+Ray,Q-Ray,Static,Query) || Hit.ImpactNormal.Z<.86) return false;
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
    // Даже на прямой линия зрения может идти сквозь насыпь или здание.
    if (World->LineTraceTestByObjectType(Eye,Shoulder+N*90.,Static,Query) ||
        World->LineTraceTestByObjectType(Eye,L+N*14.,Static,Query)) return false;

    // Переход из своей полосы в свободный створ и выезд за пост. Проверяем
    // оба следа колёс и весь габарит с запасом, включая столбы между пробами.
    const double ClearWidth=FMath::Max(1.,HalfWidth)+.18;
    if (Bypass+ClearWidth>EndY-.12) return false;
    const FQuat Rotation=FRotationMatrix::MakeFromZX(N,Forward).ToQuat();
    const auto Box=FCollisionShape::MakeBox(FVector(180.,100.*ClearWidth,71.));
    FVector Previous=FVector::ZeroVector;
    for (int X=-56;X<=16;X+=4)
    {
        const double Y=Detour(-X);
        FVector Left,RightEdge;
        if (!Ground(X,Y-ClearWidth,Left) || !Ground(X,Y+ClearWidth,RightEdge) ||
            FMath::Abs(Left.Z-RightEdge.Z)>16.) return false;
        const FVector CentrePoint=(Left+RightEdge)*.5+N*98.;
        if (X> -56)
        {
            FHitResult Hit;
            if (FMath::Abs(CentrePoint.Z-Previous.Z)>55. ||
                World->SweepSingleByObjectType(Hit,Previous,CentrePoint,Rotation,Static,Box,Query)) return false;
        }
        Previous=CentrePoint;
    }
    Result=FTransform(Rotation,A+N*.5);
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
    const auto WarningLight=[&](Vec P,float Radius)
    {
        auto* Lamp=NewObject<UPointLightComponent>(Owner);
        Lamp->SetupAttachment(Owner->GetRootComponent());
        Lamp->SetRelativeLocation(Cm(P));
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetIntensityUnits(ELightUnits::Lumens);
        Lamp->SetIntensity(330.f);
        Lamp->SetLightColor(FLinearColor(1.f,.28f,.015f));
        Lamp->SetSourceRadius(5.f);
        Lamp->SetAttenuationRadius(Radius);
        Lamp->SetCastShadows(false);
        Lamp->RegisterComponent();
    };
    WarningLight({StripX,Tip(Pins-1,0.).Y,.18},165.f);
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
        WarningLight({-.08,Centre(I).Y+(I ? .465 : -.465),.945},300.f);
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
        if (!Pursuit.InSight || !PosadkaRoadblock::Terrain(GetWorld(),At,Car->GetActorLocation()+FVector(0,0,115),
                                                          PosadkaLineup::Layout(Variant).TrafficWidth,Transform)) return false;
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
    },Weather.Read().Wet);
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
        const bool StripEnd=Light->GetRelativeLocation().X< -100.;
        if (StripEnd && Roadblock.Reach!=Roadblock.PreviousReach)
        {
            const auto Point=PosadkaRoadblock::Tip(PosadkaRoadblock::Pins-1,Roadblock.Reach);
            Light->SetRelativeLocation(PosadkaRoadblock::Cm({Point.X,Point.Y,Point.Z+.14}));
        }
        const double Period=Roadblock.Throw>0. ? .46 : .9;
        const bool Flash=StripEnd ? Roadblock.Throw>0. :
            FMath::Fmod(Roadblock.Age+(Light->GetRelativeLocation().Y>150. ? Period*.5 : 0.),Period)<Period*.34;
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
