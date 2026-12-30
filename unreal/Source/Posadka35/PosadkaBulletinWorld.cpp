// №25. Площадка кафе работает только во время выпуска. Управляемая
// пешка остаётся на карте, камера и персонаж сцены живут до выхода.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaHero.h"
#include "PosadkaBulletinStage.h"
#include "PosadkaBulletinCafe.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

bool APosadkaMode::CanEnterBulletin() const
{
    if (!IsValid(Driver) || !IsValid(Car) || bMap || bGarage || !bChapters ||
        Pursuit.Stars || Car->TyreState().Overturned) return false;
    if (!Walker) return CanPassKey();
    return IsValid(Walker) && Driver->GetPawn()==Walker && Driver->GetViewTarget()==Walker &&
        Car->IsParked() && Walker->HasHero() && Walker->GetVelocity().SizeSquared()<100. &&
        Walker->GetCharacterMovement()->IsMovingOnGround();
}

bool APosadkaMode::StartBulletin()
{
    namespace S=PosadkaBulletin;
    auto* World=GetWorld();
    if (!World || !CanEnterBulletin() || !Broadcast.Active() || BulletinRoom || BulletinEye) return false;
    BulletinReturn=Driver->GetViewTarget();
    BulletinCar=Car;
    BulletinRoom=World->SpawnActor<AActor>();
    if (!IsValid(BulletinRoom)) return false;
    auto* Root=NewObject<USceneComponent>(BulletinRoom);
    BulletinRoom->SetRootComponent(Root);
    Root->SetWorldLocation(FVector(0.,0.,-18000.));
    Root->RegisterComponent();

    BulletinParts.Add(PosadkaStory::MakeProp(Root,S::Cafe::Room(),nullptr));
    BulletinParts.Add(PosadkaStory::MakeProp(Root,S::Cafe::Remote(),nullptr));
    for (auto* Part:BulletinParts)
    {
        if (!IsValid(Part)) return false;
        Part->SetVisibility(true);
    }
    BulletinParts[1]->SetRelativeLocation(FVector(S::Pad.X,S::Pad.Y,S::Pad.Z));

    for (const auto& L:S::Lamps)
    {
        auto* Light=NewObject<UPointLightComponent>(BulletinRoom);
        Light->SetupAttachment(Root);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetRelativeLocation(FVector(L.P.X,L.P.Y,L.P.Z));
        Light->SetSourceRadius(7.f);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetAttenuationRadius(L.Range);
        Light->SetLightColor(FLinearColor(L.R,L.G,L.B));
        Light->SetCastShadows(BulletinLights.Num()<2);
        Light->RegisterComponent();
        Light->SetVisibility(true);
        BulletinLights.Add(Light);
    }
    BulletinFriend=NewObject<UPosadkaHero>(BulletinRoom);
    BulletinFriend->SetupAttachment(Root);
    BulletinFriend->ForRecording(true,0);
    BulletinFriend->RegisterComponent();
    BulletinFriend->SetRelativeLocationAndRotation(FVector(S::Partner.X,S::Partner.Y,S::Partner.Z),
        FRotator(0.,S::Partner.Yaw,0.));
    BulletinFriend->SetVisibility(true,true);

    BulletinEye=World->SpawnActor<ACameraActor>();
    if (!IsValid(BulletinEye)) return false;
    auto* Lens=BulletinEye->GetCameraComponent();
    if (!IsValid(Lens)) return false;
    Lens->bConstrainAspectRatio=true;
    Lens->SetAspectRatio(2.39f);
    Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    bBulletinPaused=Car->IsActorTickEnabled();
    if (bBulletinPaused) Car->SetActorTickEnabled(false);
    LoadBulletinFrames();
    return UpdateBulletin();
}

bool APosadkaMode::UpdateBulletin()
{
    namespace S=PosadkaBulletin;
    if (!Broadcast.Active() || !IsValid(BulletinRoom) || !IsValid(BulletinEye) || !IsValid(Driver) ||
        !IsValid(Car) || Car!=BulletinCar.Get() || !BulletinReturn.IsValid() || Driver->GetPawn()!=BulletinReturn.Get() ||
        (BulletinCut>=0 && Driver->GetViewTarget()!=BulletinEye) ||
        !IsValid(BulletinFriend) || !BulletinFriend->HasRole(true) ||
        BulletinParts.Num()!=2 || !IsValid(BulletinParts[0]) || !IsValid(BulletinParts[1]) ||
        BulletinLights.Num()!=int(std::size(S::Lamps))) return false;
    auto* Lens=BulletinEye->GetCameraComponent();
    if (!IsValid(Lens)) return false;
    for (int I=0;I<BulletinLights.Num();++I)
    {
        auto* Light=BulletinLights[I];
        if (!IsValid(Light)) return false;
        Light->SetIntensity(S::Output(Broadcast,I));
    }
    BulletinFriend->BulletinTake(Broadcast);
    const auto Frame=S::Camera(Broadcast);
    const auto Origin=BulletinRoom->GetActorLocation();
    const FVector Eye=Origin+FVector(Frame.Eye.X,Frame.Eye.Y,Frame.Eye.Z);
    const FVector Target=Origin+FVector(Frame.Target.X,Frame.Target.Y,Frame.Target.Z);
    BulletinEye->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
    Lens->SetFieldOfView(float(Frame.Fov));
    if (BulletinCut<0)
    {
        Driver->SetViewTarget(BulletinEye);
        if (Driver->GetViewTarget()!=BulletinEye) return false;
    }
    if (BulletinCut!=Frame.Cut && Driver->PlayerCameraManager)
        Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    BulletinCut=Frame.Cut;
    return true;
}

void APosadkaMode::StopBulletin(bool bResume)
{
    StopBulletinSound();
    BulletinFrames.Reset();
    // При смене пешки вернуть вид её новому владельцу. Стороннюю камеру
    // не трогаем. Во время выгрузки мира ничего не запускаем заново.
    if (bResume && BulletinEye && IsValid(Driver) && Driver->GetViewTarget()==BulletinEye && IsValid(Driver->GetPawn()))
    {
        Driver->SetViewTarget(Driver->GetPawn());
        if (Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    if (IsValid(BulletinEye)) BulletinEye->Destroy();
    if (IsValid(BulletinRoom)) BulletinRoom->Destroy();
    if (bResume && bBulletinPaused && BulletinCar.IsValid()) BulletinCar.Get()->SetActorTickEnabled(true);
    BulletinCar=nullptr;
    bBulletinPaused=false;
    BulletinReturn=nullptr;
    BulletinEye=nullptr;
    BulletinRoom=nullptr;
    BulletinFriend=nullptr;
    BulletinParts.Reset();
    BulletinLights.Reset();
    BulletinCut=-1;
    Broadcast={};
}
