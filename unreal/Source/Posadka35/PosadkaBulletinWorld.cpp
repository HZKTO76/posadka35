// №25–27. Общие камера, свет и возврат из кафе и ФАПа. Управляемая
// пешка остаётся на карте, камера и персонаж сцены живут до выхода.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaHero.h"
#include "PosadkaBulletinStage.h"
#include "PosadkaBulletinCafe.h"
#include "PosadkaShiftStage.h"
#include "PosadkaShiftProps.h"
#include "PosadkaBillStage.h"
#include "PosadkaBillRoom.h"
#include "PosadkaBillCart.h"
#include "PosadkaBillGate.h"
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
    const bool bShift=Duty.Active(),bBill=BillRun.Active();
    auto* World=GetWorld();
    if (!World || !CanEnterBulletin() || int(Broadcast.Active())+int(bShift)+int(bBill)!=1 || BulletinRoom || BulletinEye) return false;
    BulletinReturn=Driver->GetViewTarget();
    BulletinCar=Car;
    BulletinRoom=World->SpawnActor<AActor>();
    if (!IsValid(BulletinRoom)) return false;
    auto* Root=NewObject<USceneComponent>(BulletinRoom);
    BulletinRoom->SetRootComponent(Root);
    Root->SetWorldLocation(FVector(0.,0.,-18000.));
    Root->RegisterComponent();
    if (!Root->IsRegistered()) return false;

    BulletinParts.Add(PosadkaStory::MakeProp(Root,bBill ? PosadkaBill::Props::Room():S::Cafe::Room(),nullptr));
    if (bBill)
    {
        BulletinParts.Add(PosadkaStory::MakeProp(Root,PosadkaBill::Props::Cart(),nullptr));
        BulletinParts.Add(PosadkaStory::MakeProp(Root,PosadkaBill::Props::Bag(),nullptr));
        const auto Grille=PosadkaBill::Props::PanelMesh();
        for (int I=0;I<3;++I) BulletinParts.Add(PosadkaStory::MakeProp(Root,Grille,nullptr));
    }
    else if (bShift)
    {
        for (int I=0;I<3;++I)
            BulletinParts.Add(PosadkaStory::MakeProp(Root,PosadkaShift::Props::Ticket(34+I),nullptr));
        BulletinParts.Add(PosadkaStory::MakeProp(Root,PosadkaShift::Props::Glass(),nullptr));
    }
    else BulletinParts.Add(PosadkaStory::MakeProp(Root,S::Cafe::Remote(),nullptr));
    for (auto* Part:BulletinParts) if (!IsValid(Part) || !Part->IsRegistered()) return false;
    BulletinParts[0]->SetVisibility(true);
    if (!bShift && !bBill)
    {
        BulletinParts[1]->SetRelativeLocation(FVector(S::Pad.X,S::Pad.Y,S::Pad.Z));
        BulletinParts[1]->SetVisibility(true);
    }

    static_assert(std::size(S::Lamps)==std::size(PosadkaBill::Lamps));
    const auto& Fixtures=bBill ? PosadkaBill::Lamps:S::Lamps;
    for (const auto& L:Fixtures)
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
    const auto Mark=bBill ? PosadkaBill::Actor(BillRun):bShift ? PosadkaShift::Partner:S::Partner;
    BulletinFriend->SetRelativeLocationAndRotation(FVector(Mark.X,Mark.Y,Mark.Z),FRotator(0.,Mark.Yaw,0.));
    BulletinFriend->SetVisibility(true,true);

    BulletinEye=World->SpawnActor<ACameraActor>();
    if (!IsValid(BulletinEye)) return false;
    auto* Lens=BulletinEye->GetCameraComponent();
    if (!IsValid(Lens) || !Lens->IsRegistered()) return false;
    Lens->bConstrainAspectRatio=true;
    Lens->SetAspectRatio(2.39f);
    Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    bBulletinPaused=Car->IsActorTickEnabled();
    if (bBulletinPaused) Car->SetActorTickEnabled(false);
    if (!bShift && !bBill) LoadBulletinFrames();
    return UpdateBulletin();
}

