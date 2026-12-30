// Перебивка у пульта. Не трогаем актёра свадебного воспоминания, камеру
// автомобиля и сохранённый выбор. При отсутствии комплекта остаётся общий план.
#include "PosadkaMode.h"
#include "PosadkaRigStreams.h"
#include "PosadkaRescuePose.h"
#include "PosadkaKasperTongue.h"
#include "PosadkaRescueSet.h"
#include "PosadkaSoundDesk.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
FVector StagePoint(PosadkaRig::Vec V) { return FVector(V.X,V.Y,V.Z); }

UProceduralMeshComponent* StageMesh(AActor* Room)
{
    auto* Mesh=NewObject<UProceduralMeshComponent>(Room);
    Mesh->SetupAttachment(Room->GetRootComponent());
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->RegisterComponent();
    return Mesh;
}
}

struct FPosadkaRescueStage
{
    PosadkaRig::Model Model;
    PosadkaRig::Section Beard;
    PosadkaRig::Streams Whiskers;
    PosadkaStory::Rescue::Expression PreviousFace{};
    PosadkaRig::Streams Dynamic[PosadkaRig::Glasses];
    TWeakObjectPtr<UProceduralMeshComponent> Body,Hair,Console;
    TWeakObjectPtr<ACameraActor> Camera;
    int LastCut=-1;
    float Previous=0.f;

    bool Start(AActor* Room)
    {
        {
            TArray<uint8> File;
            const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaData/runtime/kasper_melange.rig");
            if (!FFileHelper::LoadFileToArray(File,*Path) || !Model.Load(File.GetData(),File.Num())) return false;
        }
        PosadkaKasper::FitTongue(Model);
        Body=StageMesh(Room);
        Hair=StageMesh(Room);
        const TCHAR* Names[]={TEXT("Body"),TEXT("Face"),TEXT("Hair"),TEXT("Eye"),TEXT("Hair"),TEXT("Detail")};
        static_assert(UE_ARRAY_COUNT(Names)==PosadkaRig::Glasses);
        for (int32 I=0;I<PosadkaRig::Glasses;++I)
        {
            const auto Folder=I==PosadkaRig::Body ? TEXT("Kasper/Melange"):TEXT("Kasper");
            const FString Path=FString::Printf(TEXT("/Game/Posadka/%s/M_%s.M_%s"),Folder,Names[I],Names[I]);
            auto* Mat=LoadObject<UMaterialInterface>(nullptr,*Path);
            if (!Mat) return false;
            if (I==PosadkaRig::Hair)
            {
                Hair->SetMaterial(0,Mat);
                Hair->SetMaterial(1,Mat);
                Beard=PosadkaStory::Rescue::SplitBeard(Model.Parts[I]);
                PosadkaRig::Streams Fixed;
                Fixed.Send(Hair.Get(),0,Model.Parts[I],nullptr,0,true);
            }
            else Body->SetMaterial(I,Mat);
        }
        using namespace PosadkaStory;
        auto* Root=Room->GetRootComponent();
        const auto Lever=SoundDesk::BuildMoving(0.);
        Console=MakeProp(Root,SoundDesk::BuildStatic(),&Lever);
        auto* Behind=MakeProp(Root,Rescue::Wings(),nullptr);
        if (!Console.IsValid() || !IsValid(Behind)) return false;
        Console->SetRelativeLocation(StagePoint(Rescue::Fader));
        Console->SetVisibility(true);
        Behind->SetVisibility(true);

        Camera=Room->GetWorld()->SpawnActor<ACameraActor>();
        if (!Camera.IsValid()) return false;
        auto* Lens=Camera->GetCameraComponent();
        Lens->bConstrainAspectRatio=false;
        Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
        auto& Post=Lens->PostProcessSettings;
        Post.bOverride_DepthOfFieldFocalDistance=true;
        Post.bOverride_DepthOfFieldFstop=true;
        Post.bOverride_DepthOfFieldSensorWidth=true;
        Post.DepthOfFieldSensorWidth=36.f;
        return true;
    }

