#include "PosadkaHero.h"
#include "PosadkaCar.h"
#include "PosadkaRigStreams.h"
#include "PosadkaPortrait.h"
#include "PosadkaScalp.h"
#include "PosadkaUtyug.h"
#include "PosadkaGait.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace
{
struct FHeroData
{
    PosadkaRig::Model Model;
    PosadkaGait::Library Clips;
    TSharedPtr<PosadkaRig::Model> Partner;

    const PosadkaRig::Model& Avatar(bool bPartner)
    {
        if (!bPartner) return Model;
        if (!Partner)
        {
            Partner=MakeShared<PosadkaRig::Model>(Model);
            if (!PosadkaUtyug::Fit(*Partner))
                UE_LOG(LogTemp,Warning,TEXT("Утюг: не поддерживается топология hero.rig"));
        }
        return *Partner;
    }

    static TSharedPtr<FHeroData> Load()
    {
        // Отдельные экземпляры в машине и на улице используют один набор ключей и весов.
        static TWeakPtr<FHeroData> Cache;
        if (auto Existing=Cache.Pin()) return Existing;
        auto Data=MakeShared<FHeroData>();
        const FString Base=FPaths::ProjectContentDir()/TEXT("PosadkaData/runtime");
        TArray<uint8> File;
        if (!FFileHelper::LoadFileToArray(File,*(Base/TEXT("hero.rig"))) ||
            !Data->Model.Load(File.GetData(),File.Num()) ||
            !FFileHelper::LoadFileToArray(File,*(Base/TEXT("hero.gait"))) ||
            !Data->Clips.Load(File.GetData(),File.Num())) return nullptr;
        // Apply once to the validated bind mesh. Both character instances use
        // these rest vertices and blink keys with the existing gait library.
        if (!PosadkaPortrait::Fit(Data->Model))
            UE_LOG(LogTemp,Warning,TEXT("Царёв: незнакомая топология, оставлена исходная модель"));
        else if (!PosadkaScalp::Fit(Data->Model))
            UE_LOG(LogTemp,Warning,TEXT("Царёв: незнакомые пряди, оставлена исходная причёска"));
        Cache=Data;
        return Data;
    }
};
}

struct FPosadkaHeroPose
{
    TSharedPtr<FHeroData> Data;
    PosadkaRig::Streams Dynamic[4];
    float PreviousEyes[24]{};
    float Seconds=0, Phase=0, Movement=0, Run=0, Air=0, Closed=0, LastSteer=2;
    float LastVertical=0;
    bool bSeated=false;
};

bool UPosadkaHero::Ready() const
{
    return Pose.IsValid() && IsValid(Head) && IsValid(Skin) &&
        Skin->GetNumSections()==2 && Head->GetNumSections()==(Pose->bSeated?5:4);
}

void UPosadkaHero::BeginPlay()
{
    Super::BeginPlay();
    auto Data=FHeroData::Load();
    if (!Data)
    {
        UE_LOG(LogTemp,Warning,TEXT("Царёв: ошибка чтения hero.rig / hero.gait"));
        return;
    }
    const TCHAR* Names[]={TEXT("Body"),TEXT("Face"),TEXT("Hair"),TEXT("Eye"),TEXT("Hair"),TEXT("Detail"),TEXT("Detail")};
    static_assert(UE_ARRAY_COUNT(Names)==PosadkaRig::LayerCount);
    UMaterialInterface* Materials[PosadkaRig::LayerCount]{};
    for (int32 I=0;I<PosadkaRig::LayerCount;++I)
    {
        const FString Path=FString::Printf(TEXT("/Game/Posadka/Hero/M_%s.M_%s"),Names[I],Names[I]);
        Materials[I]=LoadObject<UMaterialInterface>(nullptr,*Path);
        if (!Materials[I])
        {
            UE_LOG(LogTemp,Warning,TEXT("Царёв: отсутствует %s"),*Path);
            return;
        }
    }
    const auto* Vehicle=Cast<APosadkaCar>(GetOwner());
    Pose=MakeShared<FPosadkaHeroPose>();
    Pose->bSeated=Vehicle!=nullptr;
    Pose->Data=Data;
    auto Add=[this]()
    {
        auto* Mesh=NewObject<UProceduralMeshComponent>(GetOwner());
        Mesh->SetupAttachment(this);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCastShadow(true);
        Mesh->RegisterComponent();
        return Mesh;
    };
    Skin=Add();
    Head=Add();
    for (int32 I=0;I<PosadkaRig::LayerCount;++I)
    {
        if (I==PosadkaRig::Glasses && !Vehicle) break;
        const bool Rigid=I>=PosadkaRig::Lashes;
        (Rigid?Head:Skin)->SetMaterial(Rigid?I-PosadkaRig::Lashes:I,Materials[I]);
    }
    UpdatePose(0,Vehicle?0.f:2.f,true);
    SetVisibility(Vehicle && !Vehicle->IsParked(),true);
}

