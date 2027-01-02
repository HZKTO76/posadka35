// Проверяем твёрдую опору и свободное место у двери до передачи управления.
#include "PosadkaWalker.h"

#include "PosadkaCabin.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaSillSeat.h"
#include "PosadkaDelivery.h"
#include "PosadkaMode.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#endif

namespace PosadkaWalk
{
constexpr float Radius = 33.f;
constexpr float HalfHeight = 89.f;
constexpr double MaxExitSpeed = 30.; // см/с, включая боковое скольжение и падение

// Азимут корпуса определяет фактическое движение. При остановке и при прыжке
// на месте мышь может обойти персонажа, не вращая его вслед за камерой.
static double BodyYaw(double Current, const FVector& Velocity, float Dt)
{
    if (Velocity.SizeSquared2D() < 25.) return Current;
    const double Delta = FRotator::NormalizeAxis(Velocity.Rotation().Yaw - Current);
    const double Limit = 420. * Dt;
    return Current + FMath::Clamp(Delta*(1.-FMath::Exp(-12.*Dt)), -Limit, Limit);
}

// К препятствию подходим без задержки, после освобождения места отводим
// камеру назад плавно. При любом FPS остаёмся перед точкой контакта.
static float CameraFraction(float Previous, float Clear, float Dt)
{
    return FMath::Min(Clear, 1.f - (1.f-Previous)*FMath::Exp(-8.f*Dt));
}

// Расстояние до края кузова. Через пол, с крыши и из соседнего здания сесть нельзя.
static bool WithinReach(double X, double Y, double Z, int Model=0)
{
    const auto& Parked=PosadkaLineup::Layout(Model).Parked;
    const double DX = FMath::Max(0., FMath::Abs(X) - Parked.X);
    const double DY = FMath::Max(0., FMath::Abs(Y) - Parked.Y);
    return FMath::Abs(Z - HalfHeight) < 60. && DX*DX + DY*DY <= 130.*130.;
}

static bool FindExit(const APosadkaCar& Car, const FRotator& Facing, FVector& Out,bool bRightFirst=false,
                     const FVector* Reserved=nullptr)
{
    UWorld* World = Car.GetWorld();
    const FVector Origin = Car.GetActorLocation();
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaExit), false, &Car);
    const FCollisionShape Capsule = FCollisionShape::MakeCapsule(Radius, HalfHeight);
    const auto& Cabin=PosadkaLineup::Layout(Car.VersionIndex());
    const double Door=Cabin.Driver.X+38., Side=(Cabin.Parked.Y+66.)*(bRightFirst ? -1. : 1.);
    // Стояночный бокс появится после выхода. На косогоре он наклонён вместе с
    // автомобилем, поэтому учитываем проекцию вертикальной капсулы на его ось Y.
    const FTransform Pose=Car.GetActorTransform();
    const double Span=Radius+(HalfHeight-Radius)*FMath::Abs(Pose.InverseTransformVectorNoScale(FVector::UpVector).Y);
    // Водительская дверь слева. Когда она заблокирована, проверяем правую и задние.
    for (const double X : {Door, Door-99., Door+78.})
    {
        for (const double Y : {-Side, Side})
        {
            const FVector Base = Origin + Facing.RotateVector(FVector(X,Y,0));
            FHitResult Hit;
            if (!World->SweepSingleByChannel(Hit, Base + FVector(0,0,155), Base + FVector(0,0,30),
                    FQuat::Identity, ECC_Pawn, Capsule, Params)) continue;
            if (Hit.bStartPenetrating || Hit.ImpactNormal.Z < .75 ||
                FMath::Abs(Hit.Location.Z - Base.Z - HalfHeight) > 40.) continue;
            const FVector Candidate = Hit.Location + FVector(0,0,2);
            // The driver has not spawned during the door preview. Reserve
            // the same footprint that the second search sees after Leave.
            if (Reserved && FMath::Square(Candidate.X-Reserved->X)+FMath::Square(Candidate.Y-Reserved->Y)
                < FMath::Square(2.*Radius)) continue;
            const FVector Local=Pose.InverseTransformPosition(Candidate);
            if (FMath::Abs(Local.Y)<=Cabin.Parked.Y+Span ||
                !WithinReach(Local.X,Local.Y,Local.Z,Car.VersionIndex())) continue;
            if (World->OverlapBlockingTestByChannel(Candidate, FQuat::Identity, ECC_Pawn, Capsule, Params)) continue;
            // Не телепортируемся за ограду, даже если снаружи капсула помещается.
            const FVector From = Origin + FVector(0,0,HalfHeight);
            if (World->SweepTestByChannel(From, Candidate, FQuat::Identity, ECC_Pawn,
                                         FCollisionShape::MakeSphere(Radius), Params)) continue;
            Out = Candidate;
            return true;
        }
    }
    return false;
}
}

