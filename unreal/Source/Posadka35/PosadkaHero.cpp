#include "PosadkaHero.h"
#include "PosadkaPhoneClose.h"
#include "PosadkaDelivery.h"
#include "PosadkaCar.h"
#include "PosadkaRigStreams.h"
#include "PosadkaFirstPose.h"
#include "PosadkaCafePose.h"
#include "PosadkaGatePose.h"
#include "PosadkaRowPose.h"
#include "PosadkaTwoYearsPose.h"
#include "PosadkaSpotterPose.h"
#include "PosadkaEncorePose.h"
#include "PosadkaFingers.h"
#include "PosadkaEncoreHead.h"
#include "PosadkaEncoreTrim.h"
#include "PosadkaPortrait.h"
#include "PosadkaScalp.h"
#include "PosadkaUtug.h"
#include "PosadkaGait.h"
#include "PosadkaDuoPose.h"
#include "PosadkaPlant.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "Engine/HitResult.h"
#include "PosadkaWardrobe.h"
#include "PosadkaWaitingPose.h"
#include "PosadkaDitchPose.h"
#include "PosadkaDoorwayPose.h"
#include "PosadkaSillSeat.h"
#include "PosadkaShotRelease.h"
#include "PosadkaWardPose.h"
#include "PosadkaWestStage.h"
#include "PosadkaBulletinStage.h"
#include "PosadkaShiftStage.h"
#include "PosadkaBillStage.h"
#include "PosadkaStarletStage.h"
#include "PosadkaApronProps.h"
#include "PosadkaBridgeSoles.h"
#include "PosadkaRailGrip.h"
#include "PosadkaTransfer.h"
#include "PosadkaSteeringGrip.h"
#include "PosadkaCaptain.h"
#include "PosadkaTermsPose.h"
#include "PosadkaWardPush.h"
#include "PosadkaReunionLook.h"
#include "Misc/ConfigCacheIni.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

namespace
{
struct FHeroData
{
    PosadkaGait::Library Clips;
    TSharedPtr<const PosadkaRig::Model> Avatars[2];

    int32 Chosen[2]{};
    static const TCHAR* Preference(bool Utug) {return Utug ? TEXT("Utug"):TEXT("Tsarev");}

    FHeroData()
    {
        if (GConfig)
            for (int32 I=0;I<2;++I)
            {
                int32 Index=0;
                if (GConfig->GetInt(TEXT("Posadka.Wardrobe"),Preference(I!=0),Index,GGameUserSettingsIni)
                    && Index>0 && Index<PosadkaWardrobe::Count) Chosen[I]=Index;
            }
    }

    static bool Read(const TCHAR* Name,TArray<uint8>& Bytes)
    {
        const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaData/runtime")/Name;
        return FFileHelper::LoadFileToArray(Bytes,*Path);
    }

    // Один экземпляр на сцену, без доступа к кэшам и гардеробам друзей.
    static TSharedPtr<const PosadkaRig::Model> Captain()
    {
        TArray<uint8> File;
        auto Officer=MakeShared<PosadkaRig::Model>();
        if (!Read(TEXT("hero.rig"),File) || !Officer->Load(File.GetData(),File.Num()) ||
            !PosadkaCaptain::Fit(*Officer)) return nullptr;
        return Officer;
    }

    TSharedPtr<const PosadkaRig::Model> Avatar(bool bPartner)
    {
        auto& Cached=Avatars[bPartner ? 1 : 0];
        if (Cached) return Cached;
        const TCHAR* Name=bPartner ? TEXT("utug.rig") : TEXT("hero.rig");
        TArray<uint8> File;
        auto Model=MakeShared<PosadkaRig::Model>();
        if (!Read(Name,File) || !Model->Load(File.GetData(),File.Num()))
        {
            UE_LOG(LogTemp,Warning,TEXT("Не удалось прочитать модель персонажа %s"),Name);
            return nullptr;
        }
        if (bPartner!=PosadkaUtug::IsWitness(*Model))
        {
            UE_LOG(LogTemp,Error,TEXT("Модель не соответствует роли в %s. Проверьте данные персонажей и запустите Prepare.ps1."),Name);
            return nullptr;
        }
        // Поправки формы привязаны к исходным вершинам Царёва.
        if (!bPartner)
        {
            if (!PosadkaPortrait::Fit(*Model))
                UE_LOG(LogTemp,Warning,TEXT("Царёв: незнакомая топология, оставлена исходная модель"));
            else if (!PosadkaScalp::Fit(*Model))
                UE_LOG(LogTemp,Warning,TEXT("Царёв: незнакомые пряди, оставлена исходная причёска"));
        }
        if (!PosadkaOral::Fit(*Model,bPartner))
            UE_LOG(LogTemp,Warning,TEXT("Незнакомая сетка рта в %s"),Name);
        Cached=Model;
        return Cached;
    }

    static UMaterialInterface* Outfit(bool Utug,int32 Slot,TSharedPtr<const PosadkaRig::Section>& Piece)
    {
        if (!Slot)
        {
            Piece.Reset();
            return LoadObject<UMaterialInterface>(nullptr,Utug ?
                TEXT("/Game/Posadka/Utug/M_Body.M_Body"):TEXT("/Game/Posadka/Hero/M_Body.M_Body"));
        }
        const auto Id=FString::Printf(TEXT("%s_%d"),Utug ? TEXT("utug"):TEXT("hero"),Slot);
        TArray<uint8> File;
        auto Body=MakeShared<PosadkaRig::Section>();
        if (!Read(*FString::Printf(TEXT("wardrobe/%s.wear"),*Id),File) ||
            !PosadkaWardrobe::Read(*Body,Utug,Slot,File.GetData(),File.Num())) return nullptr;
        const auto Path=FString::Printf(TEXT("/Game/Posadka/Wardrobe/%s/M_Body.M_Body"),*Id);
        auto* Material=LoadObject<UMaterialInterface>(nullptr,*Path);
        if (Material) Piece=Body;
        return Material;
    }

    static TSharedPtr<FHeroData> Load()
    {
        // Ключи движения общие, у каждого персонажа своя сетка и веса.
        static TWeakPtr<FHeroData> Cache;
        if (auto Existing=Cache.Pin()) return Existing;
        auto Data=MakeShared<FHeroData>();
        TArray<uint8> File;
        if (!Read(TEXT("hero.gait"),File) ||
            !Data->Clips.Load(File.GetData(),File.Num())) return nullptr;
        if (!Data->Clips.SupportsFootIK())
            UE_LOG(LogTemp,Warning,TEXT("hero.gait — несовместимая цепь ног P35G. На улице останется базовая походка без Foot IK."));
        Cache=Data;
        return Data;
    }
};
}