void UPosadkaHero::SetPartner(bool bEnabled)
{
    if (bPartner==bEnabled) return;
    bPartner=bEnabled;
    // Перед BeginPlay флаг учитывается при первом создании всех секций.
    if (Ready()) UpdatePose(Pose->LastVertical,Pose->LastSteer,true);
}

void UPosadkaHero::Advance(float DeltaSeconds,float SpeedCm,float VerticalCm,bool bAirborne)
{
    if (!Ready()) return;
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,.1f);
    auto& S=*Pose;
    S.Seconds=FMath::Fmod(S.Seconds+Dt,2512.f);
    S.Movement=FMath::FInterpConstantTo(S.Movement,FMath::Clamp(SpeedCm/200.f,0.f,1.f),Dt,9.f);
    S.Run=FMath::SmoothStep(220.f,400.f,SpeedCm);
    S.Air=FMath::FInterpConstantTo(S.Air,bAirborne?1.f:0.f,Dt,12.f);
    S.Phase=FMath::Fmod(S.Phase+Dt*SpeedCm/PosadkaGait::Library::StrideCm(S.Run),1.f);
    UpdatePose(VerticalCm,2.f,false);
}

void UPosadkaHero::Drive(float DeltaSeconds,float Steer)
{
    if (!Ready()) return;
    Pose->Seconds=FMath::Fmod(Pose->Seconds+DeltaSeconds,2512.f);
    UpdatePose(0,FMath::Clamp(Steer,-1.f,1.f),false);
}

void UPosadkaHero::UpdatePose(float Vertical,float Steer,bool bCreate)
{
    auto& S=*Pose;
    S.LastVertical=Vertical;
    const auto& Avatar=S.Data->Avatar(bPartner);
    const auto& Sections=Avatar.Parts;
    const float Closed=PosadkaRig::Blink(S.Seconds);
    const bool bTurn=bCreate || !S.bSeated || FMath::Abs(S.LastSteer-Steer)>.001f;
    const bool bBlink=bCreate || S.Closed!=Closed;
    float Matrices[27*12];
    Avatar.Gaze(Matrices,S.Seconds,Steer,true);
    const float* Eyes=Matrices+25*12;
    if (bCreate || FMemory::Memcmp(S.PreviousEyes,Eyes,sizeof(S.PreviousEyes))!=0)
    {
        S.Dynamic[3].Send(Head,1,Sections[PosadkaRig::Eyes],Matrices,0,bCreate);
        FMemory::Memcpy(S.PreviousEyes,Eyes,sizeof(S.PreviousEyes));
    }
    if (!bBlink && !bTurn) return;
    if (bTurn) S.LastSteer=Steer;
    S.Closed=Closed;
    S.Data->Clips.Sample(S.Seconds,S.Phase,S.Movement,S.Run,S.Air,Vertical,S.LastSteer,Matrices);
    if (bTurn)
    {
        S.Dynamic[0].Send(Skin,0,Sections[PosadkaRig::Body],Matrices,0,bCreate);
        PosadkaRig::Transform Bone;
        FMemory::Memcpy(Bone.M,Matrices+4*12,sizeof(Bone.M));
        const auto X=Bone.Rotate({0,0,1}).UE(),Z=Bone.Rotate({0,1,0}).UE(),P=Bone.Point({0,0,0}).UE(100);
        const auto Rotation=FRotationMatrix::MakeFromXZ(FVector(X.X,X.Y,X.Z),FVector(Z.X,Z.Y,Z.Z));
        Head->SetRelativeLocationAndRotation(FVector(P.X,P.Y,P.Z),Rotation.ToQuat());
    }
    S.Dynamic[1].Send(Skin,1,Sections[PosadkaRig::Face],Matrices,Closed,bCreate);
    if (bBlink) S.Dynamic[2].Send(Head,0,Sections[PosadkaRig::Lashes],nullptr,Closed,bCreate);
    if (bCreate)
    {
        for (int32 I=PosadkaRig::Hair;I<(S.bSeated?PosadkaRig::LayerCount:PosadkaRig::Glasses);++I)
        {
            PosadkaRig::Streams Static;
            Static.Send(Head,I-PosadkaRig::Lashes,Sections[I],nullptr,0,true);
        }
        if (S.bSeated) Head->SetMeshSectionVisible(PosadkaRig::Glasses-PosadkaRig::Lashes,!bPartner);
    }
}
