// Воспоминание в боксе. Своя пара компонентов вместо переноса текущей
// машины, её водителя или пешеходов. В кадре нет коллизий и запросов физики.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaBoxKey.h"
#include "Math/RotationMatrix.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstDeck.h"
#include "PosadkaFirstPose.h"
#include "PosadkaEncorePose.h"
#include "PosadkaHero.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

bool APosadkaMode::StartFirstTake() { return Debut.Open() && !Remix.Open() && StartRecording(); }
bool APosadkaMode::UpdateFirstTake() { return Debut.Open() && UpdateRecording(); }
void APosadkaMode::StopFirstTake() { Debut.Close(); StopRecording(); }

bool APosadkaMode::StartEncore() { return Remix.Open() && !Debut.Open() && StartRecording(); }
bool APosadkaMode::UpdateEncore() { return Remix.Open() && UpdateRecording(); }
void APosadkaMode::StopEncore() { Remix.Close(); StopRecording(); }

bool APosadkaMode::StartRecording()
{
    if (!IsValid(Car) || !IsValid(Driver) || Driver->GetPawn()!=Car ||
        Driver->GetViewTarget()!=Car || bGarage || bStoryDriving || IsValid(FirstRoom)) return false;
    FString Reason;
    FirstRoom=CreateBay(Reason);
    if (!IsValid(FirstRoom))
    {
        UE_LOG(LogTemp,Warning,TEXT("Съёмка в боксе — %s"),*Reason);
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
    if (Remix.Open() && (!FirstFriend->ForEncore() || !FirstAuthor->ForEncore())) return false;
    const auto Transport=Remix.Open() ? PosadkaStory::FirstDeck::BuildEncore(0.):PosadkaStory::FirstDeck::BuildMoving(0.);
    FirstDeck=PosadkaStory::MakeProp(Root,PosadkaStory::FirstDeck::BuildStatic(),&Transport);
    if (!IsValid(FirstDeck)) return false;
    FirstDeck->SetRelativeLocation(Here);
    FirstDeck->SetVisibility(true);
    if (!Remix.Open())
    {
        SpareKey=PosadkaStory::MakeProp(Root,PosadkaFirst::BoxKey::Build(),nullptr);
        if (!IsValid(SpareKey)) return false;
        SpareKey->SetVisibility(true);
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
    if (!UpdateRecording()) return false;
    TimeOfDay();
    return true;
}

bool APosadkaMode::OwnsStage() const
{
    return IsValid(FirstEye) && IsValid(Driver) && Driver->GetViewTarget()==FirstEye &&
        IsValid(FirstRoom) && IsValid(FirstDeck) && IsValid(FirstAuthor) && IsValid(FirstFriend);
}

bool APosadkaMode::UpdateRecording()
{
    const bool bEncore=Remix.Open();
    if (!IsValid(FirstRoom) || !IsValid(FirstEye) || !IsValid(FirstDeck) || (!bEncore && !IsValid(SpareKey)) ||
        !IsValid(FirstAuthor) || !IsValid(FirstFriend) || !IsValid(Driver) ||
        (FirstCut>=0 && Driver->GetViewTarget()!=FirstEye)) return false;
    const double T=bEncore ? Remix.Time:Debut.Time;
    const float Hold=bEncore ? 0.f:Debut.KeyHold();
    const bool bSolo=bEncore && Remix.Mix==PosadkaStory::Job::Broken;
    FirstAuthor->RecordTake(float(T),Hold,bSolo);
    FirstFriend->RecordTake(float(T),Hold,bSolo);
    if (!Remix.Open())
    {
        // Keep one rigid component in the room. The two grips share its frame
        // during contact, so a change of ownership cannot move it by a socket offset.
        const auto GripFrame=PosadkaFirst::Key(float(T),Debut.KeyHold());
        const auto Origin=PosadkaFirst::Origin;
        auto Axis=[](PosadkaRig::Vec V){return FVector(V.X,V.Y,V.Z);};
        SpareKey->SetRelativeLocationAndRotation(FVector(Origin.X,Origin.Y,Origin.Z)+Axis(GripFrame.At),
            FRotationMatrix::MakeFromXY(Axis(GripFrame.X),Axis(GripFrame.Y)).ToQuat());
    }
    // The shell and upholstery stay in section 0. Nothing moves before
    // contact. A retake still has to lift the key and reset the reels.
    if (bEncore)
        PosadkaStory::UploadProp(FirstDeck,1,PosadkaStory::FirstDeck::BuildEncore(T),false);
    else if (T>=5.4 || FirstClock>=5.4)
        PosadkaStory::UploadProp(FirstDeck,1,PosadkaStory::FirstDeck::BuildMoving(T+Debut.KeyWait(),Debut.Delay()),false);
    const auto Frame=bEncore ? PosadkaEncore::Camera(T):PosadkaFirst::Camera(T,Debut.KeyWait());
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

void APosadkaMode::StopRecording(bool bReturnToRoad)
{
    // Camera ownership can change independently, including during Backspace.
    const bool bLit=FirstCut>=0;
    if (IsValid(FirstEye))
    {
        if (bReturnToRoad && IsValid(Driver) && Driver->GetViewTarget()==FirstEye && IsValid(Car))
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
    if (bReturnToRoad && bFirstPaused && IsValid(Car)) Car->SetActorTickEnabled(true);
    bFirstPaused=false;
    if (bReturnToRoad && bLit)
    {
        GarageAudio(-1);
        TimeOfDay();
    }
}