struct FPosadkaHeroPose
{
    TSharedPtr<FHeroData> Data;
    TSharedPtr<const PosadkaRig::Model> Avatar;
    TSharedPtr<const PosadkaRig::Section> Garment;
    int32 Outfit=0,Moment=-1;
    PosadkaGate::Take Meeting;
    PosadkaCafe::Take Cafe;
    bool bFirst=false;
    float MomentTime=0.f,Weight=0.f;
    float TalkTime=-1.f,TalkYaw=0.f,TalkPitch=0.f;
    bool bActing=false,bRecording=false,bEncore=false,bSolo=false;
    bool bApronMonitorTried=false;
    float KeyHold=0.f,Latch=-1.f;
    bool bFreed=false;
    PosadkaRig::Streams Dynamic[4],Brows,Teeth;
    PosadkaRig::Section Expression,BrowHair;
    PosadkaFace::Patch Cheeks;
    PosadkaFace::Cue Line,Previous;
    PosadkaActing::Release Exit;
    PosadkaDuoPose::State Duo;
    PosadkaDoorway::Pose AtDoor;
    PosadkaSill::Frame Crossing;
    float PreviousEyes[24]{};
    PosadkaLocomotion::State Walk;
    PosadkaLocomotion::Feet Soles;
    PosadkaBridgeSoles::Stage Shoes;
    float Seconds=0, Closed=0, LastSteer=2;
    float LastVertical=0,FloorGapCm=0;
    bool bSeated=false,bWasClose=false,bRim=false;
    PosadkaTransfer::Frame Hands,LastHands;
    float Column=0.f,LastColumn=0.f,LastBrake=0.f,LastLift=0.f;
    PosadkaPassenger::Frame Grip{},PreviousGrip{};
    int32 RequestedOutfit=-1;
    int32 Layers=PosadkaRig::Glasses;
    int32 BoardingGlasses=INDEX_NONE;
};

bool UPosadkaHero::Ready() const
{
    return Pose.IsValid() && Pose->Avatar.IsValid() && IsValid(Head) && IsValid(Skin) &&
        Skin->GetNumSections()==PosadkaRig::Lashes &&
        Head->GetNumSections()==Pose->Layers-PosadkaRig::Lashes+int32(!Pose->BrowHair.Rest.empty())+
            int32(Pose->BoardingGlasses!=INDEX_NONE);
}

bool UPosadkaHero::HasTakeOutfit(int32 Slot) const
{
    // Проверяем загруженный комплект. При откате к базовой одежде
    // TakeOutfit хранит запрос, а Pose->Outfit уже равен нулю.
    return Slot>0 && TakeOutfit==Slot && Ready() && Pose->Outfit==Slot && Pose->Garment.IsValid();
}

bool UPosadkaHero::HasRole(bool bUtug) const
{
    return !bCaptain && Ready() && bUtug==bPartner && PosadkaUtug::IsWitness(*Pose->Avatar)==bUtug;
}

void UPosadkaHero::BeginPlay()
{
    Super::BeginPlay();
    auto Data=FHeroData::Load();
    if (!Data)
    {
        UE_LOG(LogTemp,Warning,TEXT("Ошибка чтения библиотеки движений hero.gait"));
        return;
    }
    const auto* Vehicle=Cast<APosadkaCar>(GetOwner());
    Pose=MakeShared<FPosadkaHeroPose>();
    Pose->bSeated=Vehicle!=nullptr || bMedic;
    if (bPassenger) Pose->Grip=PosadkaPassenger::At(bPartner,0,0,0,0);
    Pose->LastSteer=Pose->bSeated ? 0.f : 2.f;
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
    if (bCaptain)
    {
        CaptainHat=PosadkaStory::MakeProp(Head,PosadkaCaptain::Hat(),nullptr);
        CaptainJacket=PosadkaStory::MakeProp(this,PosadkaCaptain::Jacket(),nullptr);
    }
    RebuildAvatar(bPartner);
    SetVisibility(Vehicle && !Vehicle->IsParked(),true);
}

bool UPosadkaHero::RebuildAvatar(bool bRequested)
{
    auto& S=*Pose;
    // Сначала проверяем все зависимости. При отказе оставляем прежнего
    // водителя, его очки, позу, фазу шага и материалы без изменений.
    const auto Avatar=bCaptain ? FHeroData::Captain():S.Data->Avatar(bRequested);
    if (!Avatar) return false;
    // Очки нужны только Царёву за рулём.
    const int32 Layers=S.bSeated && !bPassenger && !bRequested ? PosadkaRig::LayerCount : PosadkaRig::Glasses;
    const TCHAR* Folder=bRequested ? TEXT("Utug") : TEXT("Hero");
    const TCHAR* Names[]={TEXT("Body"),TEXT("Face"),TEXT("Hair"),TEXT("Eye"),TEXT("Hair"),TEXT("Detail"),TEXT("Detail")};
    static_assert(UE_ARRAY_COUNT(Names)==PosadkaRig::LayerCount);
    UMaterialInterface* Materials[PosadkaRig::LayerCount]{};
    for (int32 I=0;I<Layers;++I)
    {
        const FString Path=FString::Printf(TEXT("/Game/Posadka/%s/M_%s.M_%s"),Folder,Names[I],Names[I]);
        Materials[I]=LoadObject<UMaterialInterface>(nullptr,*Path);
        if (!Materials[I])
        {
            UE_LOG(LogTemp,Warning,TEXT("Отсутствует материал персонажа %s"),*Path);
            return false;
        }
    }
    if (bCaptain)
    {
        auto* Cloth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/MI_1.MI_1"));
        if (!Cloth) return false;
        Materials[PosadkaRig::Body]=Cloth;
    }
    int32 Slot=TakeOutfit==INDEX_NONE ? S.Data->Chosen[bRequested]:TakeOutfit;
    TSharedPtr<const PosadkaRig::Section> Garment;
    if (Slot)
    {
        if (auto* Material=FHeroData::Outfit(bRequested,Slot,Garment)) Materials[PosadkaRig::Body]=Material;
        else
        {
            UE_LOG(LogTemp,Warning,TEXT("Нет комплекта %d. Используется исходная одежда."),Slot);
            Slot=0;
        }
    }
    S.Garment=Garment;
    S.Outfit=Slot;
    S.RequestedOutfit=S.Data->Chosen[bRequested];
    if (S.Avatar)
    {
        S.Avatar.Reset();
        for (auto* Mesh:{Skin,Head})
        {
            for (int32 I=0;I<Mesh->GetNumSections();++I) Mesh->SetMaterial(I,nullptr);
            Mesh->ClearAllMeshSections();
        }
    }
    if (!bPassenger && bPartner!=bRequested)
    {
        S.Line={};
        // Первый кадр новой сетки строится до следующего Drive.
        if (S.bSeated && !bMedic) S.Hands=PosadkaTransfer::Frame::AtRest(S.Column,bRequested);
    }
    S.Soles.Reset();
    S.Exit={};
    S.Shoes={};
    bPartner=bRequested;
    S.Layers=Layers;
    S.BoardingGlasses=INDEX_NONE;
    S.Avatar=Avatar;
    S.Expression=Avatar->Parts[PosadkaRig::Face];
    S.Cheeks.Prepare(S.Expression,bPartner);
    S.Previous={};
    for (int32 I=0;I<S.Layers;++I)
    {
        const bool Rigid=I>=PosadkaRig::Lashes;
        (Rigid?Head:Skin)->SetMaterial(Rigid?I-PosadkaRig::Lashes:I,Materials[I]);
    }
    UpdatePose(S.LastVertical,S.LastSteer,true);
    return bCaptain ? HasCaptain():HasRole(bRequested);
}

