// «Голос за стеклом». Снимаем действующего водителя на месте остановки.
// У камеры нет декорации FirstRoom. Метка плана отделяет её от других дублей.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaVerse.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaStoryLens.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/RectLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace PosadkaVerseStage
{
constexpr int32 Window=104,Interior=105;
inline bool Owns(int32 Cut) {return Cut==Window || Cut==Interior;}
}

bool APosadkaMode::StartVerse()
{
    // Чужую камеру или уже включённый свет не забираем.
    if (!Verse.Live() || FirstRoom || FirstEye || FirstCut!=-1 || bFirstPaused || bStoryDriving ||
        (StoryFill && (!IsValid(StoryFill) || StoryFill->IsVisible())) || Walker ||
        Variant!=PosadkaLineup::Torp || Story.Lead!=PosadkaStory::Hero::Tsarev ||
        !CanPassKey() || !Car->Pilot->HasRole(false) || !Car->DriverVisible()) return false;
    auto* Eye=GetWorld()->SpawnActor<ACameraActor>();
    if (!IsValid(Eye)) return false;
    FirstEye=Eye;
    FirstCut=PosadkaVerseStage::Window;
    FirstClock=-1.;
    // SetParked скрывает пилота и меняет состояние подвески.
    bFirstPaused=Car->IsActorTickEnabled();
    if (bFirstPaused) Car->SetActorTickEnabled(false);
    if (!UpdateVerse(0.f))
    {
        StopVerse();
        return false;
    }
    StoryLight(true);
    return true;
}

bool APosadkaMode::UpdateVerse(float Dt)
{
    if (!Verse.Live() || !PosadkaVerseStage::Owns(FirstCut) || !IsValid(FirstEye) || !IsValid(Driver) ||
        !IsValid(Car) || !IsValid(Car->Body) || !IsValid(Car->Pilot) || Walker ||
        Driver->GetPawn()!=Car || Story.Lead!=PosadkaStory::Hero::Tsarev ||
        !Car->Pilot->HasRole(false) || !Car->DriverVisible() || Car->IsActorTickEnabled()) return false;
    auto* Lens=FirstEye->GetCameraComponent();
    const bool bOpening=FirstClock<0.;
    if (!IsValid(Lens) || (bOpening ? Driver->GetViewTarget()!=Car:Driver->GetViewTarget()!=FirstEye))
        return false;

    const auto& Cabin=Car->Body->GetComponentTransform();
    auto Frame=PosadkaStory::Frame(PosadkaStory::Shot::Driver,Verse.T/8.);
    const auto ToWorld=[&Cabin](double X,double Y,double Z)
    {
        return Cabin.TransformPositionNoScale(FVector(X,Y,Z));
    };
    const auto Previous=FirstCut;
    if (FirstCut==PosadkaVerseStage::Window)
    {
        // У стены режем на вторую камеру у зеркала и остаёмся в ней до конца.
        FHitResult Hit;
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaVerseSight),false,Car);
        if (GetWorld()->SweepSingleByObjectType(Hit,ToWorld(Frame.AimX,Frame.AimY,Frame.AimZ),
            ToWorld(Frame.X,Frame.Y,Frame.Z),FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),
            FCollisionShape::MakeSphere(8.f),Query))
            FirstCut=PosadkaVerseStage::Interior;
    }
    if (FirstCut==PosadkaVerseStage::Interior) Frame={20,0,113,-27,-36,113,65};
    const auto Eye=ToWorld(Frame.X,Frame.Y,Frame.Z),Aim=ToWorld(Frame.AimX,Frame.AimY,Frame.AimZ);
    FirstEye->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
    if (bOpening)
    {
        Lens->bConstrainAspectRatio=false;
        Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
        Driver->SetViewTarget(FirstEye);
        if (Driver->GetViewTarget()!=FirstEye) return false;
    }
    int32 Width=0,Height=0;
    Driver->GetViewportSize(Width,Height);
    Lens->SetFieldOfView(float(PosadkaFirst::Gate(Width,Height).Fov(Frame.Fov)));
    if ((bOpening || Previous!=FirstCut || Verse.T<FirstClock) && Driver->PlayerCameraManager)
        Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    const auto Face=PosadkaVerse::Expression(Verse);
    Car->Pilot->Drive(Dt,float(Car->Drive.Steer/.62),&Face);
    FirstClock=Verse.T;
    return true;
}

void APosadkaMode::StopVerse(bool bReturnToRoad)
{
    if (!PosadkaVerseStage::Owns(FirstCut)) return;
    if (bReturnToRoad)
    {
        if (FirstClock>=0. && IsValid(StoryFill)) StoryLight(false);
        if (IsValid(Car))
        {
            if (FirstClock>=0. && IsValid(Car->Pilot) && Car->Pilot->HasRole(false))
                Car->Pilot->Drive(0.f,float(Car->Drive.Steer/.62));
            if (bFirstPaused && !Car->IsActorTickEnabled()) Car->SetActorTickEnabled(true);
            if (IsValid(FirstEye) && IsValid(Driver) && Driver->GetPawn()==Car && Driver->GetViewTarget()==FirstEye)
            {
                Driver->SetViewTarget(Car);
                if (Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
            }
        }
    }
    if (IsValid(FirstEye)) FirstEye->Destroy();
    FirstEye=nullptr;
    FirstClock=-1.;
    FirstCut=-1;
    bFirstPaused=false;
}
