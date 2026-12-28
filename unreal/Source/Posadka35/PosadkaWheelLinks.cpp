// Передний привод и переход от кузовной магистрали к поворотному тормозу.
// Только у машин игрока с известными заводскими штуцерами. Геометрия видимая,
// коллизии и нагрузка на колесо по-прежнему принадлежат модели подвески.
#include "PosadkaCar.h"
#include "PosadkaLinkSet.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

struct FPosadkaLinkCache
{
    PosadkaHalfshaft::LinkSet Geometry;
    TArray<FVector> Positions,Normals;
    TArray<FVector2D> Properties;
    TArray<FProcMeshTangent> Tangents;
    TArray<FColor> Colors;
    TArray<int32> Indices;
    unsigned Uploaded=0;

    void Upload(UProceduralMeshComponent& Component)
    {
        const bool Rebuild=Uploaded!=Geometry.Mask || !Component.GetProcMeshSection(0);
        Positions.Reset(); Normals.Reset(); Properties.Reset(); Tangents.Reset(); Colors.Reset();
        if (Rebuild) Indices.Reset();
        for (const auto& Part:Geometry.Parts)
        {
            const int32 Offset=Positions.Num();
            for (const auto& V:Part.Vertices)
            {
                const FVector N(V.Normal.X,V.Normal.Y,V.Normal.Z);
                const FVector Axis=FMath::Abs(N.Z)<.9 ? FVector::UpVector : FVector::ForwardVector;
                Positions.Emplace(V.Position.X,V.Position.Y,V.Position.Z);
                Normals.Add(N);
                Tangents.Emplace(FVector::CrossProduct(Axis,N).GetSafeNormal(),false);
                Properties.Emplace(V.U,V.V);
                Colors.Emplace(uint8(V.RGB>>16),uint8(V.RGB>>8),uint8(V.RGB),uint8(255));
            }
            if (Rebuild) for (int J:Part.Indices) Indices.Add(Offset+J);
        }
        if (Rebuild) Component.CreateMeshSection(0,Positions,Indices,Normals,Properties,Colors,Tangents,false);
        else Component.UpdateMeshSection(0,Positions,Normals,Properties,Colors,Tangents);
        Uploaded=Geometry.Mask;
        Component.SetVisibility(true);
    }
};

void APosadkaCar::ClearWheelLinks()
{
    if (WheelLinks) WheelLinks->DestroyComponent();
    WheelLinks=nullptr;
    LinkCache.Reset();
}

void APosadkaCar::SyncWheelLinks()
{
    using namespace PosadkaHalfshaft;
    if (!Enabled(Variant,0) || !EngineFrame || GetNetMode()==NM_DedicatedServer)
    {
        if (LinkCache) ClearWheelLinks();
        return;
    }

    // Проверяем фактический компонент. При примерке сменного суппорта
    // сохраняем только те оси, на которых остаётся заводской тормоз.
    static const FName Names[]={TEXT("SM_klin_brake_0"),TEXT("SM_klin_brake_1"),
        TEXT("SM_klin_brake_2"),TEXT("SM_klin_brake_3")};
    std::array<Pose,4> Input{};
    UMaterialInterface* BrakeMaterial=nullptr;
    const FTransform& RelativeBody=Body->GetRelativeTransform();
    const auto ToVec=[](const FVector& V){ return Vec{V.X,V.Y,V.Z}; };
    const auto Move=[this](Vec RestPoint)
    {
        if (!IsDamaged()) return Vec{};
        const auto D=Bodies.Grid.At({RestPoint.X,RestPoint.Y,RestPoint.Z});
        return Vec{D.X,D.Y,D.Z};
    };
    for (int32 I=0;I<4;++I)
    {
        if (!Enabled(Variant,I)) continue;
        for (USceneComponent* Child:Hubs[I]->GetAttachChildren())
        {
            auto* Brake=Cast<UStaticMeshComponent>(Child);
            if (!IsValid(Brake) || !Brake->IsVisible() || !Brake->GetStaticMesh() ||
                Brake->GetStaticMesh()->GetFName()!=Names[I]) continue;
            if (!BrakeMaterial) BrakeMaterial=Brake->GetMaterial(0);
            const FTransform Local=Hubs[I]->GetRelativeTransform().GetRelativeTransform(RelativeBody);
            const FTransform& Carrier=Brake->GetRelativeTransform();
            const auto Basis=[&](const FVector& V){return ToVec(Local.TransformVector(Carrier.TransformVector(V)));};
            Input[I]={true,{ToVec(Local.TransformPosition(Carrier.GetLocation())),Basis(FVector::ForwardVector),
                Basis(FVector::RightVector),Basis(FVector::UpVector)},
                I<2 ? Move(ShaftBase(Variant,I)) : Vec{},Move(HoseBase(Variant,I))};
            break;
        }
    }
    if (!LinkCache) LinkCache=MakeShared<FPosadkaLinkCache>();
    auto& Set=LinkCache->Geometry;
    if (!Set.Update(Variant,Input)) return;
    if (Set.Mask==0)
    {
        if (WheelLinks) WheelLinks->SetVisibility(false);
        return;
    }
    if (!WheelLinks)
    {
        if (!BrakeMaterial) { ClearWheelLinks(); return; }
        WheelLinks=NewObject<UProceduralMeshComponent>(this);
        WheelLinks->SetupAttachment(Body);
        WheelLinks->SetMobility(EComponentMobility::Movable);
        WheelLinks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        WheelLinks->SetCanEverAffectNavigation(false);
        WheelLinks->SetMaterial(0,BrakeMaterial);
        WheelLinks->RegisterComponent();
    }
    LinkCache->Upload(*WheelLinks);
}

// Проверка в реальной примерочной. Параметр содержит биты изменённых осей.
// При раздельной примерке задний контур Matiz продолжает следовать ступице.
bool APosadkaCar::CheckWheelLinks(int32 ChangedAxles)
{
    if (Variant!=PosadkaLineup::Matiz && Variant!=PosadkaLineup::Tico) return !WheelLinks;
    const unsigned Expected=(ChangedAxles&1 ? 0u : 3u) |
        ((ChangedAxles&2) || Variant==PosadkaLineup::Tico ? 0u : 12u);
    if (!LinkCache || LinkCache->Geometry.Mask!=Expected) return false;
    if (!Expected) return !WheelLinks || !WheelLinks->IsVisible();
    if (!WheelLinks || !WheelLinks->IsRegistered() || !WheelLinks->IsVisible() ||
        WheelLinks->GetAttachParent()!=Body || !WheelLinks->GetMaterial(0) ||
        WheelLinks->GetCollisionEnabled()!=ECollisionEnabled::NoCollision) return false;
    const auto* Section=WheelLinks->GetProcMeshSection(0);
    if (!Section || Section->ProcVertexBuffer.IsEmpty() || Section->ProcIndexBuffer.IsEmpty()) return false;
    return Section->ProcVertexBuffer.Num()==LinkCache->Positions.Num() &&
        Section->ProcIndexBuffer.Num()==LinkCache->Indices.Num() && LinkCache->Uploaded==Expected;
}