FString UPosadkaHero::OutfitName() const
{
    return UTF8_TO_TCHAR(PosadkaWardrobe::Label(bPartner,Pose ? Pose->Outfit:0));
}

bool UPosadkaHero::ChangeClothes(UPosadkaHero* Pilot,bool bSave)
{
    if (!Ready() || Pose->bSeated || !IsValid(Pilot) || !Pilot->HasRole(bPartner) ||
        !Pilot->Pose->bSeated || Pose->Data!=Pilot->Pose->Data) return false;
    // Не меняем секции до полной проверки. Повреждённый комплект пропускается.
    int32 Slot=Pose->Outfit;
    for (int I=1;I<PosadkaWardrobe::Count;++I)
    {
        Slot=PosadkaWardrobe::Next(Slot);
        TSharedPtr<const PosadkaRig::Section> Garment;
        auto* Material=FHeroData::Outfit(bPartner,Slot,Garment);
        if (!Material) continue;
        for (auto* Actor:{this,Pilot})
        {
            auto& S=*Actor->Pose;
            S.Shoes={};
            S.Garment=Garment;
            S.Outfit=Slot;
            Actor->Skin->SetMaterial(PosadkaRig::Body,Material);
            Actor->UpdatePose(S.LastVertical,S.LastSteer,true);
        }
        Pose->Data->Chosen[bPartner]=Slot;
        if (bSave && GConfig)
        {
            GConfig->SetInt(TEXT("Posadka.Wardrobe"),FHeroData::Preference(bPartner),Slot,GGameUserSettingsIni);
            GConfig->Flush(false,GGameUserSettingsIni);
        }
        return true;
    }
    return false;
}

bool UPosadkaHero::SetPartner(bool bEnabled)
{
    if (bCaptain) return false;
    if (HasRole(bEnabled)) return true;
    if (!Pose.IsValid())
    {
        bPartner=bEnabled;
        return false;
    }
    return IsValid(Skin) && IsValid(Head) && RebuildAvatar(bEnabled);
}

void UPosadkaHero::Converse(const PosadkaFace::Cue& Line)
{
    if (Ready() && !Pose->bActing && !Pose->bSeated) Pose->Line=Line;
}

void UPosadkaHero::PerformMoment(int Beat,bool First,float Seconds,const PosadkaReunion::Moment* Shot)
{
    if (!Ready() || Pose->bSeated) return;
    Pose->bActing=Beat>=0;
    Pose->Line=Pose->bActing && Shot ? PosadkaFace::Exchange(*Shot,First,bPartner):PosadkaFace::Cue{};
    if (!Pose->bActing) return;
    Pose->TalkTime=-1.f;
    Pose->Moment=Beat;
    Pose->bFirst=First;
    Pose->MomentTime=Seconds;
    Pose->Weight=1.f;
}

void UPosadkaHero::LookAtPartner(float Seconds,float Yaw,float Pitch)
{
    if (!Ready() || !Pose->bActing || Pose->bSeated) return;
    Pose->TalkTime=Seconds;
    Pose->TalkYaw=Yaw;
    Pose->TalkPitch=Pitch;
}

PosadkaLocomotion::Root UPosadkaHero::FootOrigin() const
{
    const FVector P=GetComponentLocation();
    return {P.X,P.Y,P.Z,GetComponentTransform().Rotator().Yaw};
}

PosadkaLocomotion::Floor UPosadkaHero::GroundAt(float ForwardCm,float RightCm) const
{
    const auto* World=GetWorld();
    if (!World) return {0.f,{0,1,0},false};
    const auto& Frame=GetComponentTransform();
    const FVector P=Frame.TransformPosition(FVector(ForwardCm,RightCm,0));
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaFoot),false,GetOwner());
    FHitResult Hit;
    if (!World->LineTraceSingleByChannel(Hit,P+FVector(0,0,22),P-FVector(0,0,24),ECC_Pawn,Query) ||
        Hit.bStartPenetrating || Hit.ImpactNormal.Z<.75) return {0.f,{0,1,0},false};
    const FVector N=Frame.InverseTransformVectorNoScale(Hit.ImpactNormal);
    return {float(Hit.ImpactPoint.Z-P.Z+Pose->FloorGapCm)*.01f,{-float(N.Y),float(N.Z),float(N.X)}};
}

float UPosadkaHero::DoorMotion(float Progress,const FVector& WorldMark,bool bAtPanel,float DeltaSeconds,const FVector& Inward,
                                const PosadkaSill::Frame& Crossing)
{
    if (!Ready() || Pose->bSeated) return 0.f;
    const auto P=GetComponentTransform().InverseTransformPosition(WorldMark);
    const auto N=GetComponentTransform().InverseTransformVectorNoScale(Inward);
    PosadkaRig::Vec Normal{-float(N.Y),0,float(N.X)};
    if (Normal.Size2()>.25f) Normal=Normal.Unit(); else Normal={};
    Pose->Crossing=Crossing;
    Pose->AtDoor.Track(Progress,{-.01f*float(P.Y),.01f*float(P.Z),.01f*float(P.X)},bAtPanel,DeltaSeconds,Normal);
    return Pose->AtDoor.Bend();
}