bool APosadkaMode::UpdateBulletin()
{
    namespace S=PosadkaBulletin;
    const bool bShift=Duty.Active(),bBill=BillRun.Active();
    if (int(Broadcast.Active())+int(bShift)+int(bBill)!=1 || !IsValid(BulletinRoom) || !IsValid(BulletinEye) || !IsValid(Driver) ||
        !IsValid(Car) || Car!=BulletinCar.Get() || !BulletinReturn.IsValid() || Driver->GetPawn()!=BulletinReturn.Get() ||
        (BulletinCut>=0 && Driver->GetViewTarget()!=BulletinEye) ||
        !IsValid(BulletinFriend) || !BulletinFriend->IsRegistered() || !BulletinFriend->HasRole(true) ||
        BulletinParts.Num()!=(bBill ? 6:bShift ? 5:2) || BulletinLights.Num()!=int(std::size(S::Lamps))) return false;
    const auto* Root=BulletinRoom->GetRootComponent();
    if (!IsValid(Root) || !Root->IsRegistered()) return false;
    for (auto* Part:BulletinParts) if (!IsValid(Part) || !Part->IsRegistered()) return false;
    auto* Lens=BulletinEye->GetCameraComponent();
    if (!IsValid(Lens) || !Lens->IsRegistered()) return false;
    for (int I=0;I<BulletinLights.Num();++I)
    {
        auto* Light=BulletinLights[I];
        if (!IsValid(Light) || !Light->IsRegistered()) return false;
        Light->SetIntensity(bBill ? PosadkaBill::Output(BillRun,I):bShift ? PosadkaShift::Output(Duty,I):S::Output(Broadcast,I));
    }
    if (bBill)
    {
        for (int I=0;I<5;++I)
        {
            const auto At=PosadkaBill::Prop(BillRun,I);
            BulletinParts[I+1]->SetRelativeLocation(FVector(At.X,At.Y,At.Z));
            BulletinParts[I+1]->SetVisibility(true);
        }
        const auto Mark=PosadkaBill::Actor(BillRun);
        BulletinFriend->SetRelativeLocationAndRotation(FVector(Mark.X,Mark.Y,Mark.Z),FRotator(0.,Mark.Yaw,0.));
        BulletinFriend->BillTake(BillRun);
    }
    else if (bShift)
    {
        for (int I=0;I<4;++I)
        {
            auto* Part=BulletinParts[I+1];
            const auto At=PosadkaShift::Placement(Duty,I);
            Part->SetRelativeLocationAndRotation(FVector(At.P.X,At.P.Y,At.P.Z),FRotator(At.Pitch,At.Yaw,0.));
            Part->SetVisibility(At.Visible);
        }
        BulletinFriend->ShiftTake(Duty);
    }
    else BulletinFriend->BulletinTake(Broadcast);
    const auto Frame=bBill ? PosadkaBill::Camera(BillRun):bShift ? PosadkaShift::Camera(Duty):S::Camera(Broadcast);
    const auto Origin=BulletinRoom->GetActorLocation();
    const FVector Eye=Origin+FVector(Frame.Eye.X,Frame.Eye.Y,Frame.Eye.Z);
    const FVector Target=Origin+FVector(Frame.Target.X,Frame.Target.Y,Frame.Target.Z);
    // R может вернуть движущуюся камеру к началу того же вступительного плана.
    const bool FirstFrame=bBill ? BillRun.Now==PosadkaBill::Phase::Entry && BillRun.T==0.:
        bShift ? Duty.Now==PosadkaShift::Phase::Greeting && Duty.T==0.:
                 Broadcast.Now==S::Phase::Lead && Broadcast.T==0.;
    const bool Retake=FirstFrame && (BulletinEye->GetActorLocation()-Eye).SizeSquared()>1.e-8;
    BulletinEye->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
    Lens->SetFieldOfView(float(Frame.Fov));
    if (BulletinCut<0)
    {
        Driver->SetViewTarget(BulletinEye);
        if (Driver->GetViewTarget()!=BulletinEye) return false;
    }
    if ((Retake || BulletinCut!=Frame.Cut) && Driver->PlayerCameraManager)
        Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    BulletinCut=Frame.Cut;
    return true;
}

void APosadkaMode::StopBulletin(bool bResume)
{
    StopBulletinSound();
    StopShiftSound();
    StopBillSound();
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
    Duty={};
    BillRun={};
}