APosadkaWalker::APosadkaWalker()
{
    PrimaryActorTick.bCanEverTick = true;
    bUseControllerRotationYaw = true;
    GetCapsuleComponent()->InitCapsuleSize(PosadkaWalk::Radius, PosadkaWalk::HalfHeight);
    BaseEyeHeight = 76.f;
    Eyes = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Eyes->SetupAttachment(GetCapsuleComponent());
    Eyes->SetRelativeLocation(FVector(0,0,BaseEyeHeight));
    Eyes->bUsePawnControlRotation = true;
    Eyes->SetFieldOfView(86.f);
    Hero = CreateDefaultSubobject<UPosadkaHero>(TEXT("Hero"));
    Hero->SetupAttachment(GetCapsuleComponent());
    Hero->SetRelativeLocation(FVector(0,0,-PosadkaWalk::HalfHeight));
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->MaxWalkSpeed = 200.f;
    Movement->MaxAcceleration = 1350.f;
    Movement->BrakingDecelerationWalking = 1150.f;
    Movement->JumpZVelocity = 335.f;
    Movement->AirControl = .24f;
    Movement->MaxStepHeight = 36.f;
}

void APosadkaWalker::BeginPlay()
{
    Super::BeginPlay();
    // В BeginPlay компонента создаются дочерние меши, скрываем всю иерархию.
    Hero->SetVisibility(false, true);
}

bool APosadkaWalker::HasHero() const
{
    return IsValid(Hero) && Hero->Ready();
}

bool APosadkaWalker::ToggleView()
{
    if (!bThirdPerson && !HasHero()) return false;
    bThirdPerson = !bThirdPerson;
    bUseControllerRotationYaw = !bThirdPerson;
    Hero->SetVisibility(bThirdPerson, true);
    ZoomTarget = Zoom = 0.f;
    ArmFraction = 1.f;
    return true;
}

void APosadkaWalker::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime, OutResult);
    if (WestCamera(OutResult) || WardCamera(OutResult) || YardCamera(OutResult) || RiverCamera(OutResult) || DitchCamera(OutResult) || MomentCamera(OutResult)) return;
    if (bMomentVisible)
    {
        Hero->SetVisibility(bThirdPerson,true);
        bMomentVisible=false;
    }
    if (!bThirdPerson)
    {
        // Local camera only. Preserve the player's aim across the cut.
        OutResult.Location.Z-=4.0*DoorDip;
        OutResult.Rotation.Pitch-=7.0*DoorDip;
        return;
    }
    if (CabinFov>0.f)
    {
        Hero->ShowForShot();
        OutResult.Location=CabinEye;
        OutResult.Rotation=CabinAngle;
        OutResult.FOV=CabinFov;
        return;
    }
    const FRotator View = GetControlRotation();
    // При приближении смещаем оптическую ось с плеча к лицу, сужаем угол
    // и оставляем запас для дыхания и поворота головы в анимации.
    const double Near = Zoom;
    const FVector Pivot = GetActorLocation() + FVector(0,0,134.+28.*Near-PosadkaWalk::HalfHeight)
                          + GetActorForwardVector()*(7.*Near);
    const FVector Offset = View.RotateVector(FVector(-285.+189.*Near, 38.*(1.-Near), 0));
    FHitResult Hit;
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaShoulder), false, this);
    const bool bBlocked = GetWorld()->SweepSingleByChannel(Hit, Pivot, Pivot+Offset,
        FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(17.f), Params);
    ArmFraction = PosadkaWalk::CameraFraction(ArmFraction, bBlocked ? Hit.Time : 1.f, DeltaTime);
    OutResult.Location = Pivot + Offset*ArmFraction;
    OutResult.Rotation = View;
    OutResult.FOV = 75.f - 33.f*Zoom;

    // В тесном углу камера может оказаться внутри куртки. Разные пороги
    // скрытия и возврата исключают мигание у самой границы.
    const bool bShow = Offset.Size()*ArmFraction > (Hero->IsVisible() ? 45. : 56.);
    // Камера может освободиться после Advance скрытого героя. Сначала
    // загружаем текущую позу, иначе на один кадр вернётся прерванный жест.
    if (bShow) Hero->ShowForShot();
    else if (Hero->IsVisible()) Hero->SetVisibility(false,true);
}