void UPosadkaHero::Advance(float DeltaSeconds,float VerticalCm,bool bAirborne,const FVector& Focus,
                           float FloorGapCm,float LatchTime,bool bFreed)
{
    if (!Ready()) return;
    Pose->Latch=LatchTime;
    Pose->bFreed=bFreed;
    const float Dt=FMath::Clamp(DeltaSeconds,0.f,.1f);
    auto& S=*Pose;
    S.Seconds=FMath::Fmod(S.Seconds+Dt,2512.f);
    if (!S.bActing) S.Weight=FMath::Max(0.f,S.Weight-6.f*Dt);
    S.Walk.Advance(FootOrigin(),DeltaSeconds,bAirborne,VerticalCm);
    const bool bCut=!IsVisible() || S.Walk.Cut;
    if (bCut) S.Soles.Reset();
    S.Exit.Advance(Dt,bCut);
    S.LastVertical=VerticalCm;
    S.FloorGapCm=FloorGapCm;
    S.Duo.Advance(Dt,bPartner,float(Focus.X),float(Focus.Y),float(Focus.Z));
    if (IsVisible()) UpdatePose(VerticalCm,2.f,false);
}

// Камера может открыться после Advance скрытого компонента. Загружаем
// уже вычисленный такт, не продвигая фазу походки, реплику и часы повторно.
void UPosadkaHero::ShowForShot()
{
    if (IsVisible() || !Ready() || Pose->bSeated) return;
    UpdatePose(Pose->LastVertical,2.f,false);
    SetVisibility(true,true);
}

void UPosadkaHero::SeatPassenger(bool bUtug)
{
    if (Pose.IsValid()) return;
    bPassenger=true;
    bPartner=bUtug;
    SetRelativeLocation(FVector(-30,36,24.5));
}

bool UPosadkaHero::Photograph(bool bUtug,const PosadkaPassenger::Frame& Grip,float Seconds,const PosadkaFace::Cue* Line)
{
    if (!bPassenger || !Pose.IsValid() || !Pose->bSeated || !IsValid(Head) || !IsValid(Skin)) return false;
    Pose->Grip=Grip;
    Pose->Line=Line ? *Line:PosadkaFace::Cue{};
    Pose->Seconds=Seconds;
    if (!HasRole(bUtug) || Pose->RequestedOutfit!=Pose->Data->Chosen[bUtug])
        return RebuildAvatar(bUtug) && HasRole(bUtug);
    UpdatePose(0,0,false);
    return true;
}

void UPosadkaHero::Drive(float DeltaSeconds,float Steer,const PosadkaFace::Cue* Line,const PosadkaTransfer::Frame* Hands)
{
    if (!Ready()) return;
    Pose->Line=Line ? *Line:PosadkaFace::Cue{};
    Pose->Seconds=FMath::Fmod(Pose->Seconds+DeltaSeconds,2512.f);
    // P35G заканчивается на ±0,62 рад. Сама колонка вращается и дальше.
    Pose->Column=3.2f*.62f*Steer;
    Pose->Hands=Hands ? *Hands:PosadkaTransfer::Frame(Pose->Column,bPartner);
    UpdatePose(0,FMath::Clamp(Steer,-1.f,1.f),false);
}

void UPosadkaHero::ForCaptain()
{
    if (Pose.IsValid()) return;
    ForRecording(false,0);
    bCaptain=true;
}

bool UPosadkaHero::HasCaptain() const
{
    return bCaptain && Ready() && IsValid(CaptainHat) && IsValid(CaptainJacket) &&
        CaptainHat->IsRegistered() && CaptainJacket->IsRegistered();
}

// Снимок выбора до создания актёра сцены. Недоступные материалы и
// сетки обрабатываются в RebuildAvatar так же, как на улице.
int32 UPosadkaHero::SelectedOutfit(bool bUtug)
{
    const auto Data=FHeroData::Load();
    return Data ? Data->Chosen[bUtug]:0;
}

void UPosadkaHero::ForRecording(bool bUtug,int32 Slot)
{
    if (Pose.IsValid()) return;
    bPartner=bUtug;
    TakeOutfit=Slot;
}

// Состояние жестов ведёт миссия. Не удерживаем ссылку между
// кадрами и не включаем запись с обменом ключом на длинном ожидании.
void UPosadkaHero::SpotterTake(const PosadkaSpotter::Cue& Shot)
{
    if (!Ready() || TakeOutfit==INDEX_NONE || Pose->bSeated || Pose->bRecording ||
        Pose->bEncore || Pose->Latch>=0.f || Pose->Weight>0.f) return;
    UpdatePose(0,2.f,false,&Shot);
}

void UPosadkaHero::RowTake(const PosadkaRow::Take& Shot)
{
    if (!Ready() || TakeOutfit==INDEX_NONE || Pose->bSeated || Pose->bRecording ||
        Pose->bEncore || Pose->Latch>=0.f || Pose->Weight>0.f) return;
    UpdatePose(0,2.f,false,nullptr,&Shot);
}

// Only the two on-foot components owned by the memory enter this path.
// The live pilot, walker and passenger keep their own clocks.
bool UPosadkaHero::ForEncore()
{
    if (!Ready() || Pose->bSeated || TakeOutfit==INDEX_NONE || Pose->Outfit!=TakeOutfit) return false;
    if (Pose->bEncore) return true;
    if (bPartner)
    {
        // Эти компоненты принадлежат только актёру воспоминания.
        EncoreBand=PosadkaStory::MakeProp(Head,PosadkaEncore::Headwear(),nullptr);
        EncoreCape=PosadkaStory::MakeProp(this,PosadkaEncore::Cape(),&PosadkaEncore::TrimRest().Bind);
        if (!IsValid(EncoreBand) || !IsValid(EncoreCape)) return false;
        EncoreBand->SetVisibility(true);
        EncoreCape->SetVisibility(true);
    }
    Pose->bEncore=true;
    return true;
}

void UPosadkaHero::GateTake(const PosadkaGate::Take& Shot)
{
    if (!Ready() || !Shot.Open || Pose->bSeated || TakeOutfit==INDEX_NONE) return;
    Pose->Meeting=Shot;
    Pose->bRecording=true;
    Pose->Seconds=float(Shot.T);
    UpdatePose(0,2.f,false);
}

void UPosadkaHero::CafeTake(const PosadkaCafe::Take& Shot)
{
    if (!Ready() || Pose->bSeated || bPartner==Shot.Author() || TakeOutfit==INDEX_NONE) return;
    Pose->Cafe=Shot;
    Pose->bRecording=true;
    Pose->Seconds=float(Shot.T);
    UpdatePose(0,2.f,false);
}

void UPosadkaHero::ForMedicDriver()
{
    if (Pose.IsValid()) return;
    ForRecording(true,0);
    bMedic=true;
}

void UPosadkaHero::BillTake(const PosadkaBill::Take& Shot)
{
    if (!HasRole(true) || Pose->bSeated || TakeOutfit==INDEX_NONE || !Shot.Active()) return;
    UpdatePose(0,2.f,false,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,&Shot);
}

void UPosadkaHero::ShiftTake(const PosadkaShift::Take& Shot)
{
    if (!HasRole(true) || Pose->bSeated || TakeOutfit==INDEX_NONE || !Shot.Active()) return;
    UpdatePose(0,2.f,false,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,&Shot);
}

