// Искры контакта металла. На весь пул один прозрачный меш, без частиц Niagara.
#include "PosadkaCar.h"
#include "PosadkaDamageGpu.h"
#include "PosadkaClipMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

void APosadkaCar::DrawSparks()
{
    PosadkaDamage::RenderClips(this,ClipMesh,ClipRevision,&Bodies.Panels());
    PosadkaDamage::RenderSparks(this,SparkMesh,&Bodies.Panels());
}

void PosadkaDamage::RenderSparks(AActor* Owner,UProceduralMeshComponent*& SparkMesh,const PosadkaPanels::Rack* Parts)
{
    if (Owner->GetNetMode()==NM_DedicatedServer) return;
    bool Any=false;
    if(Parts) for (const auto& S:Parts->Sparks) if (S.Life>0.) { Any=true; break; }
    if (!Any)
    {
        if (SparkMesh && SparkMesh->IsVisible()) SparkMesh->SetVisibility(false);
        return;
    }
    const auto& Pool=Parts->Sparks;
    auto* PC=Owner->GetWorld()->GetFirstPlayerController();
    if (!PC) return;
    FVector Eye;
    FRotator Orientation;
    PC->GetPlayerViewPoint(Eye,Orientation);
    if (!SparkMesh)
    {
        // M_Rain содержит три маски по UV1.x, UV1.y задаёт энергию в HDR.
        auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/M_Rain.M_Rain"));
        if (!Material) return;
        SparkMesh=NewObject<UProceduralMeshComponent>(Owner);
        SparkMesh->SetupAttachment(Owner->GetRootComponent());
        SparkMesh->SetMobility(EComponentMobility::Movable);
        SparkMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        SparkMesh->SetCanEverAffectNavigation(false);
        SparkMesh->SetCastShadow(false);
        SparkMesh->SetTranslucentSortPriority(5);
        SparkMesh->SetMaterial(0,Material);
        SparkMesh->RegisterComponent();
    }
    const int32 Count=12*int32(Pool.size());
    const auto& Transform=SparkMesh->GetComponentTransform();
    TArray<FVector> Positions;
    TArray<FVector2D> UV,Properties;
    TArray<FColor> Colors;
    Positions.Init(FVector::ZeroVector,Count);
    Colors.Init(FColor(0,0,0,0),Count);
    UV.Init(FVector2D::ZeroVector,Count);
    Properties.Init(FVector2D(0,1),Count);
    int32 Cursor=0;
    auto Quad=[&](FVector A,FVector B,FVector Across,FColor Start,FColor End,
                  double Shape,double Energy,double Edge=1.)
    {
        for (int32 J=0;J<4;++J)
        {
            const bool Right=J==1 || J==2;
            Positions[Cursor]=Transform.InverseTransformPosition((J<2 ? A : B)+(Right ? Across : -Across));
            UV[Cursor]=FVector2D(Right ? 1. : 0.,J<2 ? 0. : Edge);
            Properties[Cursor]=FVector2D(Shape,Energy);
            Colors[Cursor++]=J<2 ? Start : End;
        }
    };
    for (int32 I=0;I<int32(Pool.size());++I)
    {
        const auto& S=Pool[I];
        if (S.Life<=0.) continue;
        // Точка и скорость приходят в метрах. Длина шлейфа зависит только
        // от скорости, а свет затухает в физическом времени, включая slow motion.
        const FVector Head=FVector(S.X,S.Y,S.Z)*100.;
        const FVector View=Eye-Head;
        const double Depth=View.Size();
        if (Depth<1. || Depth>9000.) continue;
        FVector Along(S.Vx,S.Vy,S.Vz);
        const double Speed=Along.Size();
        FVector Side=FVector::CrossProduct(View,Along);
        if (!Side.Normalize()) Side=Orientation.Quaternion().GetRightVector();
        const FVector Up=FVector::CrossProduct(Side,View).GetSafeNormal();
        if (!Along.Normalize()) Along=Up;
        const double Radius=FMath::Max(1.1,Depth*.00265)*(.85+.32*S.Heat);
        const double Len=FMath::Max(2.*Radius,FMath::Min(61.,Speed*(2.1+1.3*S.Heat)+3.1));
        const float Alpha=float(FMath::SmoothStep(0.,.09,S.Life)*(.34+.66*S.Heat)*(.94+.06*FMath::Sin(74.*S.Life+8.*I)));
        const float Heat=float(S.Heat);
        const FColor Fringe=FLinearColor(1.f,.103f,.004f,Alpha*.25f).ToFColor(false);
        const FColor Dull=FLinearColor(1.f,.067f,.002f,Alpha*.04f).ToFColor(false);
        const FColor Bright=FLinearColor(1.f,.15f+.44f*Heat,.008f+.11f*Heat,Alpha).ToFColor(false);
        const FColor Tip=FLinearColor(1.f,.28f+.57f*Heat,.03f+.48f*Heat,Alpha).ToFColor(false);
        // Мягкое свечение, вытянутый след и горячее ядро, видимое с торца.
        Quad(Head-Along*(.8*Len),Head+Along*(Radius*1.5),Side*(Radius*1.8),Fringe,Fringe,1.,10500.);
        Quad(Head-Along*Len,Head,Side*(Radius*.52),Dull,Bright,0.,14600.,.64);
        Quad(Head-Up*(Radius*.48),Head+Up*(Radius*.48),Side*(Radius*.48),Tip,Tip,2.,16000.);
    }
    if (SparkMesh->GetNumSections()==0)
    {
        TArray<int32> Triangles;
        Triangles.Reserve(Count/4*6);
        for (int32 J=0;J<Count;J+=4) Triangles.Append({J,J+1,J+2,J,J+2,J+3});
        SparkMesh->CreateMeshSection(0,Positions,Triangles,{},UV,Properties,{},{},Colors,{},false);
    }
    else SparkMesh->UpdateMeshSection(0,Positions,{},UV,Properties,{},{},Colors,{});
    SparkMesh->SetVisibility(Cursor>0);
}

