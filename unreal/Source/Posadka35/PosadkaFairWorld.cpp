#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaFairStall.h"
#include "PosadkaRiverProps.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

bool APosadkaMode::FairStopped() const
{
    if (Walker || !IsValid(Car) || !IsValid(Driver)) return false;
    if (!Fair.Local() || !IsValid(FairCamera)) return CanPassKey();
    // Во время съёмки контроллер смотрит на прилавок. Он по-прежнему
    // должен владеть машиной. На ходу сразу возвращаем дорожный вид.
    return FairReturn.Get()==Car && Driver->GetPawn()==Car && Driver->GetViewTarget()==FairCamera &&
        Car->bGrounded && Car->GetActorUpVector().Z>=.85 && !Car->IsParked() &&
        std::abs(Car->Drive.YawRate)<.15 && Car->GetVelocity().Size()*.036<1.;
}

void APosadkaMode::CloseFairView()
{
    if (IsValid(Driver) && FairCamera && Driver->GetViewTarget()==FairCamera &&
        FairReturn.IsValid() && Driver->GetPawn()==FairReturn.Get())
    {
        Driver->SetViewTarget(FairReturn.Get());
        if (Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    if (IsValid(FairCamera)) FairCamera->Destroy();
    FairCamera=nullptr;FairReturn.Reset();FairCut=-1;
}

void APosadkaMode::ClearFairWorld()
{
    CloseFairView();
    StopFairSound();
    if (IsValid(FairGround)) FairGround->Destroy();
    FairGround=nullptr;FairBag=nullptr;
}

void APosadkaMode::UpdateFairWorld()
{
    namespace F=PosadkaFair;
    if (!bChapters || Chapters.Book.Page!=31 || !IsValid(Car) || !IsValid(Driver))
    {
        ClearFairWorld();
        return;
    }
    auto* World=GetWorld();
    if (!World) return;
    // Номер плана относится к конкретной камере. После её уничтожения
    // даже тот же ракурс нужно заново выставить и передать контроллеру.
    if (FairCut>=0 && !IsValid(FairCamera)) CloseFairView();
    const auto At=[](F::Mark P){return FVector(P.X*100.,P.Y*100.,P.Z*100.);};
    const FVector Site=At(F::Counter);
    const FRotator Turn(0.,F::Yaw,0.);
    const double D=FVector::DistSquared2D(Car->GetActorLocation(),Site);
    if (!IsValid(FairGround) && D<30000.*30000. && D>470.*470. &&
        (!IsValid(Walker) || FVector::DistSquared2D(Walker->GetActorLocation(),Site)>320.*320.))
    {
        FairGround=World->SpawnActor<AActor>();
        if (!IsValid(FairGround))
        {
            FairBag=nullptr;
            CloseFairView();
            return;
        }
        auto* Root=NewObject<USceneComponent>(FairGround);
        FairGround->SetRootComponent(Root);
        Root->SetWorldLocation(Site);
        Root->RegisterComponent();
        auto* Booth=PosadkaStory::MakeProp(Root,F::Set::Stall(),nullptr);
        FairBag=PosadkaStory::MakeProp(Root,F::Set::Cash(),nullptr);
        if (!IsValid(Booth) || !IsValid(FairBag)) {ClearFairWorld();return;}
        Booth->SetRelativeLocationAndRotation(FVector::ZeroVector,Turn);
        FairBag->SetRelativeLocationAndRotation(At(F::Bag)-Site,Turn);
        auto* Hull=NewObject<UBoxComponent>(FairGround);
        Hull->SetupAttachment(Root);
        Hull->InitBoxExtent(FVector(97.,153.,133.));
        Hull->SetRelativeLocationAndRotation(FVector(0.,0.,133.),Turn);
        Hull->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Hull->SetCollisionResponseToAllChannels(ECR_Block);
        Hull->RegisterComponent();
        auto* Lamp=NewObject<UPointLightComponent>(FairGround);
        Lamp->SetupAttachment(Root);
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetRelativeLocation(Turn.RotateVector(FVector(-151.,0.,309.)));
        Lamp->SetSourceRadius(12.f);
        Lamp->SetIntensityUnits(ELightUnits::Lumens);
        Lamp->SetAttenuationRadius(430.f);
        Lamp->SetLightColor(FLinearColor(1.f,.61f,.28f));
        Lamp->SetIntensity(970.f);
        Lamp->SetCastShadows(true);
        Lamp->RegisterComponent();
        auto* Fill=NewObject<UPointLightComponent>(FairGround);
        Fill->SetupAttachment(Root);
        Fill->SetMobility(EComponentMobility::Movable);
        Fill->SetRelativeLocation(Turn.RotateVector(FVector(-63.,0.,211.)));
        Fill->SetSourceRadius(18.f);
        Fill->SetIntensityUnits(ELightUnits::Lumens);
        Fill->SetAttenuationRadius(275.f);
        Fill->SetLightColor(FLinearColor(1.f,.73f,.37f));
        Fill->SetIntensity(560.f);
        Fill->SetCastShadows(false);
        Fill->RegisterComponent();
    }
    if (IsValid(FairBag)) FairBag->SetVisibility(!Fair.Away() || Fair.Route==1);
    if (!Fair.Local() || bMap || bGarage || !IsValid(FairGround) || !FairStopped())
    {
        if (FairCamera) CloseFairView();
        return;
    }
    if (!IsValid(FairCamera))
    {
        FairCamera=World->SpawnActor<ACameraActor>();
        if (!IsValid(FairCamera)) return;
        FairReturn=Driver->GetViewTarget();
        auto* Lens=FairCamera->GetCameraComponent();
        Lens->bConstrainAspectRatio=true;
        Lens->SetAspectRatio(2.39f);
        Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    }
    const int Cut=F::Shot(Fair);
    if (Cut==FairCut) return;
    const FVector Eye=At(Cut ? F::Close:F::Wide),Target=At(Cut ? F::Grip:F::Aim);
    FairCamera->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
    FairCamera->GetCameraComponent()->SetFieldOfView(Cut ? 38.f:96.f);
    if (FairCut<0) Driver->SetViewTarget(FairCamera);
    if (Driver->GetViewTarget()!=FairCamera) {CloseFairView();return;}
    if (Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    FairCut=Cut;
}