void UPosadkaHero::BulletinTake(const PosadkaBulletin::Take& Shot)
{
    if (!HasRole(true) || Pose->bSeated || TakeOutfit==INDEX_NONE || !Shot.Active()) return;
    UpdatePose(0,2.f,false,nullptr,nullptr,nullptr,nullptr,nullptr,&Shot);
}

void UPosadkaHero::StarletTake(const PosadkaStarlet::Night& Shot)
{
    if (!Ready() || Pose->bSeated || TakeOutfit==INDEX_NONE) return;
    // Предмет принадлежит временному актёру StarletRoom, который уничтожается
    // вместе со сценой при пропуске и прерывании. У водителя другой компонент.
    const bool bListen=Shot.Active() && Shot.Number==73 && Shot.Apron.Active() && HasRole(false);
    if (bListen || Pose->bApronMonitorTried)
    {
        static const FName MonitorTag(TEXT("ApronMonitor"));
        if (!Pose->bApronMonitorTried)
        {
            Pose->bApronMonitorTried=true;
            if (auto* Monitor=PosadkaStory::MakeProp(Head,PosadkaApron::Earpiece(),nullptr))
                Monitor->ComponentTags.Add(MonitorTag);
        }
        for (USceneComponent* Child:Head->GetAttachChildren())
            if (IsValid(Child) && Child->ComponentHasTag(MonitorTag) && Child->IsVisible()!=bListen)
                Child->SetVisibility(bListen);
    }
    if (!Shot.Active()) return;
    UpdatePose(0,2.f,false,nullptr,nullptr,nullptr,nullptr,&Shot);
}

void UPosadkaHero::WestTake(const PosadkaWest::Escape& Shot)
{
    if (!Ready() || Pose->bSeated || bPartner || TakeOutfit==INDEX_NONE) return;
    UpdatePose(0,2.f,false,nullptr,nullptr,nullptr,&Shot);
}

void UPosadkaHero::WardTake(const PosadkaWard::Rescue& Shot)
{
    if (!Ready() || Pose->bSeated || (!bPartner && TakeOutfit==INDEX_NONE) || Pose->bRecording) return;
    UpdatePose(0,2.f,false,nullptr,nullptr,&Shot);
}

void UPosadkaHero::RecordTake(float Seconds,float Hold,bool bSolo)
{
    if (!Ready() || Pose->bSeated) return;
    Pose->bRecording=true;
    Pose->KeyHold=Hold;
    Pose->bSolo=Pose->bEncore && bSolo;
    Pose->Seconds=Seconds;
    UpdatePose(0,2.f,false);
}