bool APosadkaWalker::PlanExit(APosadkaCar* Car,bool Passenger,FVector& Location,const FVector* Reserved)
{
    return IsValid(Car) && PosadkaWalk::FindExit(*Car,FRotator(0,Car->GetActorRotation().Yaw,0),Location,Passenger,Reserved);
}

APosadkaWalker* APosadkaWalker::Leave(APosadkaCar* Car, APlayerController* PC, APosadkaWalker** Passenger,bool bUtug)
{
    if (Passenger && *Passenger) return nullptr;
    if (!IsValid(Car) || !IsValid(PC) || PC->GetPawn() != Car || !PC->HasAuthority() ||
        Car->IsParked() || Car->GetVelocity().SizeSquared() > FMath::Square(PosadkaWalk::MaxExitSpeed) ||
        Car->GetActorUpVector().Z < .85) return nullptr;

    const FRotator Facing(0, Car->GetActorRotation().Yaw, 0);
    FVector Location;
    if (!PosadkaWalk::FindExit(*Car, Facing, Location)) return nullptr;
    FActorSpawnParameters Spawn;
    Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
    APosadkaWalker* Walker = Car->GetWorld()->SpawnActor<APosadkaWalker>(Location, Facing, Spawn);
    if (!Walker) return nullptr;
    if ((Passenger || bUtug) && !Walker->Hero->SetPartner(bUtug))
    {
        Walker->Destroy();
        return nullptr;
    }

    // Первый уже занимает капсулу. Повторный поиск учитывает её, ограды
    // и свободную опору с пассажирской стороны. В тесном дворе выходим по одному.
    APosadkaWalker* Other=nullptr;
    if (Passenger && Walker->HasHero() && PosadkaWalk::FindExit(*Car,Facing,Location,true))
    {
        Other=Car->GetWorld()->SpawnActor<APosadkaWalker>(Location,Facing,Spawn);
        if (Other)
        {
            if (!Other->Hero->SetPartner(!bUtug)) { Other->Destroy(); Other=nullptr; }
            else
            {
                Other->bWaiting=true;
                Other->Watch(Walker);
                Other->Hero->SetVisibility(true,true);
            }
        }
    }

    // На стоянке кузов блокирует персонажа и орбитальную камеру.
    UBoxComponent* Box = NewObject<UBoxComponent>(Car);
    Walker->ParkedCollision = Box;
    Box->SetupAttachment(Car->GetRootComponent());
    const auto& Parked=PosadkaLineup::Layout(Car->VersionIndex()).Parked;
    Box->InitBoxExtent(FVector(Parked.X,Parked.Y,Parked.Z));
    Box->SetRelativeLocation(FVector(0,0,Parked.Z));
    Box->CanCharacterStepUpOn=ECB_No;
    Box->SetCanEverAffectNavigation(false);
    Box->SetGenerateOverlapEvents(false);
    Box->SetCollisionObjectType(ECC_WorldDynamic);
    Box->SetCollisionResponseToAllChannels(ECR_Ignore);
    Box->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Box->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Box->RegisterComponent();

    const FRotator OldView=PC->GetControlRotation();
    AActor* const OldTarget=PC->GetViewTarget();
    Car->SetParked(true,true);
    PC->Possess(Walker);
    if (PC->GetPawn() != Walker)
    {
        if (Other) Other->Destroy();
        Walker->Destroy();
        Car->SetParked(false,true);
        if (PC->GetPawn() != Car) PC->Possess(Car);
        PC->SetControlRotation(OldView);
        if (IsValid(OldTarget)) PC->SetViewTarget(OldTarget);
        return nullptr;
    }
    PC->SetControlRotation(Facing);
    PC->SetViewTarget(Walker);
    if (Passenger) *Passenger=Other;
    return Walker;
}

bool APosadkaWalker::HoldsCar(const APosadkaCar* Car) const
{
    return IsValid(ParkedCollision) && ParkedCollision->GetOwner()==Car;
}

