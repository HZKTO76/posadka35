// Воспоминание в боксе. Своя пара компонентов вместо переноса текущей
// машины, её водителя или пешеходов. В кадре нет коллизий и запросов физики.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaBoxKey.h"
#include "Math/RotationMatrix.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstDeck.h"
#include "PosadkaFirstPose.h"
#include "PosadkaHero.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

bool APosadkaMode::StartFirstTake()
{
    if (!Debut.Open() || !IsValid(Car) || !IsValid(Driver) || Driver->GetPawn()!=Car ||
        Driver->GetViewTarget()!=Car || bGarage || bStoryDriving || IsValid(FirstRoom)) return false;
    FString Reason;
    FirstRoom=CreateBay(Reason);
    if (!IsValid(FirstRoom))
    {
        UE_LOG(LogTemp,Warning,TEXT("Первый ряд — %s"),*Reason);
        return false;
    }
    auto* Root=FirstRoom->GetRootComponent();
    const auto Origin=PosadkaFirst::Origin;
    const FVector Here(Origin.X,Origin.Y,Origin.Z);
    auto CastFriend=[&](bool bUtug)
    {
        auto* Performer=NewObject<UPosadkaHero>(FirstRoom);
        Performer->SetupAttachment(Root);
        Performer->ForRecording(bUtug,PosadkaFirst::Costume(bUtug));
        const auto Mark=PosadkaFirst::Stage(bUtug);
        Performer->SetRelativeLocationAndRotation(Here+FVector(Mark.X,Mark.Y,Mark.Z),FRotator(0,Mark.Yaw,0));
        Performer->RegisterComponent();
        Performer->SetVisibility(true,true);
        return Performer;
    };
    FirstAuthor=CastFriend(false);
    FirstFriend=CastFriend(true);
    if (!FirstAuthor->HasRole(false) || !FirstFriend->HasRole(true)) return false;
    const auto Transport=PosadkaStory::FirstDeck::BuildMoving(0.);
    FirstDeck=PosadkaStory::MakeProp(Root,PosadkaStory::FirstDeck::BuildStatic(),&Transport);
    if (!IsValid(FirstDeck)) return false;
    FirstDeck->SetRelativeLocation(Here);
    FirstDeck->SetVisibility(true);
    SpareKey=PosadkaStory::MakeProp(Root,PosadkaFirst::BoxKey::Build(),nullptr);
    if (!IsValid(SpareKey)) return false;
    SpareKey->SetVisibility(true);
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
    if (!UpdateFirstTake()) return false;
    TimeOfDay();
    return true;
}

bool APosadkaMode::UpdateFirstTake()
{
    if (!IsValid(FirstRoom) || !IsValid(FirstEye) || !IsValid(FirstDeck) || !IsValid(SpareKey) ||
        !IsValid(FirstAuthor) || !IsValid(FirstFriend) || !IsValid(Driver) ||
        (FirstCut>=0 && Driver->GetViewTarget()!=FirstEye)) return false;
    const double T=Debut.Time;
    FirstAuthor->RecordTake(float(T),Debut.KeyHold());
    FirstFriend->RecordTake(float(T),Debut.KeyHold());
    // Keep one rigid component in the room. The two grips share its frame
    // during contact, so a change of ownership cannot move it by a socket offset.
    const auto GripFrame=PosadkaFirst::Key(float(T),Debut.KeyHold());
    const auto Origin=PosadkaFirst::Origin;
    auto Axis=[](PosadkaRig::Vec V){return FVector(V.X,V.Y,V.Z);};
    SpareKey->SetRelativeLocationAndRotation(FVector(Origin.X,Origin.Y,Origin.Z)+Axis(GripFrame.At),
        FRotationMatrix::MakeFromXY(Axis(GripFrame.X),Axis(GripFrame.Y)).ToQuat());
    // The shell and upholstery stay in section 0. Nothing moves before
    // contact. A retake still has to lift the key and reset the reels.
    if (T>=5.4 || FirstClock>=5.4)
        PosadkaStory::UploadProp(FirstDeck,1,PosadkaStory::FirstDeck::BuildMoving(T+Debut.KeyWait(),Debut.Delay()),false);
    const auto Frame=PosadkaFirst::Camera(T,Debut.KeyWait());
    auto Position=[this](PosadkaFirst::Point P){return FirstDeck->GetComponentLocation()+FVector(P.X,P.Y,P.Z);};
    const FVector Eye=Position(Frame.Eye),Aim=Position(Frame.Target);
    FirstEye->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
    auto* Lens=FirstEye->GetCameraComponent();
    int32 Width=0,Height=0;
    Driver->GetViewportSize(Width,Height);
    Lens->SetFieldOfView(float(PosadkaFirst::Gate(Width,Height).Fov(Frame.Fov)));
    Lens->PostProcessSettings.DepthOfFieldFocalDistance=float((Aim-Eye).Size());
    Lens->PostProcessSettings.DepthOfFieldFstop=(Frame.Cut==3 || Frame.Cut==6) ? 6.3f:3.6f;
    if (FirstCut<0)
    {
        Driver->SetViewTarget(FirstEye);
        if (Driver->GetViewTarget()!=FirstEye) return false;
    }
    if ((Frame.Cut!=FirstCut || T<FirstClock) && Driver->PlayerCameraManager)
        Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    if (T<FirstClock) GarageAudio(-1);
    GarageAudio();
    FirstCut=Frame.Cut;
    FirstClock=T;
    return true;
}

void APosadkaMode::StopFirstTake()
{
    // Camera ownership can change independently, including during Backspace.
    const bool bLit=FirstCut>=0;
    if (IsValid(FirstEye))
    {
        if (IsValid(Driver) && Driver->GetViewTarget()==FirstEye && IsValid(Car))
        {
            Driver->SetViewTarget(Car);
            if (Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        FirstEye->Destroy();
    }
    FirstEye=nullptr;
    if (IsValid(FirstRoom)) FirstRoom->Destroy();
    FirstRoom=nullptr;
    FirstAuthor=FirstFriend=nullptr;
    FirstDeck=nullptr;
    SpareKey=nullptr;
    FirstCut=-1;
    FirstClock=-1.;
    Debut.Close();
    if (bFirstPaused && IsValid(Car)) Car->SetActorTickEnabled(true);
    bFirstPaused=false;
    if (bLit)
    {
        GarageAudio(-1);
        TimeOfDay();
    }
}