    void Perform(double Seconds,bool bCalled,bool bCreate)
    {
        using namespace PosadkaStory::Rescue;
        float Bones[27*12]{};
        const float Shut=Pose(Model,Bones,Seconds,bCalled);
        const auto Reaction=Expression::At(Seconds,bCalled);
        PosadkaRig::Transform Head;
        FMemory::Memcpy(Head.M,Bones+4*12,sizeof(Head.M));
        for (int32 I=0;I<PosadkaRig::Glasses;++I)
        {
            if (I==PosadkaRig::Hair) continue;
            if (I==PosadkaRig::Face || I==PosadkaRig::Teeth)
                Dynamic[I].SendShaped(Body.Get(),I,Model.Parts[I],Bones,Shut,bCreate,
                    [&](const auto& V,auto& P){ Reaction.Apply(V,P,I==PosadkaRig::Face,Head); });
            else Dynamic[I].Send(Body.Get(),I,Model.Parts[I],Bones,Shut,bCreate);
        }
        // Верхние пряди остаются жёсткими, при изменении рта обновляется только борода.
        if (!Beard.Rest.empty() && (bCreate || PreviousFace.Open!=Reaction.Open || PreviousFace.Relief!=Reaction.Relief))
            Whiskers.SendShaped(Hair.Get(),1,Beard,nullptr,0,bCreate,
                [&](const auto& V,auto& P){P.Z+=Reaction.Lift(V,false);});
        PreviousFace=Reaction;
        const auto Rotation=FRotationMatrix::MakeFromXZ(StagePoint(Head.Rotate({0,0,1}).UE()),
                                                       StagePoint(Head.Rotate({0,1,0}).UE()));
        Hair->SetRelativeLocationAndRotation(StagePoint(Head.Point({}).UE(100)),Rotation.ToQuat());
        const float Progress=Slide(Seconds);
        if (Previous!=Progress)
            PosadkaStory::UploadProp(Console.Get(),1,PosadkaStory::SoundDesk::BuildMoving(Progress),false);
        Previous=Progress;
    }
};

bool APosadkaMode::LostRescueView() const
{
    return RescueStage && RescueStage->LastCut>=0 &&
        (!RescueStage->Camera.IsValid() || Driver->GetViewTarget()!=RescueStage->Camera.Get());
}

bool APosadkaMode::ShowRescue()
{
    using namespace PosadkaStory::Rescue;
    if (!Mixer(Story) || Story.Time>=16.)
    {
        if (RescueStage) StopRescue();
        return false;
    }
    // Загружаем на предыдущем плане один раз за дубль. Если нет данных,
    // не пытаемся перечитывать их на каждом кадре.
    if (!RescueStage && Story.Time>=8.)
    {
        RescueStage=MakeShared<FPosadkaRescueStage>();
        RescueRoom=CreateRescueRoom();
        if (!IsValid(RescueRoom) || !RescueStage->Start(RescueRoom))
        {
            if (IsValid(RescueRoom)) RescueRoom->Destroy();
            RescueRoom=nullptr;
            UE_LOG(LogTemp,Warning,TEXT("POSADKA_RESCUE_SKIPPED — нет пульта или комплекта Melange"));
            return false;
        }
        RescueStage->Perform(12.,false,true);
        UE_LOG(LogTemp,Display,TEXT("POSADKA_RESCUE_READY"));
    }
    if (!Insert(Story) || !IsValid(RescueRoom) || !RescueStage) return false;
    auto& Stage=*RescueStage;
    if (!Stage.Camera.IsValid() || !Stage.Body.IsValid() || !Stage.Hair.IsValid() || !Stage.Console.IsValid())
        return false;

    StoryLight(false);
    Stage.Perform(Story.Time,MixerSignal.Called,false);
    const auto Shot=PosadkaStory::Rescue::Camera(Story.Time,MixerSignal.Called);
    const auto From=StagePoint(Shot.Eye),To=StagePoint(Shot.Aim);
    Stage.Camera->SetActorLocationAndRotation(RescueRoom->GetActorLocation()+From,(To-From).Rotation());
    auto* Lens=Stage.Camera->GetCameraComponent();
    int32 Width=0,Height=0;
    Driver->GetViewportSize(Width,Height);
    const double Ratio=Height>0 ? FMath::Max(1.,double(Width)/(2.39*Height)):1.;
    Lens->SetFieldOfView(float(2.*FMath::RadiansToDegrees(FMath::Atan(Ratio*FMath::Tan(
        FMath::DegreesToRadians(.5*Shot.Fov))))));
    Lens->PostProcessSettings.DepthOfFieldFocalDistance=float((To-From).Size());
    Lens->PostProcessSettings.DepthOfFieldFstop=Shot.Cut==1 ? 8.f:4.f;
    if (Driver->GetViewTarget()!=Stage.Camera.Get()) Driver->SetViewTarget(Stage.Camera.Get());
    if (Driver->GetViewTarget()!=Stage.Camera.Get()) return false;
    if (Shot.Cut!=Stage.LastCut && Driver->PlayerCameraManager)
        Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    Stage.LastCut=Shot.Cut;
    return true;
}

void APosadkaMode::StopRescue()
{
    MixerSignal={};
    if (RescueStage && RescueStage->Camera.IsValid())
    {
        auto* Camera=RescueStage->Camera.Get();
        if (IsValid(Driver) && Driver->GetViewTarget()==Camera && IsValid(StoryCamera))
        {
            Driver->SetViewTarget(StoryCamera);
            if (Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        Camera->Destroy();
    }
    if (IsValid(RescueRoom)) RescueRoom->Destroy();
    RescueRoom=nullptr;
    RescueStage.Reset();
}