// Обе капсулы уже существуют в мире. Для передачи ключа на улице
// требуется опора и покой, но подходить к двери нужно только для посадки.
bool APosadkaWalker::CanHandOver(const APosadkaWalker* Other,const APlayerController* PC) const
{
    return IsValid(PC) && PC->HasAuthority() && PC->GetPawn()==this && PC->GetViewTarget()==this &&
        !bWaiting && IsValid(Other) && Other!=this && !Other->GetController() && Other->bWaiting &&
        IsValid(ParkedCollision) && !Other->ParkedCollision && HasHero() && Other->HasHero() &&
        GetVelocity().SizeSquared()<FMath::Square(100./3.6) &&
        Other->GetVelocity().SizeSquared()<FMath::Square(100./3.6) &&
        FVector::DistSquared(GetActorLocation(),Other->GetActorLocation())<=3000.*3000. &&
        Supported() && Other->Supported();
}

bool APosadkaWalker::HandOver(APosadkaWalker* Other,APlayerController* PC)
{
    if (!CanHandOver(Other,PC)) return false;
    const FRotator OldView=PC->GetControlRotation();
    // От плеча сохраняем азимут обзора. От первого лица смотрим туда,
    // куда повёрнут новый герой, не разворачивая его тело на месте.
    const FRotator Heading(OldView.Pitch,bThirdPerson ? OldView.Yaw : Other->GetActorRotation().Yaw,0);
    PC->Possess(Other);
    if (PC->GetPawn()!=Other)
    {
        if (PC->GetPawn()!=this) PC->Possess(this);
        PC->SetControlRotation(OldView);
        PC->SetViewTarget(this);
        return false;
    }
    StopJumping();
    ConsumeMovementInputVector();
    GetCharacterMovement()->StopMovementImmediately();
    Other->ConsumeMovementInputVector();
    Other->GetCharacterMovement()->StopMovementImmediately();
    Other->GetCharacterMovement()->bRunPhysicsWithNoController=false;
    Other->ParkedCollision=ParkedCollision;
    ParkedCollision=nullptr;
    bWaiting=true;
    Other->bWaiting=false;
    Watch(Other);
    Other->Watch(nullptr);
    // При передаче от первого лица у бывшего ведущего сетка была скрыта.
    Hero->ShowForShot();
    if (Other->bThirdPerson!=bThirdPerson) Other->ToggleView();
    Other->Zoom=Zoom;
    Other->ZoomTarget=ZoomTarget;
    Other->ArmFraction=ArmFraction;
    Other->Hero->SetVisibility(bThirdPerson,true);
    PC->SetControlRotation(Heading);
    PC->SetViewTarget(Other);
    return true;
}

bool APosadkaWalker::Supported() const
{
    // У ожидающего нет контроллера, а в кадре выхода Movement ещё не
    // обновил контакт. В обоих случаях проверяем реальную опору у ног.
    if (!bWaiting && !bFreshExit) return GetCharacterMovement()->IsMovingOnGround();
    FHitResult Floor;
    FCollisionQueryParams Support(SCENE_QUERY_STAT(PosadkaCompanionFloor),false,this);
    if (IsValid(ParkedCollision)) Support.AddIgnoredActor(ParkedCollision->GetOwner());
    const FVector Start=GetActorLocation();
    const FVector End=Start-FVector(0,0,PosadkaWalk::HalfHeight+8.);
    return GetWorld()->LineTraceSingleByChannel(Floor,Start,End,ECC_Pawn,Support) &&
        !Floor.bStartPenetrating && Floor.ImpactNormal.Z>=.75 &&
        Start.Z-Floor.ImpactPoint.Z>=PosadkaWalk::HalfHeight-12.;
}

bool APosadkaWalker::ReadyToBoard(const APosadkaCar* Car) const
{
    return GetVelocity().SizeSquared()<FMath::Square(100./3.6) &&
        !GetCharacterMovement()->IsFalling() && CanReturn(Car);
}

bool APosadkaWalker::CanReturn(const APosadkaCar* Car) const
{
    if (!IsValid(Car) || !Car->IsParked() || !Supported()) return false;
    const FVector Local = Car->GetActorTransform().InverseTransformPosition(GetActorLocation());
    if (!PosadkaWalk::WithinReach(Local.X, Local.Y, Local.Z, Car->VersionIndex())) return false;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaEnter), false, this);
    Params.AddIgnoredActor(Car);
    return !GetWorld()->SweepTestByChannel(GetActorLocation(),Car->GetActorLocation()+FVector(0,0,PosadkaWalk::HalfHeight),
        FQuat::Identity,ECC_Pawn,FCollisionShape::MakeSphere(PosadkaWalk::Radius),Params);
}

