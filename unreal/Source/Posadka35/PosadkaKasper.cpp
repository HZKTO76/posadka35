#include "PosadkaKasper.h"
#include "PosadkaKasperBlink.h"
#include "PosadkaKasperFocus.h"
#include "PosadkaKasperSeat.h"
#include "PosadkaKasperTongue.h"
#include "PosadkaWarmKasper.h"
#include "PosadkaRigStreams.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"

struct FPosadkaKasperPose
{
    PosadkaRig::Model Model;
    PosadkaRig::Streams Face, Lashes, Eyes;
    PosadkaRig::Streams Warm;
    bool bStaged=false,bWarmRig=false;
    float Seconds=0;
    float Closed=0;
    float EyeTransforms[24]{};

    bool Look(float* Bones,const APosadkaKasper& Actor) const
    {
        Model.Gaze(Bones,Seconds,2,true);
        if(!Actor.bUseGazeTarget) return false;
        const FVector& Target=Actor.LocalGazeTarget;
        if(Target.ContainsNaN() || Target.GetAbsMax()>1.e6) return false;
        return PosadkaKasper::Focus(Model,Bones,{float(Target.X),float(Target.Y),float(Target.Z)});
    }
};

APosadkaKasper::APosadkaKasper()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    Portrait=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Portrait"));
    SetRootComponent(Portrait);
    Portrait->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Portrait->SetCanEverAffectNavigation(false);
    Portrait->SetGenerateOverlapEvents(false);
    Portrait->SetCastShadow(true);
}

void APosadkaKasper::BeginPlay()
{
    Super::BeginPlay();
    const FString Root=FPaths::ProjectContentDir()/TEXT("PosadkaData/runtime");
    auto State=MakeShared<FPosadkaKasperPose>();
    auto LoadRig=[&](const TCHAR* Leaf)
    {
        TArray<uint8> File;
        const FString Path=Root/Leaf;
        return FFileHelper::LoadFileToArray(File,*Path) && State->Model.Load(File.GetData(),File.Num());
    };
    UMaterialInterface* OutfitBody=nullptr;
    if(bRamen || bMelange)
    {
        // Serialized levels can keep both flags set. Never mix one portrait's
        // mesh with another one's UV layout, even when an asset is missing.
        const TCHAR* Rig=bRamen ? TEXT("kasper_ramen.rig") : TEXT("kasper_melange.rig");
        const TCHAR* Material=bRamen ? TEXT("/Game/Posadka/Kasper/Ramen/M_Body.M_Body") :
                                      TEXT("/Game/Posadka/Kasper/Melange/M_Body.M_Body");
        if(LoadRig(Rig))
            OutfitBody=LoadObject<UMaterialInterface>(nullptr,Material);
        if(!OutfitBody)
        {
            UE_LOG(LogTemp,Warning,TEXT("Каспер: нет комплекта %s. Используется основной образ."),
                   bRamen ? TEXT("Ramen") : TEXT("Melange"));
            State=MakeShared<FPosadkaKasperPose>();
        }
    }
    if(!OutfitBody && !LoadRig(TEXT("kasper.rig")))
    {
        UE_LOG(LogTemp,Warning,TEXT("Каспер: ошибка чтения kasper.rig в %s"),*Root);
        return;
    }
    PosadkaKasper::FitTongue(State->Model);
    const bool bUseMelange=OutfitBody && !bRamen;
    bool bSitting=false;
    if(bUseMelange && bSeated)
    {
        TArray<uint8> File;
        const FString Path=Root/TEXT("kasper_seated.pose");
        bSitting=FFileHelper::LoadFileToArray(File,*Path) &&
                 PosadkaKasper::Seat::Apply(State->Model,File.GetData(),File.Num());
        if(!bSitting)
            UE_LOG(LogTemp,Warning,TEXT("Каспер: сидячая поза отсутствует или не подходит. Сохранена стойка."));
    }
    const TCHAR* Names[]={TEXT("Body"),TEXT("Face"),TEXT("Hair"),TEXT("Eye"),TEXT("Hair"),TEXT("Detail"),TEXT("Detail")};
    static_assert(UE_ARRAY_COUNT(Names)==PosadkaRig::LayerCount);
    UMaterialInterface* Materials[PosadkaRig::LayerCount]{};
    for(int32 I=0;I<PosadkaRig::LayerCount;++I)
    {
        const FString Name=FString::Printf(TEXT("/Game/Posadka/Kasper/M_%s.M_%s"),Names[I],Names[I]);
        Materials[I]=I==PosadkaRig::Body && OutfitBody ? OutfitBody : LoadObject<UMaterialInterface>(nullptr,*Name);
        if(!Materials[I])
        {
            UE_LOG(LogTemp,Warning,TEXT("Каспер: отсутствует %s"),*Name);
            return;
        }
    }
    State->bWarmRig=bUseMelange && !bSitting;
    Pose=State;
    PosadkaRig::Streams Fixed;
    float Bones[27*12]{};
    const bool bFocused=State->Look(Bones,*this);
    if(bUseGazeTarget && !bFocused)
        UE_LOG(LogTemp,Warning,TEXT("Каспер: точка взгляда недоступна. Сохранён обычный взгляд."));
    FMemory::Memcpy(State->EyeTransforms,Bones+25*12,sizeof(State->EyeTransforms));
    for(int32 I=0;I<PosadkaRig::LayerCount;++I)
    {
        auto& Stream=I==PosadkaRig::Face ? State->Face : I==PosadkaRig::Lashes ? State->Lashes :
                     I==PosadkaRig::Eyes ? State->Eyes : Fixed;
        Portrait->SetMaterial(I,Materials[I]);
        Stream.Send(Portrait,I,State->Model.Parts[I],I==PosadkaRig::Eyes ? Bones : nullptr,0,true);
    }
    Portrait->SetMeshSectionVisible(PosadkaRig::Glasses,bGlasses);
    SetActorTickEnabled(true);
    UE_LOG(LogTemp,Display,TEXT("POSADKA_KASPER_READY sections=%d melange=%d glasses=%d seated=%d focus=%d ramen=%d"),
           Portrait->GetNumSections(),int32(bUseMelange),int32(bGlasses),int32(bSitting),int32(bFocused),
           int32(OutfitBody && bRamen));
}

