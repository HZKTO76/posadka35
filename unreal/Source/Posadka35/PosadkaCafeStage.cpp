// Отдельная площадка короткой вставки. Не перемещаем машину, не меняем
// освещение дороги после дубля и не берём управление вторым персонажем.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaCafePose.h"
#include "PosadkaCafeCounter.h"
#include "PosadkaBoxKey.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/RectLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

bool APosadkaMode::StartCafe()
{
    if (IsValid(FirstRoom) || !IsValid(Car) || !IsValid(Driver) ||
        Driver->GetPawn()!=Car || Driver->GetViewTarget()!=Car) return false;
    FirstRoom=GetWorld()->SpawnActor<AActor>();
    if (!IsValid(FirstRoom)) return false;
    auto* Root=NewObject<USceneComponent>(FirstRoom);
    FirstRoom->SetRootComponent(Root);
    Root->SetWorldLocation(FVector(0.,0.,-18000.));
    Root->RegisterComponent();
    FirstDeck=PosadkaStory::MakeProp(Root,PosadkaCafe::Backdrop(),nullptr);
    if (!IsValid(FirstDeck)) return false;
    FirstDeck->SetVisibility(true);
    const bool bKey=Cafe.Return || Cafe.Pick==1;
    SpareKey=PosadkaStory::MakeProp(Root,bKey ? PosadkaFirst::BoxKey::Build():PosadkaCafe::Recorder(),nullptr);
    if (!IsValid(SpareKey)) return false;
    SpareKey->SetVisibility(true);
    const auto CastActor=[this,Root](bool bFriend)
    {
        auto* Actor=NewObject<UPosadkaHero>(FirstRoom);
        Actor->SetupAttachment(Root);
        Actor->ForRecording(bFriend,PosadkaFirst::Costume(bFriend));
        const auto Mark=PosadkaCafe::Actor;
        Actor->SetRelativeLocationAndRotation(FVector(Mark.X,Mark.Y,Mark.Z),FRotator(0,Mark.Yaw,0));
        Actor->RegisterComponent();
        Actor->SetVisibility(false,true);
        return Actor;
    };
    FirstFriend=CastActor(true);
    FirstAuthor=CastActor(false);
    if (!FirstFriend->HasRole(true) || !FirstAuthor->HasRole(false)) return false;
    for (const auto& Spec:PosadkaCafe::Light)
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
    if (!UpdateCafe()) return false;
    TimeOfDay();
    CafeSound();
    return true;
}

bool APosadkaMode::UpdateCafe()
{
    if (!IsValid(FirstRoom) || !IsValid(FirstDeck) || !IsValid(FirstFriend) || !IsValid(FirstAuthor) ||
        !IsValid(SpareKey) || !IsValid(FirstEye) || !IsValid(Driver) ||
        (FirstCut>=0 && Driver->GetViewTarget()!=FirstEye)) return false;
    const auto Frame=PosadkaCafe::Camera(Cafe);
    const bool bCut=Frame.Cut!=FirstCut || Cafe.T<FirstClock;
    if (bCut)
    {
        FirstFriend->SetVisibility(!Cafe.Author(),true);
        FirstAuthor->SetVisibility(Cafe.Author(),true);
        SpareKey->SetVisibility(!Cafe.Author() || (Cafe.Return || Cafe.Actual()==1));
    }
    (Cafe.Author() ? FirstAuthor:FirstFriend)->CafeTake(Cafe);
    if (Cafe.Return || Cafe.Pick==1)
    {
        const auto P=PosadkaCafe::KeyAt(Cafe);
        SpareKey->SetRelativeLocationAndRotation(FVector(P.X,P.Y,P.Z),FRotator(0,90,0));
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
    Lens->PostProcessSettings.DepthOfFieldFstop=(Frame.Cut==2 || Frame.Cut==4) ? 6.3f:3.6f;
    if (FirstCut<0)
    {
        Driver->SetViewTarget(FirstEye);
        if (Driver->GetViewTarget()!=FirstEye) return false;
    }
    if (bCut && Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    FirstCut=Frame.Cut;
    FirstClock=Cafe.T;
    return true;
}

void APosadkaMode::StopCafe()
{
    if (ChapterSignal.IsValid()) ChapterSignal->Stop();
    Cafe={};
    StopRecording();
}