bool APosadkaWalker::Return(APosadkaCar* Car, APlayerController* PC, bool bForce)
{
    if (!IsValid(PC) || !IsValid(Car) || PC->GetPawn() != this || !PC->HasAuthority() ||
        !HoldsCar(Car) || (!bForce && !ReadyToBoard(Car)))
        return false;
    const FRotator OldView=PC->GetControlRotation();
    PC->Possess(Car);
    if (PC->GetPawn() != Car)
    {
        if (PC->GetPawn() != this) PC->Possess(this);
        PC->SetControlRotation(OldView);
        PC->SetViewTarget(this);
        return false;
    }
    if (bThirdPerson) ToggleView();
    Car->SetParked(false,!bForce);
    PC->SetControlRotation(FRotator(0,Car->GetActorRotation().Yaw,0));
    PC->SetViewTarget(Car);
    Destroy();
    return true;
}

void APosadkaWalker::EndPlay(const EEndPlayReason::Type Reason)
{
    if (IsValid(ParkedCollision)) ParkedCollision->DestroyComponent();
    ParkedCollision = nullptr;
    Super::EndPlay(Reason);
}

void APosadkaWalker::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    CabinFov=0.f;
    bFreshExit=false;
    const auto* LiveMode=GetWorld()->GetAuthGameMode<APosadkaMode>();
    if (LiveMode && LiveMode->bChapters && LiveMode->Walker==this && (LiveMode->Motel.Active() || LiveMode->Broadcast.Active() || LiveMode->Duty.Active() || LiveMode->BillRun.Active())) return;
    if (ActWest(LiveMode) || ActWard(LiveMode)) return;
    // Sample each actor independently. They can stand on opposite sides,
    // or both on one side if a fence blocked the passenger exit.
    FVector DoorPoint=GetActorLocation(),Inward=FVector::ZeroVector;
    PosadkaSill::Frame Crossing;
    bool AtPanel=false;
    float Progress=0.f;
    if (LiveMode && LiveMode->Boarding.Acting() && IsValid(LiveMode->Car) &&
        (LiveMode->Walker==this || LiveMode->Companion==this))
    {
        const auto* Vehicle=LiveMode->Car;
        const auto Frame=Vehicle->VersionIndex()==PosadkaLineup::Torp ?
            Vehicle->Body->GetComponentTransform():Vehicle->GetActorTransform();
        const FVector Here=Frame.InverseTransformPosition(GetActorLocation());
        const auto Mark=PosadkaDoorway::Locate(Vehicle->VersionIndex(),Here.X,Here.Y);
        DoorPoint=LiveMode->DoorHandle(Mark,Inward);
        AtPanel=LiveMode->FixedDoor(Mark);
        Progress=LiveMode->Boarding.Progress();
        if (LiveMode->Boarding.Through)
        {
            const auto& Root=Hero->GetComponentTransform();
            const auto Vector=[&](FVector V)
            {
                const auto L=Root.InverseTransformVectorNoScale(Frame.TransformVectorNoScale(V));
                return PosadkaRig::Vec{-float(L.Y),float(L.Z),float(L.X)};
            };
            const auto P=Root.InverseTransformPosition(Frame.GetLocation());
            Crossing={float(LiveMode->Boarding.Across()),this==LiveMode->Companion,
                {-.01f*float(P.Y),.01f*float(P.Z),.01f*float(P.X)},
                {Vector(FVector(0,-1,0)),Vector(FVector(0,0,1)),Vector(FVector(1,0,0))},Vehicle->ParkedSteer()};
            // Latch the camera with the pose sampled by this walker. Mode
            // can tick on the other side of the cut before CalcCamera.
            const float T=Crossing.Time-float(PosadkaDoorway::Action::Interior);
            if (T>=0.f && !Crossing.Passenger && bThirdPerson)
            {
                const auto Shot=PosadkaSill::CabinShot::At(T,Crossing.Steer);
                CabinEye=Frame.TransformPosition(FVector(Shot.Eye.X,Shot.Eye.Y,Shot.Eye.Z));
                const auto Target=Frame.TransformPosition(FVector(Shot.Aim.X,Shot.Aim.Y,Shot.Aim.Z));
                CabinAngle=(Target-CabinEye).Rotation();
                CabinFov=Shot.Fov;
            }
        }
    }
    DoorDip=Hero->DoorMotion(Progress,DoorPoint,AtPanel,DeltaSeconds,Inward,Crossing);
    const bool Speaking=LiveMode && LiveMode->bStory && LiveMode->StreetTalk.Words();
    Hero->Converse(Speaking ? PosadkaFace::Passing(LiveMode->Story,
        bWaiting ? LiveMode->Story.Partner():LiveMode->Story.Lead,LiveMode->StreetTalk):PosadkaFace::Cue{});
    const auto* MotionComponent=GetCharacterMovement();
    const float Gap=MotionComponent->IsMovingOnGround() && MotionComponent->CurrentFloor.IsWalkableFloor()
        ? MotionComponent->CurrentFloor.GetDistanceToFloor() : 0.f;
    if (bWaiting)
    {
        GuideCompanion(DeltaSeconds,Partner.Get());
        const FVector VelocityNow=GetVelocity();
        const double Heading=GetActorRotation().Yaw;
        const double Facing=PosadkaWalk::BodyYaw(Heading,VelocityNow,DeltaSeconds);
        if (Heading!=Facing) SetActorRotation(FRotator(0,Facing,0));
        FVector Focus=FVector::ZeroVector;
        if (auto* Target=Partner.Get())
        {
            const FVector Here=GetActorLocation(),There=Target->GetActorLocation();
            if (FVector::DistSquared(Here,There)<600.*600.)
            {
                const FVector Eye(0,0,73);
                FCollisionQueryParams Sight(SCENE_QUERY_STAT(PosadkaPartnerSight),false,this);
                Sight.AddIgnoredActor(Target);
                if (!GetWorld()->LineTraceTestByChannel(Here+Eye,There+Eye,ECC_Visibility,Sight))
                    Focus=GetActorTransform().InverseTransformVectorNoScale(There-Here);
            }
        }
        Hero->Advance(DeltaSeconds,float(VelocityNow.Z),
            MotionComponent->IsFalling(),Focus,Gap);
        return;
    }
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC || !PC->IsLocalController()) return;
    const bool Pull=LiveMode && LiveMode->bChapters && LiveMode->Walker==this && LiveMode->Ditch.Pull;
    if (!Pull && PC->WasInputKeyJustPressed(EKeys::V)) ToggleView();
    bUseControllerRotationYaw=!Pull && !bThirdPerson;
    if (Pull)
    {
        const auto Site=PosadkaDitch::NearClub(LiveMode->Chapters.Book.First(3));
        const FVector From=GetActorLocation();
        const FVector Step=FVector(100.*Site.DoorX(),100.*Site.DoorY(),From.Z)-From;
        AddActorWorldOffset(Step*Site.StepFraction(.01*Step.Size(),DeltaSeconds),true);
        const double Door=FMath::RadiansToDegrees(Site.Yaw)-90.;
        SetActorRotation(FRotator(0,FMath::FixedTurn(GetActorRotation().Yaw,Door,480.*double(DeltaSeconds)),0));
    }
    if (bThirdPerson)
    {
        float Steps = PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
        if (FMath::IsNearlyZero(Steps))
            Steps = float(PC->WasInputKeyJustPressed(EKeys::MouseScrollUp))
                  - float(PC->WasInputKeyJustPressed(EKeys::MouseScrollDown));
        ZoomTarget = FMath::Clamp(ZoomTarget + .125f*Steps, 0.f, 1.f);
        Zoom += (ZoomTarget-Zoom)*(1.f-FMath::Exp(-10.f*DeltaSeconds));
        const FVector V = GetVelocity();
        const double Yaw = GetActorRotation().Yaw;
        const double Turned = Pull ? Yaw:PosadkaWalk::BodyYaw(Yaw, V, DeltaSeconds);
        if (Turned != Yaw) SetActorRotation(FRotator(0,Turned,0));
    }
    // Не замораживаем фазу походки скрытого героя в виде от первого лица.
    const FVector Motion=GetVelocity();
    Hero->Advance(DeltaSeconds,float(Motion.Z),MotionComponent->IsFalling(),FVector::ZeroVector,Gap,
        Pull ? float(LiveMode->Ditch.T):-1.f,Pull && LiveMode->Ditch.Hit);
    float DX = 0, DY = 0;
    PC->GetInputMouseDelta(DX, DY);
    FRotator View = PC->GetControlRotation();
    const double Sensitivity = .14 - .07*Zoom;
    View.Yaw += DX * Sensitivity;
    View.Pitch = FMath::Clamp(FRotator::NormalizeAxis(View.Pitch) - DY*Sensitivity,
                              bThirdPerson ? -70. : -83., bThirdPerson ? 48. : 83.);
    View.Roll = 0;
    PC->SetControlRotation(View);
    const auto Down = [PC](const FKey& Key) { return PC->IsInputKeyDown(Key); };
    const FVector Axis(int(Down(EKeys::W))-int(Down(EKeys::S)), int(Down(EKeys::D))-int(Down(EKeys::A)), 0);
    GetCharacterMovement()->MaxWalkSpeed = Down(EKeys::LeftShift) || Down(EKeys::RightShift) ? 550.f : 200.f;
    AddMovementInput(FRotator(0,View.Yaw,0).RotateVector(Axis.GetSafeNormal()));
    if (PC->WasInputKeyJustPressed(EKeys::SpaceBar)) Jump();
    if (!Down(EKeys::SpaceBar)) StopJumping();
}