void UPosadkaHero::UpdatePose(float Vertical,float Steer,bool bCreate,const PosadkaSpotter::Cue* Guide,const PosadkaRow::Take* Row,const PosadkaWard::Rescue* Ward,
                              const PosadkaWest::Escape* West,const PosadkaStarlet::Night* Motel,const PosadkaBulletin::Take* News,
                              const PosadkaShift::Take* Service,const PosadkaBill::Take* Clinic)
{
    auto& S=*Pose;
    S.LastVertical=Vertical;
    const auto& Avatar=*S.Avatar;
    const auto& Sections=Avatar.Parts;
    const auto* Summit=Motel && Motel->Number==93 && !bCaptain ? &Motel->Summit:nullptr;
    const auto& ShotRig=S.Shoes.Pose(Avatar,S.Garment ? &*S.Garment:nullptr,Summit,bPartner);
    auto Layer=S.Duo.Frame(S.Seconds,bPartner,S.bSeated);
    const bool bDirected=Clinic || Service || News || Motel || West || Ward || Row || Guide || S.bRecording;
    const bool bWalk=!bDirected && !S.bSeated;
    const bool bPull=bWalk && S.Latch>=0.f;
    const bool bMoment=bWalk && !bPull && S.bActing;
    if (!bWalk) S.Exit={};
    const bool bRelease=bWalk && !bMoment && !bPull && S.Exit.Arms()>0.f;
    const bool bDoor=bRelease && S.Exit.Door>=0.f;
    const float DoorTime=bPull ? S.Latch:S.Exit.Door;
    const bool bSuccess=bPull ? S.bFreed:S.Exit.Freed;
    const bool bBrush=bRelease && !bDoor && S.bFirst && S.Moment==5;
    const float Arms=bPull || bMoment ? 1.f:bBrush ? S.Exit.Brush(S.MomentTime):S.Exit.Arms();
    const float Gesture=bMoment ? 1.f:bRelease && !bDoor ? PosadkaLocomotion::Smooth(S.Weight):0.f;
    if (Gesture>0.f)
    {
        if (S.Moment>=4) PosadkaWaiting::Perform(S.Moment,S.bFirst,bPartner,S.MomentTime,Gesture,Layer);
        else PosadkaReunion::Perform(S.Moment,S.bFirst,bPartner,S.MomentTime,Gesture,Layer);
        if (S.TalkTime>=0.f)
            PosadkaReunion::Look(S.bFirst,bPartner,S.TalkTime,S.TalkYaw,S.TalkPitch,
                Gesture,Layer,S.Moment,S.MomentTime);
    }
    if (bPull || bDoor) PosadkaDitch::Perform(bSuccess,DoorTime,Arms,Layer);
    const bool bAtDoor=bWalk && !bPull && !bMoment && !bRelease && S.AtDoor.Gain>0.f;
    PosadkaSill::Settle Seat(S.Crossing);
    const bool bCabin=bAtDoor && Seat.Inside();
    if (bCabin) Seat.Eyes(Layer);
    else if (bAtDoor) S.AtDoor.Look(Layer);
    if (bPassenger) PosadkaPassenger::Focus(S.Grip,Layer);
    float Matrices[27*12];
    const float FilmTime=Ward ? float(std::max(0.,Ward->T)):0.f;
    const auto Face=Clinic ? PosadkaBill::Face(*Clinic):
        Service ? PosadkaShift::Face(*Service):
        News ? PosadkaBulletin::Face(*News):
        Motel && bCaptain && Motel->Summit.AtStairs() ? PosadkaStairs::Officer::Face(Motel->Summit):
        Motel && Motel->Terms.Active() ? PosadkaTerms::Face(Motel->Terms,bCaptain ? 2:int(bPartner)):
        Motel ? PosadkaStarlet::Face(*Motel,bPartner):
        West ? PosadkaWest::Face(*West,false):
        Ward ? (bPartner ? PosadkaWard::Look(*Ward):PosadkaWard::Face(FilmTime,Ward->Caught)):
        Row ? PosadkaRow::Face(*Row,bPartner):
        Guide ? PosadkaSpotter::Face(*Guide,bPartner):
        bPull ? PosadkaDitch::Face(S.bFreed,S.Latch):
        S.Meeting.Open ? PosadkaGate::Face(S.Meeting,bPartner):
        S.Cafe.Open ? PosadkaCafe::Face(S.Cafe):S.bRecording ? PosadkaFace::Recording(bPartner,S.bEncore,S.Seconds,S.KeyHold,S.bSolo):
        bRelease && S.Line==PosadkaFace::Cue{} ? S.Exit.Relax():S.Line;
    if (bPull || bMoment) S.Exit.Mark(Face,S.Latch,S.bFreed);
    else if (bRelease && S.Line!=PosadkaFace::Cue{}) S.Exit.Last={};
    if (S.bSeated && !(bPassenger && S.Grip.Close))
        PosadkaFace::SeatEyes(Layer,Face,bPartner,S.Seconds);
    if (bPassenger) PosadkaFace::PassengerEyes(Layer,S.Grip);
    const float Blink=Clinic ? PosadkaBill::Pose(*Clinic,S.Data->Clips,Avatar,Matrices)
        : Service ? PosadkaShift::Pose(*Service,S.Data->Clips,Avatar,Matrices)
        : News ? PosadkaBulletin::Pose(*News,S.Data->Clips,Avatar,Matrices)
        : Motel && bCaptain && Motel->Summit.AtStairs() ? PosadkaStairs::Officer::Pose(Motel->Summit,S.Data->Clips,Avatar,Matrices)
        : Motel && Motel->Terms.Active() ? PosadkaTerms::Pose(Motel->Terms,bCaptain ? 2:int(bPartner),S.Data->Clips,Avatar,Matrices)
        : Motel ? PosadkaStarlet::Pose(*Motel,bPartner,S.Data->Clips,ShotRig,Matrices)
        : West ? PosadkaWest::Patient(*West,S.Data->Clips,Avatar,Matrices,Face)
        : Ward
        ? (bPartner ? PosadkaWard::Push(*Ward,S.Data->Clips,Avatar,Matrices):
            PosadkaWard::Pose(FilmTime,Ward->Caught,S.Data->Clips,Avatar,Matrices))
        : Row
        ? PosadkaRow::Pose(*Row,bPartner,S.Data->Clips,Avatar,Matrices)
        : Guide
        ? PosadkaSpotter::Pose(*Guide,bPartner,S.Data->Clips,Avatar,Matrices)
        : S.Meeting.Open
        ? PosadkaGate::Pose(S.Meeting,bPartner,S.Data->Clips,Avatar,Matrices)
        : S.Cafe.Open
        ? PosadkaCafe::Pose(S.Cafe,S.Data->Clips,Avatar,Matrices)
        : S.bEncore
        ? PosadkaEncore::Pose(bPartner,S.Seconds,S.Data->Clips,Avatar,Matrices,S.bSolo)
        : S.bRecording
        ? PosadkaFirst::Pose(bPartner,S.Seconds,S.Data->Clips,Avatar,Matrices,S.KeyHold)
        : Layer.Closed;
    const float Closed=Face.Lids(Blink);
    const bool bDriverLook=S.bSeated && !bPassenger &&
        (Face.DriverYaw!=S.Previous.DriverYaw || Face.DriverPitch!=S.Previous.DriverPitch);
    const auto* Vehicle=S.bSeated && !bPassenger && !bMedic ? Cast<APosadkaCar>(GetOwner()):nullptr;
    const bool bRim=Vehicle && (Vehicle->VersionIndex()==PosadkaLineup::Torp ||
                                Vehicle->VersionIndex()==PosadkaLineup::Lanos);
    const float BrakeReach=bRim && Vehicle->VersionIndex()==PosadkaLineup::Torp ? Face.DriverBrake:0.f;
    const float BrakeLift=BrakeReach>=1.f ? Face.DriverLift:0.f;
    const bool bTurn=bCreate || BrakeLift!=S.LastLift || BrakeReach!=S.LastBrake || bDriverLook || (bPassenger && S.Grip!=S.PreviousGrip) ||
        !S.bSeated || FMath::Abs(S.LastSteer-Steer)>.001f || bRim!=S.bRim ||
        (bRim && (S.Hands!=S.LastHands || FMath::Abs(S.Column-S.LastColumn)>.002f));
    const bool bBlink=bCreate || S.Closed!=Closed;
    if (!bDirected) Layer.Gaze(Avatar,Matrices,bCabin ? Seat.Key():Steer);
    const float* Eyes=Matrices+25*12;
    if (bCreate || FMemory::Memcmp(S.PreviousEyes,Eyes,sizeof(S.PreviousEyes))!=0)
    {
        S.Dynamic[3].Send(Head,1,Sections[PosadkaRig::Eyes],Matrices,0,bCreate);
        FMemory::Memcpy(S.PreviousEyes,Eyes,sizeof(S.PreviousEyes));
    }
    if (!bBlink && !bTurn && Face==S.Previous) return;
    if (bTurn)
    {
        S.LastSteer=Steer;
        S.bRim=bRim;
        S.LastColumn=S.Column;
        S.LastHands=S.Hands;
        S.LastBrake=BrakeReach;
        // Игра может остановить тик машины и передать позу через Drive
        // напрямую. Сбрасываем рычаг также при такой склейке.
        if (Vehicle && (BrakeLift!=S.LastLift || bCreate)) Vehicle->SetLeverAngle(BrakeLift);
        S.LastLift=BrakeLift;
    }
    S.Closed=Closed;
    const auto& Walk=S.Walk;
    // Встреча и досуг занимают руки и взгляд. Сохраняем опоры и высоту
    // земли под каждым ботинком, в том числе при отмене жеста движением.
    const bool bFree=!bDirected && !S.bSeated && S.Latch<0.f && Walk.Tracked &&
        S.Data->Clips.SupportsFootIK();
    if (!bFree) S.Soles.Reset();
    else if (bAtDoor)
    {
        // Act assigns Bank and Load. Keep the reach on top of the last
        // walking step, including the release when walking away.
        PosadkaGait::UpperBody Motion;
        Walk.Act(Motion);
        Layer.Posture.Shoulders+=Motion.Shoulders;
        Layer.Posture.Bank+=Motion.Bank;
        Layer.Posture.Load+=Motion.Load;
    }
    else if (Gesture==0.f) Walk.Act(Layer.Posture);
    else if (!S.bActing)
    {
        // Первые шаги после отмены. Возвращаем наклон корпуса вместе с
        // отпусканием рук, без скачка в конце затухания жеста.
        PosadkaGait::UpperBody Motion;
        Walk.Act(Motion);
        const float Return=1.f-Gesture;
        Layer.Posture.Shoulders+=Motion.Shoulders*Return;
        Layer.Posture.Bank=Motion.Bank*Return;
        Layer.Posture.Load=Motion.Load*Return;
    }
    if (!bDirected) S.Data->Clips.Sample(S.Seconds,Walk.Phase,Walk.Move*Walk.Amplitude,Walk.Run,
                                         Walk.Air,Vertical,S.LastSteer,Matrices,&Layer.Posture);
    if (bPassenger) PosadkaPassenger::Pose(S.Grip,Matrices);
    else if (S.bSeated) PosadkaFace::DriverLook(Face,Matrices);
    if (bMoment || (bRelease && !bDoor))
    {
        if (S.Moment>=4) PosadkaWaiting::Hands(S.Moment,S.bFirst,bPartner,S.MomentTime,Arms,Matrices);
        else PosadkaReunion::Hands(S.Moment,S.bFirst,bPartner,S.MomentTime,Arms,Matrices);
    }
    if (bPull || bDoor) PosadkaDitch::Hands(bSuccess,DoorTime,Arms,Matrices);
    if (!S.bSeated && !bDirected) PosadkaFooting::Align(Avatar,Matrices,Walk.Run,Walk.Air,S.FloorGapCm);
    if (bFree)
        S.Soles.Apply(Walk,Matrices,Avatar,S.FloorGapCm,[this](PosadkaRig::Vec Point)
        {
            return GroundAt(100.f*Point.Z,-100.f*Point.X);
        });
    if (bAtDoor)
    {
        if (!bCabin) S.AtDoor.Hand(Matrices);
        Seat.Apply(S.Data->Clips,Matrices,bPartner);
    }
    if (bTurn)
    {
        const auto& BodyPart=S.Shoes.Skin(S.Garment ? *S.Garment:Sections[PosadkaRig::Body]);
        if (bPull || (bDoor && S.Exit.Fingers()>0.f))
        {
            const float Hold=bPull ? 1.f:S.Exit.Fingers();
            S.Dynamic[0].SendShaped(Skin,0,BodyPart,Matrices,0,bCreate,
                [&](const auto& V,auto& P)
                {
                    const auto Open=P;
                    PosadkaDitch::Grip(bSuccess,DoorTime,V,P);
                    if (Hold<1.f) P=Open*(1.f-Hold)+P*Hold;
                });
        }
        else if (Seat.Hold)
        {
            S.Dynamic[0].SendOriented(Skin,0,BodyPart,Matrices,0,bCreate,
                [&](const auto& V,auto& P,auto& N,auto& Tangent)
                {
                    Seat.Shape(V,P,N,&Tangent);
                });
        }
        else if (bPassenger && S.Grip.Hold()>0.f)
        {
            const PosadkaPassenger::Mount Support(S.Grip);
            S.Dynamic[0].SendOriented(Skin,0,BodyPart,Matrices,0,bCreate,
                [&](const auto& V,auto& P,auto& N,auto& Tangent)
                {
                    PosadkaPassenger::Fingers(Support,V,P,&N,&Tangent);
                });
        }
        else if (bRim)
        {
            const PosadkaTransfer::Pose Hold(Matrices,bPartner,S.LastColumn,BrakeReach,BrakeLift,S.LastHands);
            S.Dynamic[0].SendOriented(Skin,0,BodyPart,Matrices,0,bCreate,
                [&](const auto& V,auto& P,auto& N,auto& Tangent)
                {
                    Hold.Apply(V,P,&N,&Tangent);
                });
        }
        else if (Motel && Motel->Number==37 && bPartner && Motel->Warm.Now==PosadkaWarm::Phase::Watch)
        {
            // Крупный план в припаркованной Читырке. Актёр и руль
            // стоят на одной отметке, владельца-машины здесь нет.
            const PosadkaSteeringGrip::Grip Hold(Matrices,0.f);
            S.Dynamic[0].SendOriented(Skin,0,BodyPart,Matrices,0,bCreate,
                [&](const auto& V,auto& P,auto& N,auto& Tangent)
                {
                    Hold.Apply(V,P,&N,&Tangent);
                });
        }
        else if (Row)
        {
            S.Dynamic[0].SendOriented(Skin,0,BodyPart,Matrices,0,bCreate,
                [&](const auto& V,auto& P,auto& N,auto& Tangent)
                {
                    PosadkaRow::Grip(*Row,bPartner,Matrices,V,P,&N,&Tangent);
                });
        }
        else if (Summit && Summit->AtWave() && Summit->Pick==2)
        {
            const PosadkaRailGrip::Contact Rail(*Summit,bPartner,Matrices);
            S.Dynamic[0].SendOriented(Skin,0,BodyPart,Matrices,0,bCreate,
                [&](const auto& V,auto& P,auto& N,auto& Tangent)
                {
                    Rail.Apply(V,P,&N,&Tangent);
                });
        }
        else if (Motel && Motel->Number==93 && Motel->Summit.AtYears())
        {
            const double TimeAtGate=Motel->Summit.YearsTime();
            S.Dynamic[0].SendOriented(Skin,0,BodyPart,Matrices,0,bCreate,
                [&](const auto& V,auto& P,auto& N,auto& Tangent)
                {
                    PosadkaTwoYears::Grip(TimeAtGate,bPartner,Matrices,V,P,&N,&Tangent);
                });
        }
        else if (S.Meeting.Open)
        {
            S.Dynamic[0].SendOriented(Skin,0,BodyPart,Matrices,0,bCreate,
                [&](const auto& V,auto& P,auto& N,auto& Tangent)
                {
                    PosadkaGate::Grip(S.Meeting,bPartner,Matrices,V,P,&N,&Tangent);
                });
        }
        else if (S.bRecording && S.bEncore && !S.Cafe.Open)
        {
            const PosadkaEncore::Fingers Digits(bPartner,S.Seconds,Matrices);
            if (Digits.Active)
            {
                S.Dynamic[0].SendOriented(Skin,0,BodyPart,Matrices,0,bCreate,
                    [&](const auto& V,auto& P,auto& N,auto& Tangent)
                    {
                        Digits.Apply(V,P,&N,&Tangent);
                    });
            }
            else S.Dynamic[0].Send(Skin,0,BodyPart,Matrices,0,bCreate);
        }
        else if (S.bRecording && !S.bEncore && !S.Cafe.Open && bPartner && S.Seconds>=10.38f)
        {
            S.Dynamic[0].SendOriented(Skin,0,BodyPart,Matrices,0,bCreate,
                [&](const auto& V,auto& P,auto& N,auto& Tangent)
                {
                    PosadkaFirst::Gather(S.Seconds,Matrices,V,P,&N,&Tangent);
                });
        }
        else S.Dynamic[0].Send(Skin,0,BodyPart,Matrices,0,bCreate);
        PosadkaRig::Transform Bone;
        FMemory::Memcpy(Bone.M,Matrices+4*12,sizeof(Bone.M));
        const auto X=Bone.Rotate({0,0,1}).UE(),Z=Bone.Rotate({0,1,0}).UE(),P=Bone.Point({0,0,0}).UE(100);
        const auto Rotation=FRotationMatrix::MakeFromXZ(FVector(X.X,X.Y,X.Z),FVector(Z.X,Z.Y,Z.Z));
        Head->SetRelativeLocationAndRotation(FVector(P.X,P.Y,P.Z),Rotation.ToQuat());
        if (bCaptain && IsValid(CaptainJacket))
        {
            const auto Chest=PosadkaFirst::Get(Matrices,2);
            const auto CX=Chest.Rotate({0,0,1}).UE(),CZ=Chest.Rotate({0,1,0}).UE(),CP=Chest.Point({0,0,0}).UE(100);
            CaptainJacket->SetRelativeLocationAndRotation(FVector(CP.X,CP.Y,CP.Z),
                FRotationMatrix::MakeFromXZ(FVector(CX.X,CX.Y,CX.Z),FVector(CZ.X,CZ.Y,CZ.Z)).ToQuat());
        }
        if (S.bEncore && IsValid(EncoreCape))
        {
            PosadkaStory::UploadProp(EncoreCape,1,PosadkaEncore::Trim(Matrices,S.Seconds),false);
            const auto Chest=PosadkaFirst::Get(Matrices,2);
            const auto CX=Chest.Rotate({0,0,1}).UE(),CZ=Chest.Rotate({0,1,0}).UE(),CP=Chest.Point({0,0,0}).UE(100);
            const auto Tilt=FRotationMatrix::MakeFromXZ(FVector(CX.X,CX.Y,CX.Z),FVector(CZ.X,CZ.Y,CZ.Z));
            EncoreCape->SetRelativeLocationAndRotation(FVector(CP.X,CP.Y,CP.Z),Tilt.ToQuat());
        }
    }
    // При одной лишь смене мимики не загружаем тело повторно, но
    // восстанавливаем поворот плеча для привязанных к нему вершин шеи.
    else if (bRim) PosadkaTransfer::Pose{Matrices,bPartner,S.LastColumn,BrakeReach,BrakeLift,S.LastHands};
    // Не меняем общую голову, даже если водитель и актёр в боксе
    // используют один P35H. Артикуляция читает исходную линию губ.
    S.Cheeks.Apply(S.Expression,Face.Smile,Face.Tension,Face.Jaw,Face.Round,Face.Downturn);
    const auto& Bind=Sections[PosadkaRig::Face];
    const auto Skull=PosadkaFirst::Get(Matrices,4);
    const bool bClose=bPassenger && S.Grip.Close;
    const auto ShapeBrow=[&](const auto& V,auto& P)
    {
        PosadkaFace::SeatBrow(Avatar,V,P,Face.Brow,bPartner,bPassenger ? S.Grip.Frown():0.f);
    };
    S.Dynamic[1].SendShaped(Skin,1,S.Expression,Matrices,Closed,bCreate,
        [&](const auto& V,auto& P)
        {
            const auto& Reference=Bind.Rest[&V-S.Expression.Rest.data()];
            PosadkaRig::Vec Delta{};
            ShapeBrow(Reference,Delta);
            if (Delta.Size2()>0) P=P+Skull.Rotate({-Delta.Y,Delta.Z,Delta.X}).UE();
        });
    if (bBlink) S.Dynamic[2].Send(Head,0,Sections[PosadkaRig::Lashes],nullptr,Closed,bCreate);
    const int32 BrowSlot=S.Layers-PosadkaRig::Lashes;
    if (bCreate)
    {
        // Не обновляем всю причёску при движении бровей.
        PosadkaRig::Streams Static;
        auto Hair=Sections[PosadkaRig::Hair];
        S.BrowHair=PosadkaFace::SplitBrow(Hair,bPartner);
        Static.Send(Head,PosadkaRig::Hair-PosadkaRig::Lashes,Hair,nullptr,0,true);
        if (!S.BrowHair.Rest.empty()) Head->SetMaterial(BrowSlot,Head->GetMaterial(PosadkaRig::Hair-PosadkaRig::Lashes));
        if (S.Layers>PosadkaRig::Glasses)
            Static.Send(Head,PosadkaRig::Glasses-PosadkaRig::Lashes,Sections[PosadkaRig::Glasses],nullptr,0,true);
    }
    if (!S.BrowHair.Rest.empty() && (bCreate || Face.Brow!=S.Previous.Brow || bClose!=S.bWasClose ||
        (bPassenger && S.Grip.Frown()!=S.PreviousGrip.Frown())))
        S.Brows.SendShaped(Head,BrowSlot,S.BrowHair,nullptr,0,bCreate,ShapeBrow);
    if (bCreate || Face.Jaw!=S.Previous.Jaw || Face.Round!=S.Previous.Round)
        S.Teeth.SendShaped(Head,PosadkaRig::Teeth-PosadkaRig::Lashes,Sections[PosadkaRig::Teeth],nullptr,0,bCreate,
            [&](const auto& V,auto& P){PosadkaFirst::Mouth(bPartner,{Face.Jaw,Face.Round},nullptr,V,P,
                size_t(&V-Sections[PosadkaRig::Teeth].Rest.data()),true);});
    // The cut to the driver's seat already shows Tsarev in his driving
    // glasses. Keep the walker's brow slot intact on cancellation. Only
    // allocate the extra section on first entry, never for the passenger.
    const bool bDrivingGlasses=bCabin && !bCaptain && !bPartner && !S.Crossing.Passenger;
    if (bDrivingGlasses && S.BoardingGlasses==INDEX_NONE)
    {
        S.BoardingGlasses=Head->GetNumSections();
        // Both sections use M_Detail. Reuse the loaded material.
        Head->SetMaterial(S.BoardingGlasses,Head->GetMaterial(PosadkaRig::Teeth-PosadkaRig::Lashes));
        PosadkaRig::Streams Static;
        Static.Send(Head,S.BoardingGlasses,Sections[PosadkaRig::Glasses],nullptr,0,true);
    }
    if (S.BoardingGlasses!=INDEX_NONE && Head->IsMeshSectionVisible(S.BoardingGlasses)!=bDrivingGlasses)
        Head->SetMeshSectionVisible(S.BoardingGlasses,bDrivingGlasses);
    S.PreviousGrip=S.Grip;
    S.Previous=Face;
    S.bWasClose=bClose;
}
