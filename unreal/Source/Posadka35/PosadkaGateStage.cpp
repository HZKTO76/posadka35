// Общая площадка для двух актёров у ворот (№8) и на концерте у ДК (№13).
// Только управляем штатной площадкой. Решения и переключение остаются у главы.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaGatePose.h"
#include "PosadkaRowPose.h"
#include "PosadkaRowSet.h"
#include "Math/RotationMatrix.h"
#include "PosadkaGateYard.h"
#include "PosadkaFirstCamera.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/RectLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

bool APosadkaMode::StartGate()
{
    const bool bLive=RowScene.Live();
    if (bLive==Gate.Scene.Open || IsValid(FirstRoom) || !IsValid(Car) || !IsValid(Driver) || bGarage || bStoryDriving ||
        Driver->GetPawn()!=Car || Driver->GetViewTarget()!=Car) return false;
    FirstRoom=GetWorld()->SpawnActor<AActor>();
    if (!IsValid(FirstRoom)) return false;
    auto* Root=NewObject<USceneComponent>(FirstRoom);
    FirstRoom->SetRootComponent(Root);
    Root->SetWorldLocation(FVector(0.,0.,-18000.));
    Root->RegisterComponent();
    FirstDeck=PosadkaStory::MakeProp(Root,bLive ? PosadkaRow::Platform():PosadkaGate::Yard(Gate.Scene),nullptr);
    if (bLive)
    {
        SpareKey=PosadkaStory::MakeProp(Root,PosadkaRow::Microphone(),nullptr);
        if (!IsValid(SpareKey)) return false;
        SpareKey->SetVisibility(true);
    }
    if (!IsValid(FirstDeck)) return false;
    FirstDeck->SetVisibility(true);
    const auto CastActor=[this,Root,bLive](bool bFriend)
    {
        auto* Actor=NewObject<UPosadkaHero>(FirstRoom);
        Actor->SetupAttachment(Root);
        Actor->ForRecording(bFriend,PosadkaFirst::Costume(bFriend));
        const auto Mark=bLive ? PosadkaRow::Stage(bFriend):PosadkaGate::Stage(bFriend);
        Actor->SetRelativeLocationAndRotation(FVector(Mark.X,Mark.Y,Mark.Z),FRotator(0,Mark.Yaw,0));
        Actor->RegisterComponent();
        Actor->SetVisibility(true,true);
        return Actor;
    };
    FirstFriend=CastActor(true);
    FirstAuthor=CastActor(false);
    if (!FirstFriend->HasRole(true) || !FirstAuthor->HasRole(false)) return false;
    for (const auto& Spec:(bLive ? PosadkaRow::Lights:PosadkaGate::Light))
    {
        auto* Light=NewObject<URectLightComponent>(FirstRoom);
        const FVector P(Spec.X,Spec.Y,Spec.Z),Aim(Spec.AimX,Spec.AimY,Spec.AimZ);
        Light->SetupAttachment(Root);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetRelativeLocationAndRotation(P,(Aim-P).Rotation());
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetIntensity(Spec.Lumens);
        Light->SetLightColor(FLinearColor(Spec.R,Spec.G,Spec.B));
        Light->SetSourceWidth(Spec.Width);
        Light->SetSourceHeight(Spec.Height);
        Light->SetAttenuationRadius(Spec.Range);
        Light->SetCastShadows(Spec.Shadow);
        Light->RegisterComponent();
    }
    FirstEye=GetWorld()->SpawnActor<ACameraActor>();
    if (!IsValid(FirstEye)) return false;
    auto* Lens=FirstEye->GetCameraComponent();
    Lens->bConstrainAspectRatio=false;
    Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    auto& Film=Lens->PostProcessSettings;
    Film.bOverride_DepthOfFieldFocalDistance=true;
    Film.bOverride_DepthOfFieldFstop=true;
    Film.bOverride_DepthOfFieldSensorWidth=true;
    Film.DepthOfFieldSensorWidth=36.f;
    bFirstPaused=Car->IsActorTickEnabled();
    if (bFirstPaused) Car->SetActorTickEnabled(false);
    if (!UpdateGate()) return false;
    TimeOfDay();
    if (bLive) RowSound(false); else GateSound();
    return true;
}

bool APosadkaMode::UpdateGate()
{
    const bool bLive=RowScene.Live();
    if (!IsValid(FirstRoom) || !IsValid(FirstDeck) || !IsValid(FirstFriend) || !IsValid(FirstAuthor) ||
        bLive==Gate.Scene.Open || !IsValid(FirstEye) || !IsValid(Driver) || !IsValid(Car) || Driver->GetPawn()!=Car ||
        (FirstCut>=0 && Driver->GetViewTarget()!=FirstEye)) return false;
    const auto Frame=bLive ? PosadkaRow::ShotAt(RowScene.Scene):PosadkaGate::Camera(Gate.Scene);
    const double Clock=bLive ? RowScene.Scene.T:Gate.Scene.T;
    const bool bCut=Frame.Cut!=FirstCut || Clock<FirstClock;
    if (bLive)
    {
        if (!IsValid(SpareKey)) return false;
        FirstAuthor->RowTake(RowScene.Scene);
        FirstFriend->RowTake(RowScene.Scene);
        const auto Grip=PosadkaRow::Mic(RowScene.Scene);
        const auto Axis=[](PosadkaRig::Vec V){return FVector(V.X,V.Y,V.Z);};
        SpareKey->SetRelativeLocationAndRotation(Axis(Grip.At),
            FRotationMatrix::MakeFromXY(Axis(Grip.X),Axis(Grip.Y)).ToQuat());
    }
    else
    {
        FirstAuthor->GateTake(Gate.Scene);
        FirstFriend->GateTake(Gate.Scene);
    }
    const auto ToWorld=[this](PosadkaFirst::Point P)
    {
        return FirstRoom->GetActorLocation()+FVector(P.X,P.Y,P.Z);
    };
    const FVector Eye=ToWorld(Frame.Eye),Aim=ToWorld(Frame.Target);
    FirstEye->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
    auto* Lens=FirstEye->GetCameraComponent();
    int32 Width=0,Height=0;
    Driver->GetViewportSize(Width,Height);
    Lens->SetFieldOfView(float(PosadkaFirst::Gate(Width,Height).Fov(Frame.Fov)));
    Lens->PostProcessSettings.DepthOfFieldFocalDistance=float((Aim-Eye).Size());
    Lens->PostProcessSettings.DepthOfFieldFstop=Frame.Fov<40. ? 3.6f:6.3f;
    if (FirstCut<0)
    {
        Driver->SetViewTarget(FirstEye);
        if (Driver->GetViewTarget()!=FirstEye) return false;
    }
    if (bCut && Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    FirstCut=Frame.Cut;
    FirstClock=Clock;
    return true;
}

void APosadkaMode::StopGate()
{
    if (ChapterSignal.IsValid()) ChapterSignal->Stop();
    if (GateEcho.IsValid()) GateEcho->Stop();
    Gate.Scene={};
    if (IsValid(Driver) && IsValid(FirstEye) && Driver->GetViewTarget()==FirstEye &&
        Driver->GetPawn()!=Car && IsValid(Driver->GetPawn()))
        Driver->SetViewTarget(Driver->GetPawn());
    StopRecording();
}