#if WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPosadkaShoulderTest, "Posadka35.Walker.Shoulder",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPosadkaShoulderTest::RunTest(const FString& Parameters)
{
    using PosadkaWalk::BodyYaw;
    using PosadkaWalk::CameraFraction;
    TestTrue(TEXT("В покое корпус не вращается"), BodyYaw(34.,FVector::ZeroVector,.1f)==34.);
    TestTrue(TEXT("Прыжок на месте сохраняет направление"), BodyYaw(34.,FVector(0,0,230),.1f)==34.);
    TestTrue(TEXT("Короткая дуга через 180 градусов"), BodyYaw(179.,FVector(-100,-2,0),.01f)>179.);
    const double First = BodyYaw(0.,FVector(0,200,0),.01f);
    TestTrue(TEXT("Вместо скачка ограниченный поворот"), First>0. && First<=4.21);
    const float Hit = CameraFraction(1.f,.22f,.01f);
    TestTrue(TEXT("Камера останавливается перед стеной"), Hit<=.22f);
    const float Back = CameraFraction(Hit,1.f,.04f);
    TestTrue(TEXT("После стены плечо возвращается плавно"), Back>Hit && Back<1.f);
    const float Half = CameraFraction(Hit,1.f,.02f);
    TestTrue(TEXT("Возврат не зависит от FPS"), FMath::IsNearlyEqual(Back,CameraFraction(Half,1.f,.02f),1.e-5f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FPosadkaDoorTest, "Posadka35.Walker.DoorDistance",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FPosadkaDoorTest::RunTest(const FString& Parameters)
{
    using PosadkaWalk::WithinReach;
    TestTrue(TEXT("У водительской двери"), WithinReach(14,-155,91));
    TestTrue(TEXT("На бордюре у пассажирской двери"), WithinReach(14,155,108));
    TestTrue(TEXT("За багажником"), WithinReach(-298,0,91));
    TestFalse(TEXT("За пределами досягаемости"), WithinReach(0,240,91));
    TestFalse(TEXT("По диагонали от бампера"), WithinReach(311,186,91));
    TestFalse(TEXT("На крыше"), WithinReach(0,0,232));
    TestFalse(TEXT("Ниже машины"), WithinReach(0,0,-35));
    for (int I=0;I<PosadkaLineup::Count;++I)
    {
        const auto& Cabin=PosadkaLineup::Layout(I);
        for (double Side : {-1.,1.})
        {
            TestTrue(TEXT("Можно вернуться через любую дверь"),
                WithinReach(Cabin.Driver.X+38.,Side*(Cabin.Parked.Y+66.),91.,I));
            TestFalse(TEXT("Далеко от борта"),WithinReach(0,Side*(Cabin.Parked.Y+131.),91.,I));
        }
        TestFalse(TEXT("Над крышей"),WithinReach(0,0,Cabin.Parked.Z*2.+PosadkaWalk::HalfHeight,I));
    }
    return true;
}
#endif