void APosadkaKasper::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Pose.IsValid() || Pose->bStaged) return;
    if(Portrait->IsMeshSectionVisible(PosadkaRig::Glasses)!=bGlasses)
        Portrait->SetMeshSectionVisible(PosadkaRig::Glasses,bGlasses);
    auto& State=*Pose;
    State.Seconds=FMath::Fmod(State.Seconds+DeltaSeconds,2512.f);
    const auto& Parts=State.Model.Parts;
    float Bones[27*12]{};
    State.Look(Bones,*this);
    if(FMemory::Memcmp(State.EyeTransforms,Bones+25*12,sizeof(State.EyeTransforms)))
    {
        State.Eyes.Send(Portrait,PosadkaRig::Eyes,Parts[PosadkaRig::Eyes],Bones,0,false);
        FMemory::Memcpy(State.EyeTransforms,Bones+25*12,sizeof(State.EyeTransforms));
    }
    const float Closed=PosadkaKasper::Blink(State.Seconds);
    if(Closed!=State.Closed)
    {
        State.Face.Send(Portrait,PosadkaRig::Face,Parts[PosadkaRig::Face],nullptr,Closed,false);
        State.Lashes.Send(Portrait,PosadkaRig::Lashes,Parts[PosadkaRig::Lashes],nullptr,Closed,false);
        State.Closed=Closed;
    }
}


bool APosadkaKasper::WarmTake(const PosadkaWarm::Take& V)
{
    if (!V.Active() || !Pose.IsValid() || !Pose->bWarmRig || bRamen || bSeated || bGlasses ||
        !IsValid(Portrait.Get()) || Portrait->GetNumSections()!=PosadkaRig::LayerCount) return false;
    auto& State=*Pose;
    if (!State.bStaged)
    {
        SetActorTickEnabled(false);
        State.bStaged=true;
    }
    float Bones[27*12];
    const auto Play=PosadkaWarm::Kasper(State.Model,V,Bones);
    // Один временный буфер на тело, волосы и рот. SendShaped отправляет
    // копию в секцию и сохраняет уже загруженные UV, индексы и материалы.
    for (int32 I=0;I<PosadkaRig::Glasses;++I)
    {
        const auto& Part=State.Model.Parts[I];
        auto& Stream=I==PosadkaRig::Face ? State.Face:I==PosadkaRig::Lashes ? State.Lashes:
            I==PosadkaRig::Eyes ? State.Eyes:State.Warm;
        if (&Stream==&State.Warm)
        {
            const int32 Count=int32(Part.Rest.size());
            Stream.P.SetNumUninitialized(Count,EAllowShrinking::No);
            Stream.N.SetNumUninitialized(Count,EAllowShrinking::No);
            Stream.Tangents.SetNum(Count,EAllowShrinking::No);
        }
        Stream.SendShaped(Portrait,I,Part,Bones,Play.Closed,false,
            [&](const PosadkaRig::Vertex& Vertex,PosadkaRig::Vec& Point){Play.Shape(I,Vertex,Point);});
    }
    return true;
}