void PosadkaDamage::RenderClips(AActor* Owner,UProceduralMeshComponent*& Mesh,uint32& Uploaded,
                                const PosadkaPanels::Rack* Rack)
{
    if (Owner->GetNetMode()==NM_DedicatedServer) return;
    if (!Rack || Rack->Fragments.Parts().empty())
    {
        if (Mesh && Mesh->IsVisible()) Mesh->SetVisibility(false);
        Uploaded=0;
        return;
    }
    const auto& Flight=Rack->Fragments;
    if (Mesh && Uploaded==Flight.Revision()) return;
    if (!Mesh)
    {
        auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/M_Surface.M_Surface"));
        if (!Material) return;
        Mesh=NewObject<UProceduralMeshComponent>(Owner);
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetAbsolute(true,true,true);
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->SetMaterial(0,Material);
        Mesh->RegisterComponent();
    }
    // Неподвижная мировая основа. Отъезд машины не увозит осколки,
    // после остановки последней скобы обновления буфера прекращаются.
    if (!Uploaded) Mesh->SetWorldLocation(Owner->GetActorLocation());
    const auto Base=Mesh->GetComponentLocation();
    const int32 Count=int32(Flight.Parts().size())*92*3;
    TArray<FVector> Positions,Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<FColor> Colors;
    TArray<FVector2D> Properties;
    Positions.Reserve(Count);
    Normals.Reserve(Count);
    Tangents.Reserve(Count);
    Colors.Reserve(Count);
    Properties.Reserve(Count);
    const auto Cm=[](PosadkaSoft::Vec P){return FVector(P.Z,-P.X,P.Y)*100.;};
    for (const auto& Chip:Flight.Parts())
    {
        if (Chip.Length<=0.) continue;
        PosadkaPanels::ClipMesh(Chip,[&](auto A,auto B,auto C,int Side)
        {
            const FVector First=Cm(A),Second=Cm(B),Third=Cm(C);
            const FVector Normal=FVector::CrossProduct(Third-First,Second-First).GetSafeNormal();
            const FProcMeshTangent Tangent((Second-First).GetSafeNormal(),false);
            const bool Edge=Side!=0 && Side!=4;
            const double Rough=Chip.Steel ? (Edge ? .23 : .36) : (Edge ? .48 : .62);
            const FColor Tint=Chip.Steel ? FColor(132,136,141) :
                (Edge ? FColor(18,17,16) : FColor(5,5,6));
            for (const FVector& V:{First,Second,Third})
            {
                Positions.Add(V-Base);
                Normals.Add(Normal);
                Tangents.Add(Tangent);
                Colors.Add(Tint);
                Properties.Emplace(-12.-Rough,Chip.Steel ? -12.89 : -12.02);
            }
        });
    }
    auto* Previous=Mesh->GetProcMeshSection(0);
    if (Positions.Num() && (!Previous || Previous->ProcVertexBuffer.Num()!=Positions.Num()))
    {
        TArray<int32> Indices;
        Indices.Reserve(Positions.Num());
        for (int32 I=0;I<Positions.Num();++I) Indices.Add(I);
        Mesh->CreateMeshSection(0,Positions,Indices,Normals,Properties,Colors,Tangents,false);
    }
    else if (Positions.Num())
        Mesh->UpdateMeshSection(0,Positions,Normals,Properties,Colors,Tangents);
    Mesh->SetVisibility(Positions.Num()>0);
    Uploaded=Flight.Revision();
}
