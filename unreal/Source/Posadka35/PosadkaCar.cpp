// Контакты колёс, столкновения и камера UE. В движке сантиметры, в PosadkaDynamics.h метры.
#include "PosadkaCar.h"
#include "PosadkaBrakePose.h"
#include "PosadkaTyreSeat.h"
#include "PosadkaDebrisWorld.h"
#include "PosadkaPanelClock.h"
#include "PosadkaCabin.h"
#include "PosadkaFleet.h"
#include "PosadkaFleetFit.h"
#include "PosadkaPair.h"
#include "PosadkaImpactHeight.h"
#include "PosadkaMode.h"
#include "PosadkaBeatPose.h"
#include "PosadkaBankYardFace.h"
#include "PosadkaEscapeFace.h"
#include "PosadkaLineFace.h"
#include "PosadkaCylinderFace.h"
#include "PosadkaCivilCar.h"
#include "PosadkaHero.h"
#include "PosadkaDelivery.h"

#include "Camera/CameraComponent.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Components/PrimitiveComponent.h"
#include "Components/AudioComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"

APosadkaCar::APosadkaCar()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PrePhysics;
    bUseControllerRotationYaw = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Chassis")));
    Body = CreateDefaultSubobject<USceneComponent>(TEXT("Body"));
    Body->SetupAttachment(GetRootComponent());
    // Опора сиденья из js/car.js. Сама поза опускает таз на 70 см.
    SteeringColumn=CreateDefaultSubobject<USceneComponent>(TEXT("SteeringColumn"));
    SteeringColumn->SetupAttachment(Body);
    Pilot=CreateDefaultSubobject<UPosadkaHero>(TEXT("Pilot"));
    Pilot->SetupAttachment(Body);
    Pilot->SetRelativeLocation(FVector(-24,-36,24.5));

    const FName Names[] = {TEXT("FL"), TEXT("FR"), TEXT("RL"), TEXT("RR")};
    for (int32 I = 0; I < 4; ++I)
    {
        Hubs[I] = CreateDefaultSubobject<USceneComponent>(FName(*FString::Printf(TEXT("Hub%d"), I)));
        Hubs[I]->SetupAttachment(GetRootComponent());
        Wheels[I] = CreateDefaultSubobject<USceneComponent>(Names[I]);
        Wheels[I]->SetupAttachment(GetRootComponent());
        // GameMode уточняет положения по ступицам загруженной модели до первого тика.
        Rest[I] = FVector(I < 2 ? 127.5 : -115.5, I % 2 ? 70.0 : -70.0, 28.08);
        Wheels[I]->SetRelativeLocation(Rest[I]);
    }

    MotorAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("MotorAudio"));
    MotorAudio->SetupAttachment(GetRootComponent());
    MotorAudio->bAutoActivate = false;
    MotorAudio->bAutoDestroy = false;
    MotorAudio->bAllowSpatialization = false;

    CameraArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraArm"));
    CameraArm->SetupAttachment(GetRootComponent());
    CameraArm->TargetArmLength = 520.0f;
    CameraArm->TargetOffset = FVector(0, 0, 123);
    CameraArm->SetRelativeRotation(FRotator(-11, 0, 0));
    CameraArm->bInheritPitch = false;
    CameraArm->bInheritRoll = false;
    CameraArm->bDoCollisionTest = true;
    CameraArm->ProbeSize = 14.0f;
    CameraArm->ProbeChannel = ECC_Visibility;
    CameraArm->CameraLagSpeed = 14.0f;
    CameraArm->CameraLagMaxDistance = 65.0f;
    CameraArm->CameraRotationLagSpeed = 8.5f;
    ChaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
    ChaseCamera->SetupAttachment(CameraArm, USpringArmComponent::SocketName);
    ChaseCamera->SetFieldOfView(73.0f);
}

bool APosadkaCar::LoadSuspension()
{
    TArray<uint8> Bytes;
    const FString Path=FPaths::ProjectContentDir() / TEXT("PosadkaData/runtime/stance.bin");
    return FFileHelper::LoadFileToArray(Bytes,*Path) &&
           ClearanceMap.Load({Bytes.GetData(),std::size_t(Bytes.Num())});
}

bool APosadkaCar::SetModel(int32 Index,int32 Version,bool bLocalWheels)
{
    // Баллон принадлежит «Сараю». У каждой машины свои остаточные деформации.
    if (!Bodies.Select(Index,Version)) return false;
    // У разных машин ревизии обломков могут совпасть.
    PosadkaDamage::RenderClips(this,ClipMesh,ClipRevision,nullptr);
    ClearTread();
    ClearWheelLinks();
    TyreSets[Variant]=Drive.Tyres;
    Variant=Version<0 ? Index : Version;
    bRackFitted=false;
    bImportedWheels=bLocalWheels;
    Drive.Tyres=TyreSets[Variant];
    ClearanceMap.Bent={};
    if (!VehicleIndex) SaraiTank=Drive.Tank;
    VehicleIndex=Index;
    Drive.Tank=Index ? 1. : SaraiTank;
    SetParked(true);
    Ride={};
    Drive.FrontToe=Drive.RearToe=0.;
    ImpactContacts={};
    for (int32 I=0; I<4; ++I)
    {
        Toe[I]=Spin[I]=Travel[I]=0.;
        SupportDrop[I]=-1.;
        Shift[I]=FVector::ZeroVector;
    }
    const auto& C=PosadkaLineup::Layout(Variant);
    Pilot->SetRelativeLocation(FVector(C.Driver.X,C.Driver.Y,C.Driver.Z));
    CameraArm->TargetArmLength=float(C.CameraArm);
    CameraArm->TargetOffset=FVector(0,0,C.CameraZ);
    ChaseCamera->SetFieldOfView(73.f);
    if (IsDamaged()) UploadDamage();
    return true;
}

PosadkaStance::ArchGuide APosadkaCar::ArchGuideFor(const PosadkaStyle::Catalog& Catalog,
                                                   const PosadkaStance::Setup& Settings) const
{
    return PosadkaStance::FleetFit{Variant,&ClearanceMap}.Guide(Settings,Catalog,Ride.Drop,Ride.Applied.Pitch());
}

void APosadkaCar::StepRide(const PosadkaStyle::Catalog& Catalog,const PosadkaStance::Setup& Wanted,
                            double Dt,int Turn,bool Snap,const PosadkaDrive::State* Road)
{
    if (VehicleIndex)
        Ride.Step(PosadkaStance::FleetFit{Variant,&ClearanceMap},Catalog,Wanted,Dt,Turn,Snap,Road);
    else Ride.Step(ClearanceMap,Catalog,Wanted,Dt,Turn,Snap,Road);
}

FVector APosadkaCar::WheelBase(int32 I) const
{
    return Rest[I]+FVector(0,Ride.Side(I),Ride.Lift[I]);
}

FQuat APosadkaCar::HubAngle(int32 I) const
{
    // Наклон ступицы задаём до выворота. Тормозной суппорт не вращается вместе с диском.
    return FQuat(FVector::UpVector,Toe[I]+Ride.Angle(I))*FQuat(FVector::ForwardVector,Ride.Camber(I));
}

// После MoveSwept и настройки подвески ступица уже не над прежним лучом.
// На уклоне проверяем конечную опору, в том числе до первого разрыва.
// Визуальная поправка не возвращается в подвеску или расчёт импульса.
double APosadkaCar::DrawRimStroke(int32 I,const FVector& Position,const FVector& Mount,const FQuat& Turn) const
{
    const double Held=Travel[I];
    if (Drive.Tyres.Overturned || Drive.Tyres.Angle!=0. || RimFloor[I].Z<=.60)
        return Held;
    const bool Bare=Drive.Tyres.Bare(I);
    const bool Landing=!ContactPatch[I];
    const bool Intact=!(Drive.Tyres.Mask&(1u<<I)) && !Drive.Tyres.Yielding(I) && !Bare;
    if (Intact)
    {
        // Ищем опору для целой шины только при заметном смещении
        // по склону. Не переносим высоту отремонтированного обода.
        if (SupportDrop[I]>=0. || (RimFloor[I].X==0. && RimFloor[I].Y==0.)) return Held;
    }
    else if (Landing)
    {
        if (Bare || SupportDrop[I]>=0. || Drive.Tyres.Carcass[I].Tear<=0. ||
            !PosadkaTyres::RimPlane::Active(Drive.Tyres,I)) return Held;
    }
    else if (!Bare && (SupportDrop[I]<0. || (RimFloor[I].X==0. && RimFloor[I].Y==0.))) return Held;
    const FQuat Tilt=RoadRotation().Quaternion();
    const FVector Base=Position+Tilt.RotateVector(FVector(Mount.X,Mount.Y,0.));
    // На стыке треугольников берём ту же вертикаль, что и SetTornContact.
    const FVector Centre=Bare ? Base : Base+Tilt.GetUpVector()*(Mount.Z+Held);
    double Blend=1.;
    if (Intact)
    {
        const double Delta=WheelBase(I).Z-RimFloor[I].PlaneDot(Centre);
        if (FMath::Abs(Delta)<=.5 || (Landing && Delta<0.)) return Held;
        // Плавно включаем поправку между 5 и 10 мм, чтобы в момент
        // появления контрольного луча не было скачка хода стойки.
        const double A=std::clamp((FMath::Abs(Delta)-.5)*2.,0.,1.);
        Blend=A*A*(3.-2.*A);
    }
    else if (Landing)
    {
        // Не тянем неподрессоренную массу к дороге. Учитываем только
        // уже возникшее пересечение металла в конечной позе.
        const double Reach=PosadkaTyres::RimPlane::AlongNormal(Drive.Tyres,Variant,I,
            (Tilt*Turn).UnrotateVector(RimFloor[I]),Spin[I]);
        if (RimFloor[I].PlaneDot(Centre)>=Reach) return Held;
    }
    FHitResult Hit;
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaRim),true,this);
    if (!GetWorld()->LineTraceSingleByObjectType(Hit,Centre+FVector(0.,0.,Bare ? 45. : 10.),
        Centre-FVector(0.,0.,Bare ? 35. : 45.),
        FCollisionObjectQueryParams(ECC_WorldStatic),Params) || Hit.bStartPenetrating) return Held;
    const FVector& N=Hit.ImpactNormal;
    // Новая ступень или потеря опоры обрабатывается следующим шагом
    // физики. Не тянем колесо к дороге за краем поребрика.
    if (N.Z<=.60 || FMath::Abs(RimFloor[I].PlaneDot(Hit.ImpactPoint))>.3) return Held;
    const double Along=FVector::DotProduct(Tilt.GetUpVector(),N);
    if (Along<=.60) return Held;
    if (Intact)
    {
        if (FVector::DotProduct(RimFloor[I],N)<.995) return Held;
        const double Delta=WheelBase(I).Z-FVector::DotProduct(Centre-Hit.ImpactPoint,N);
        const double Desired=Held+Blend*Delta/Along;
        if (Landing && Desired<Held) return Held;
        return std::clamp(Desired,-100.*Drive.Rebound(),100.*Drive.Compression());
    }
    const double Radius=PosadkaTyres::RimPlane::AlongNormal(Drive.Tyres,Variant,I,
        (Tilt*Turn).UnrotateVector(N),Spin[I]);
    const double Distance=FVector::DotProduct(Base-Hit.ImpactPoint,N);
    double Value=PosadkaTyres::RimPlane::Stroke(Radius,Distance,Along,Mount.Z);
    if (!Bare)
    {
        // Дорога под ступицей изменилась за последний горизонтальный шаг.
        // Возвращаем измеренную просадку на новой высоте, до упора в обод.
        const double Vertical=Tilt.GetUpVector().Z;
        if (Vertical<=.60 || FVector::DotProduct(RimFloor[I],N)<.995) return Held;
        if (Landing) return Value>Held && Value<=100.*Drive.Compression() ? Value : Held;
        const double Full=Drive.RestStroke(-Distance/(N.Z*Vertical),Shift[I].Z,true);
        Value=FMath::Max(Value,Full-SupportDrop[I]);
    }
    return Value>=-100.*Drive.Rebound() && Value<=100.*Drive.Compression() ? Value : Held;
}

void APosadkaCar::FitTyre(int32 Corner,bool bRefit)
{
    if (bRefit) FreeTime[Corner]=0.;
    const double Scale=PosadkaLineup::WheelScale(Variant);
    Drive.Tyres.RimScale=Scale;
    // У цельного заводского колеса после запекания есть отдельная
    // секция резины. Старые и внешние меши без неё сохраняют свою посадку.
    auto& Stock=Drive.Tyres.StockFlange[Corner/2];
    Stock=0.;
    if (PosadkaLineup::Rim14(Variant) && Drive.Tyres.RimRadius[Corner/2]>0.)
    {
        static const FName Pressed(TEXT("P35PressedR14"));
        for (USceneComponent* Child:Wheels[Corner]->GetAttachChildren())
            if (auto* Part=Cast<UStaticMeshComponent>(Child))
                if (Part->IsVisible() && Part->GetMaterialIndex(Pressed)==0) Stock=20.37;
    }
    else if (!SplitWheels() && Drive.Tyres.RimRadius[Corner/2]==0.)
    {
        static const FName Tyre14(TEXT("P35StockTyre14")),Tyre17(TEXT("P35StockTyre17"));
        for (USceneComponent* Child:Wheels[Corner]->GetAttachChildren())
            if (auto* Part=Cast<UStaticMeshComponent>(Child))
            {
                if (!Part->IsVisible()) continue;
                if (Part->GetMaterialIndex(Tyre14)==1) Stock=19.1;
                if (Part->GetMaterialIndex(Tyre17)==1) Stock=22.1;
            }
    }
    const bool Separate=Drive.Tyres.Flange(Corner)>0. || SplitWheels();
    // Ширина цельного колеса уже задана при импорте. Сменный комплект
    // на той же машине сохраняет профиль и деформацию каталожной шины.
    const double Width=bImportedWheels && Drive.Tyres.RimRadius[Corner/2]==0. ? 1. : PosadkaLineup::WheelWidthScale(Variant);
    const double Collapse=Drive.Tyres.Collapse(Corner);
    const double Size=Separate ? Scale : Scale*(1.-Collapse);
    const bool bNewSurface=SyncTornWheel(Corner,bRefit,Separate);
    // Обод и пятка резины используют общие сектора. При установке
    // передаём их всем секциям заново, в движении только после изменения.
    if (Separate)
    {
        const float Drop=PosadkaTyres::MaterialDrop(Drive.Tyres,Corner);
        const auto Profile=Drive.Tyres.RimProfile(Corner);
        const bool bUpdateRim=bRefit || bNewSurface || Profile!=UploadedRim[Corner];
        for (USceneComponent* Child:Wheels[Corner]->GetAttachChildren())
            if (auto* Part=Cast<UPrimitiveComponent>(Child))
            {
                const auto& Cord=Drive.Tyres.Carcass[Corner];
                const double Flange=Drive.Tyres.Flange(Corner);
                Part->SetCustomPrimitiveDataFloat(0,Drop);
                Part->SetCustomPrimitiveDataFloat(1,float(Cord.Tear));
                Part->SetCustomPrimitiveDataFloat(2,float(Cord.Angle));
                Part->SetCustomPrimitiveDataFloat(3,Corner%2 ? 1.f : -1.f);
                Part->SetCustomPrimitiveDataFloat(4,float(Flange>0. ? Flange : 19.1));
                const auto& Bead=Drive.Tyres.Bead[Corner];
                Part->SetCustomPrimitiveDataFloat(5,float(Bead.Shift));
                Part->SetCustomPrimitiveDataFloat(6,float(Bead.Angle));
                Part->SetCustomPrimitiveDataFloat(7,float(Bead.Arc));
                if (bUpdateRim)
                    for (int32 K=0;K<int32(Profile.size());++K)
                        Part->SetCustomPrimitiveDataFloat(8+K,Profile[K]);
            }
        UploadedRim[Corner]=Profile;
    }
    Hubs[Corner]->SetRelativeScale3D(FVector(Scale,Width,Scale));
    Wheels[Corner]->SetRelativeScale3D(FVector(Size,Width,Size));
    if (TornWheel[Corner]) SetTornContact(Corner,!bRefit);
    if (bRefit) SetArchContact(Corner,Travel[Corner],true);
}

void APosadkaCar::SetArchContact(int32 I,double Stroke,bool bRefit)
{
    const auto P=Arches.Wheel[I].Imprint(Drive,I,Toe[I]+Ride.Angle(I),Stroke,Spin[I]);
    const bool Pressed=P.X!=0. || P.Z!=0.;
    if (!Pressed && !bArchPressed[I] && !bRefit) return;
    // При проколе вместе со статической секцией обновляем новую
    // поверхность разрыва, при выходе из контакта очищаем обе.
    for (USceneComponent* Child:Wheels[I]->GetAttachChildren())
        if (auto* Part=Cast<UPrimitiveComponent>(Child))
        {
            Part->SetCustomPrimitiveDataFloat(30,float(P.X));
            Part->SetCustomPrimitiveDataFloat(31,float(P.Z));
        }
    bArchPressed[I]=Pressed;
}

void APosadkaCar::SetLeverAngle(float Angle) const
{
    if (!BrakeLever) return;
    constexpr auto P=PosadkaBrakePose::Pivot;
    const FVector Pivot(P.X,P.Y,P.Z);
    const FQuat Turn(FVector(0,1,0),Angle);
    BrakeLever->SetRelativeLocationAndRotation(Pivot-Turn.RotateVector(Pivot),Turn);
}

void APosadkaCar::TurnWheel(double Angle)
{
    // Ось из wheel.rotation в car.js. Здесь обход осей меняет знак вращения.
    const auto& P=PosadkaLineup::Layout(Variant).Pivot;
    const FVector Pivot(P.X,P.Y,P.Z);
    const FQuat Turn(FVector(-FMath::Cos(.42),0,-FMath::Sin(.42)),3.2*Angle);
    SteeringColumn->SetRelativeLocationAndRotation(Pivot-Turn.RotateVector(Pivot),Turn);
}

double APosadkaCar::StandStroke(const PosadkaStyle::Catalog& Catalog,int32 I) const
{
    double Lower=0.;
    if (Drive.Tyres.Mask&(1u<<I))
    {
        const bool Separate=Drive.Tyres.Flange(I)>0. || SplitWheels();
        const PosadkaStance::FleetFit Fit{Variant,&ClearanceMap};
        const bool Stamped=Variant!=0 && Fit.FactoryTyre(Catalog,I>=2);
        const bool Trail=Stamped && Variant==PosadkaNiva::Model && Catalog.Visible().at(PosadkaNiva::Id)!=0;
        const PosadkaTyres::Seat Seat(Drive.Tyres,Variant,I,Separate,Ride.Camber(I),Stamped,Trail);
        Lower=Fit.TyreSeat(Catalog,I,Seat);
    }
    return PosadkaTyres::StandTravel(Drive,Lower,Shift[I].Z);
}

void APosadkaCar::PreviewRide(const PosadkaStyle::Catalog& Catalog,const PosadkaStance::Editor& Editor,
                               double Dt,bool Snap)
{
    StepRide(Catalog,Editor.Visible(Catalog),Dt,Editor.Steer,Snap,nullptr);
    TurnWheel(.5*(Ride.Left+Ride.Right));
    const auto Offset=Ride.Body({});
    Body->SetRelativeLocationAndRotation(FVector(Offset.X,Offset.Y,Offset.Z),
        FRotator(FMath::RadiansToDegrees(Ride.Applied.Pitch()),0,0));
    if (IsDamaged()) AlignMounts();
    for (int32 I=0;I<4;++I)
    {
        Spin[I]=0;
        Travel[I]=StandStroke(Catalog,I);
        SetMount(I,Rest[I]);
    }
    SyncWheelLinks();
}

void APosadkaCar::SetRoadWetness(float Wetness)
{
    Drive.SetRoadWetness(Wetness, bParked || !bInitialized);
}

bool APosadkaCar::DriverVisible() const
{
    return Pilot->Ready() && Pilot->IsVisible();
}

void APosadkaCar::SetParked(bool bNewParked,bool bOnFoot)
{
    // Only a walk around the same 2114 keeps its physical steering angle.
    // Showroom turns, resets and forced returns use the normal centred start.
    const double Steering=bOnFoot && Variant==PosadkaLineup::Torp ? Drive.Steer:0.;
    bParked = bNewParked;
    SetLeverAngle(0.f);
    RoadFace={};
    WheelHands={};
    ImpactContacts={};
    Pilot->SetVisibility(!bParked,true);
    if (!bParked)
    {
        TurnWheel(Steering);
        if (bOnFoot && Variant==PosadkaLineup::Torp)
        {
            WheelHands.TakeWheel(Steering,Pilot->HasRole(true));
            Pilot->Drive(0,float(Steering/.62),nullptr,&WheelHands.Current);
        }
        else Pilot->Drive(0,0);
    }
    bSlowImpact=false;
    if (MotorWave)
    {
        MotorAudio->Stop();
        MotorAudio->SetSound(nullptr);
        MotorWave = nullptr;
    }
    Mixer.Reset();
    ImpactAudio.Reset();
    ContactSlide.Clear();
    SlideLiftCM=0.;
    Bodies.Panels().ClearBodySparks();
    MirrorRig.Pause();
    bGrounded = false;
    for (bool& Patch:ContactPatch) Patch=false;
    for (double& Seconds:FreeTime) Seconds=0.;
    for (int32 I=0;I<4;++I) if (TornWheel[I]) SetTornContact(I,false);
    // Выход пешком и посещение гаража не заправляют баллон.
    const double Remaining=Drive.Tank;
    const double Wetness=Drive.TargetWetness;
    const auto Tyres=Drive.Tyres;
    Drive = {};
    Drive.Steer=Steering;
    Arches={};
    Drive.Tyres=Tyres;
    TyreAudio.Reset(Drive.Tyres);
    // Сохраняем сошедший борт, но снимаем кратковременный упругий отжим.
    for (auto& Seat:Drive.Tyres.Bead) Seat.FlexJ=0.;
    Drive.AllWheelDrive=PosadkaLineup::Offroad(Variant);
    Drive.MassHeight=Drive.AllWheelDrive ? .72 : Variant==19 ? .47 : .53;
    Drive.Spec=PosadkaLineup::Cars[Variant].Spec;
    Drive.Tank=Remaining;
    Drive.FrontToe=.5*(Toe[0]+Toe[1]);
    Drive.RearToe=.5*(Toe[2]+Toe[3]);
    Drive.SetRoadWetness(Wetness,true);
    Accumulator = 0;
    CameraArm->bEnableCameraLag = false;
    CameraArm->bEnableCameraRotationLag = false;
    // При выходе пешком оставляем кузов, руль и колёса в последней
    // позе на дороге. Плоский пол задаётся отдельно в PreviewRide.
    bInitialized = false;
}

FVector APosadkaCar::GetVelocity() const
{
    return FVector(Drive.Vx, Drive.Vy, Drive.Vz) * 100;
}

FRotator APosadkaCar::RoadRotation() const
{
    return FRotator(FMath::RadiansToDegrees(Drive.Pitch), FMath::RadiansToDegrees(Drive.Yaw),
                    FMath::RadiansToDegrees(Drive.Roll));
}

// Геометрию опоры считаем и для шага отрыва, и для последнего
// видимого кадра. Компоненты колёс обновляются только в Tick.
FTransform APosadkaCar::ChassisMount(FQuat& Tip,FVector& PivotShift) const
{
    // Визуальные отбойники. Плавно ограничиваем крен и клевок вокруг осей колёс
    // суммарным ходом 3 см на крайней ступице. Физическая поза и контакт шин прежние.
    const double CornerTravel = FMath::Abs(Drive.BodyPitch * Rest[0].X)
        + FMath::Abs(Drive.BodyRoll) * FMath::Max(FMath::Abs(WheelBase(0).Y), FMath::Abs(WheelBase(2).Y));
    const double Scale = 1.0 / FMath::Sqrt(1.0 + FMath::Square(CornerTravel / 3.0));
    const FQuat Lean = FRotator(FMath::RadiansToDegrees(Ride.Applied.Pitch() + Drive.BodyPitch * Scale), 0,
                                FMath::RadiansToDegrees(Drive.BodyRoll * Scale)).Quaternion();
    const FVector Pivot(0, 0, Ride.Pivot);
    FVector Offset = Pivot - Lean.RotateVector(Pivot) - FVector(0,0,Ride.Drop);
    const double RollAngle=Drive.Tyres.Angle;
    Tip=FRotator(0,0,FMath::RadiansToDegrees(RollAngle)).Quaternion();
    // До отрыва вращаемся вокруг пятна контакта, затем опорой становятся борт и крыша.
    const auto Bounds=PosadkaLineup::Layout(Variant);
    const double Height=Bounds.Parked.Z*2.;
    const double Cosine=FMath::Cos(RollAngle);
    const double Rise=FMath::Max(0.,-Cosine)*Height+FMath::Abs(FMath::Sin(RollAngle))*
        FMath::Lerp(Drive.RollArm()*100.,Bounds.Extent.Y,1.-FMath::Abs(Cosine));
    // При опрокидывании сначала касается земли угол высокой, но более узкой рамы.
    const double RackRise=bRackFitted ? -Cosine*PosadkaNiva::RackTop+
        FMath::Abs(FMath::Sin(RollAngle))*PosadkaNiva::RackSide : 0.;
    PivotShift=FVector(0,0,FMath::Max(Rise,RackRise));
    if (SlideLiftCM>0.)
        PivotShift=PivotShift+RoadRotation().Quaternion().UnrotateVector(FVector(0.,0.,SlideLiftCM));
    double Lift = 0;
    for (int32 I = 0; I < 4; ++I)
    {
        const FVector P=WheelBase(I);
        const FVector Centre = P + Shift[I] + FVector(0, 0, Travel[I]);
        // Сжатие считаем от настроенной позы на ровной дороге. Высота ступицы
        // при развале уже учтена в карте зазоров, второй раз её не добавляем.
        const double Clearance = FMath::Max(0.,Ride.Limit-Ride.Drop);
        const double Compression = Lean.UnrotateVector(Centre - Offset).Z - Ride.Body({P.X+Shift[I].X,P.Y+Shift[I].Y,P.Z},true).Z;
        Lift = FMath::Max(Lift, Compression - Clearance);
    }
    // Край бампера дальше от центра, чем ступицы. На ровной дороге
    // учитываем также клевок свесов и крен краёв порогов.
    const double Spare=FMath::Max(0.,Ride.Limit-Ride.Drop);
    for (double X : {-225.,225.})
        for (double Y : {-100.,100.})
        {
            const double Down=Ride.Body({X,Y,12.}).Z-(Offset+Lean.RotateVector(FVector(X,Y,12.))).Z;
            Lift=FMath::Max(Lift,(Down-Spare)*Lean.GetUpVector().Z);
        }
    Offset.Z += Lift / Lean.GetUpVector().Z;
    return FTransform(Tip*Lean,PivotShift+Tip.RotateVector(Offset));
}

void APosadkaCar::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bParked)
    {
        const double Seconds=DeltaSeconds*(bSlowImpact ? .14 : 1.);
        const FVector At=GetActorLocation()*.01;
        const PosadkaPanels::StaticScene Bay(this,Skin,false,true);
        const PosadkaPanels::Frame Here{At.X,At.Y,At.Z,FMath::DegreesToRadians(GetActorRotation().Yaw),0,0,
            Bay.Attitude(Body)};
        // Остаток дробного шага храним до следующего кадра. При входе
        // и выходе SetParked сбрасывает Accumulator. Перенос в гараж
        // сам по себе не должен пробуждать давно уснувшие детали.
        const bool Active=Bodies.Shell().Active() || Bodies.Panels().Active() ||
                          Bodies.Panels().HasDebris() || Drive.Tyres.NeedsStep() || Tread.Moving() ||
                          (Variant==PosadkaNiva::Model && MirrorRig.Moving());
        bool Changed=false,Lower=false;
        if (Active) Accumulator+=FMath::Clamp(Seconds,0.,.1);
        constexpr double Dt=PosadkaDrive::StepTime;
        while (Active && Accumulator+1.e-12>=Dt)
        {
            Accumulator=FMath::Max(0.,Accumulator-Dt);
            if (Tread.Moving()) StepTread(GetActorLocation(),0);
            // Водитель может выйти, пока сорванный корпус ещё летит.
            if (Variant==PosadkaNiva::Model && MirrorRig.Moving())
                for (auto& Head:MirrorRig.Side) Head.Fly(Dt,Bay);
            // Сохраняем тот же порядок, что на дороге. Пробой на текущем
            // шаге меняет давление со следующего шага, в том числе на стоянке.
            if (Drive.Tyres.NeedsStep())
            {
                const auto Before=Drive.Tyres;
                Drive.Tyres.Leak(Dt,0.);
                for (int32 I=0;I<4;++I)
                {
                    const double Drop=100.*Drive.Spec.WheelRadius*(Drive.Tyres.Collapse(I)-Before.Collapse(I));
                    Travel[I]=FMath::Max(-100.*Drive.Rebound(),Travel[I]-Drop);
                }
                Lower=true;
            }
            double Fraction=0.;
            if (PosadkaPanels::Advance(Fraction,Dt,Bodies.Shell(),Bodies.Panels(),Here,Here,Bay))
            {
                AlignMounts(true);
                for (int32 I=0;I<4;++I)
                    Arches.Squeeze(Drive,I,Toe[I]+Ride.Angle(I),Travel[I],Spin[I]);
                Changed=true;
            }
        }
        if (Changed) UpdateDamage();
        // SetParked сбрасывает состояние арок. Если на стоянке
        // продолжается спуск, восстанавливаем зазоры до SetMount.
        else if (Lower && IsDamaged()) AlignMounts();
        if (Changed || Lower)
        {
            // PreviewRide может пройти до Tick. В гараже пересчитываем
            // конечную посадку по тому же профилю, включая развал. На
            // улице остаётся дельта относительно последней позы на дороге.
            const auto* Mode=Lower ? GetWorld()->GetAuthGameMode<APosadkaMode>() : nullptr;
            for (int32 I=0;I<4;++I)
            {
                if (Mode && Mode->bGarage && (Drive.Tyres.Mask&(1u<<I)))
                    Travel[I]=StandStroke(Mode->VehicleMenu(),I);
                SetMount(I,Rest[I]);
            }
        }
        SyncPanels();
        DrawSparks();
        DrawTread();
        SyncWheelLinks();
        return;
    }
    CameraArm->bEnableCameraLag = bInitialized;
    CameraArm->bEnableCameraRotationLag = bInitialized;
    if (!bInitialized)
    {
        const FRotator Rotation = GetActorRotation();
        if (const auto* Mode=GetWorld()->GetAuthGameMode<APosadkaMode>(); !VehicleIndex && Mode)
            PosadkaPerf::Configure(Drive,Mode->Style,Mode->Style.Performance);
        Drive.Yaw = FMath::DegreesToRadians(Rotation.Yaw);
        Drive.Pitch = FMath::DegreesToRadians(Rotation.Pitch);
        Drive.Roll = FMath::DegreesToRadians(Rotation.Roll);
        AlignMounts();
        bInitialized = true;
    }

    PosadkaDrive::Controls Input;
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        Input.Throttle = int(PC->IsInputKeyDown(EKeys::W)) - int(PC->IsInputKeyDown(EKeys::S));
        Input.Steering = int(PC->IsInputKeyDown(EKeys::D)) - int(PC->IsInputKeyDown(EKeys::A));
        Input.Handbrake = PC->IsInputKeyDown(EKeys::SpaceBar);
        Input.Nitro = PC->IsInputKeyDown(EKeys::LeftShift) || PC->IsInputKeyDown(EKeys::RightShift);
    }

    FVector Position = GetActorLocation();
    // Не пытаемся проиграть за один кадр всю паузу редактора.
    Accumulator += FMath::Clamp(double(DeltaSeconds), 0.0, 0.10);
    bool Redraw=false;
    auto* const ChapterMode=GetWorld()->GetAuthGameMode<APosadkaMode>();
    auto* const LoadBox=ChapterMode && ChapterMode->bChapters && ChapterMode->Car==this &&
        ChapterMode->Freight.Moving() && ChapterMode->Variant==PosadkaLineup::Torp ?
        &ChapterMode->Freight.Crate:nullptr;
    const bool bUtugDriving=Pilot->HasRole(true);
    const bool bGripWheel=Variant==PosadkaLineup::Torp || Variant==PosadkaLineup::Lanos;
    // 0,10 с и остаток меньше одного шага. Углы храним только до
    // получения позы правой руки из того же кадра, без выделений в куче.
    static_assert(.10/PosadkaDrive::StepTime<=12.);
    float Columns[13];
    int ColumnCount=0;
    const PosadkaPanels::StaticScene Streets(this,Skin,false);
    while (Accumulator >= PosadkaDrive::StepTime)
    {
        ImpactContacts.Step(PosadkaDrive::StepTime);
        Step(Position, Input);
        RoadFace.Step(Drive);
        if (bGripWheel) Columns[ColumnCount++]=float(3.2*Drive.Steer);
        if (LoadBox) LoadBox->Step(Drive.Vx,Drive.Vy,Drive.Yaw,PosadkaDrive::StepTime);
        ScrapeBody(Position);
        const bool bStepped=Bodies.Shell().Active();
        if (bStepped)
        {
            Bodies.Shell().Step(PosadkaDrive::StepTime);
            Redraw=true;
        }
        if (Bodies.Panels().Active() || Bodies.Panels().HasDebris())
        {
            FQuat StepTip;
            FVector StepPivot;
            const auto Placement=ChassisMount(StepTip,StepPivot);
            const FQuat Bank=FQuat(FVector::UpVector,-Drive.Yaw)*RoadRotation().Quaternion();
            const auto Pose=PosadkaPanels::StaticScene::Basis(Bank*Placement.GetRotation(),
                Bank.RotateVector(Placement.GetLocation()));
            Bodies.Panels().Step(PosadkaDrive::StepTime,Bodies.Shell(),
                {Position.X*.01,Position.Y*.01,Position.Z*.01,Drive.Yaw,Drive.Vx,Drive.Vy,
                 Pose,Drive.Vz,Drive.YawRate,Drive.Tyres.Rate},&Streets);
        }
        else Bodies.Panels().StepBodySparks(PosadkaDrive::StepTime);
        if (Variant==PosadkaNiva::Model) StepMirrors(Position,Streets);
        Accumulator -= PosadkaDrive::StepTime;
        // На 30 Гц между кадрами проходят четыре физических шага. Следующий
        // шаг должен видеть уже погнутую стойку, как и при рендере на 120 Гц.
        if (bStepped && Accumulator>=PosadkaDrive::StepTime) AlignMounts(true);
    }
    // За кадр возможно несколько подшагов. Меши обновляем только по итоговой позе.
    if (Redraw) UpdateDamage();
    SetActorLocationAndRotation(Position, RoadRotation());
    PosadkaFace::Cue DriverFace;
    bool bRoadExpression=true;
    if (const auto* Mode=ChapterMode)
    {
        bRoadExpression=!Mode->bStory || Mode->Story.Mode==PosadkaStory::Phase::Travel ||
                        Mode->Story.Mode==PosadkaStory::Phase::Finished;
        if (Mode->bStory)
        {
            const bool bPhoto=Mode->Story.Mode==PosadkaStory::Phase::Brake;
            DriverFace=bPhoto ? PosadkaFace::Story(Mode->Story,Mode->Story.Lead,{},Mode->Story.Time,false)
                              : PosadkaFace::Passing(Mode->Story,Mode->Story.Lead,Mode->Talk);
            if (Mode->Car==this && !Mode->Walker && !Mode->bGarage && !Mode->bMap &&
                !Mode->Pursuit.Stars && !Drive.Tyres.Overturned && Mode->Variant==PosadkaLineup::Torp &&
                Pilot->HasRole(Mode->Story.Lead==PosadkaStory::Hero::Utyug))
            {
                if (!bPhoto) DriverFace=Mode->AfterPhoto.Apply(Mode->Story,DriverFace);
                const PosadkaBrakePose::Movement Pull(Mode->AfterPhoto.Hand(Mode->Story),BrakeLever!=nullptr);
                DriverFace.DriverBrake=Pull.Hand;
                DriverFace.DriverLift=Pull.Angle;
            }
        }
        else if (Mode->bChapters && Mode->Chapters.Book.Page==18 && Mode->BeatRide.Taken &&
                 !Mode->Walker && Mode->Car==this && Mode->Story.Lead==PosadkaStory::Hero::Utyug && Pilot->HasRole(true))
            DriverFace=PosadkaBeat::Expression(Mode->BeatRide,true,Mode->BeatRide.Track(Mode->Chapters.Book));
        else if (LoadBox && !Mode->Walker && !Mode->Pursuit.Stars && !Mode->bMap && !Mode->bGarage &&
                 Mode->Story.Lead==PosadkaStory::Hero::Tsarev && Pilot->HasRole(false))
            DriverFace=PosadkaVerse::RoadSpeech(Mode->Freight);
        const auto& Catalog=Mode->VehicleMenu();
        const bool InYard=Mode->bChapters && Mode->Chapters.Book.Page==53 && Mode->Car==this &&
            Mode->Variant==PosadkaLineup::Torp && !Mode->Walker && !Mode->bGarage &&
            Mode->Story.Lead==PosadkaStory::Hero::Utyug && Mode->YardOrder.Active();
        if (InYard && !Mode->bMap && Pilot->HasRole(true))
            DriverFace=PosadkaBankYard::Expression(Mode->BankYard);
        const auto& Call=Mode->Motel.Halt.Speaker;
        if (Mode->bChapters && Mode->Chapters.Book.Page==79 && Mode->HaltOrder.Called && Call.Active() &&
            Mode->Car==this && Mode->Variant==PosadkaLineup::Torp && !Mode->Walker && !Mode->bGarage &&
            !Mode->bMap && !Mode->Pursuit.Stars && !Drive.Tyres.Overturned &&
            Call.Partner==(Mode->Story.Lead==PosadkaStory::Hero::Utyug) && Pilot->HasRole(Call.Partner))
            Call.React(DriverFace);
        if (Mode->bChapters && Mode->Chapters.Book.Page==81 && Mode->LineOrder.Active() &&
            Mode->Car==this && Mode->Variant==PosadkaLineup::Torp && !Mode->Walker && !Mode->bGarage &&
            !Mode->bMap && Mode->LineRun.Speaking() && Pilot->HasRole(Mode->LineOrder.Partner))
            DriverFace=PosadkaLine::Expression(Mode->LineRun,Mode->LineOrder,Mode->Chapters.Book,Mode->LineOrder.Partner);
        if (Mode->bChapters && Mode->Chapters.Book.Page==58 && Mode->EscapeOrder.Active() &&
            Mode->Car==this && Mode->Variant==PosadkaLineup::Torp && !Mode->Walker && !Mode->bGarage &&
            !Mode->bMap && Mode->EscapeRun.Speaking())
        {
            const bool IsPartner=Mode->Story.Lead==PosadkaStory::Hero::Utyug;
            if (Pilot->HasRole(IsPartner)) DriverFace=PosadkaEscape::Expression(Mode->EscapeRun,IsPartner);
        }
        if (Mode->bChapters && Mode->Chapters.Book.Page==61 && Mode->Car==this &&
            !Mode->Walker && !Mode->bGarage && !Mode->bMap && Mode->CylinderRun.Left>0. &&
            Mode->Story.Lead==PosadkaStory::Hero::Tsarev && Pilot->HasRole(false))
            DriverFace=PosadkaCylinder::Expression(Mode->CylinderRun);
        const auto Wanted=PosadkaBankYard::Temporary(Catalog.Ride,InYard && Mode->YardOrder.Lift());
        StepRide(Catalog,Wanted,DeltaSeconds,0,false,&Drive);
    }
    if (IsDamaged()) AlignMounts();
    FQuat Tip;
    FVector PivotShift;
    const auto MountedBody=ChassisMount(Tip,PivotShift);
    for (int32 I=0;I<4;++I)
    {
        const FQuat Turn=HubAngle(I);
        const FQuat Rotation = Turn * FQuat(FVector::RightVector, Spin[I]);
        const FVector P=WheelBase(I);
        const bool CheckFloor=Drive.Tyres.Bare(I) || Drive.Tyres.Carcass[I].Tear>0. ||
            (!(Drive.Tyres.Mask&(1u<<I)) && RimFloor[I].Z>.60 && (RimFloor[I].X!=0. || RimFloor[I].Y!=0.));
        const double Stroke=CheckFloor ? DrawRimStroke(I,Position,P+Shift[I],Turn) : Travel[I];
        const FVector Centre = P + Shift[I] + FVector(0, 0, Stroke);
        const FVector Mounted=PivotShift+Tip.RotateVector(Centre);
        Hubs[I]->SetRelativeLocationAndRotation(Mounted, Tip*Turn);
        Wheels[I]->SetRelativeLocationAndRotation(Mounted, Tip*Rotation);
        if (Drive.Tyres.Mask) FitTyre(I,false);
        SetArchContact(I,Stroke,false);
    }
    Body->SetRelativeLocationAndRotation(MountedBody.GetLocation(),MountedBody.GetRotation());
    SyncPanels();
    DrawSparks();
    DrawTread();
    SyncWheelLinks();
    TurnWheel(Drive.Steer);
    if (bRoadExpression) RoadFace.Blend(DriverFace,false,Pilot->HasRole(true));
    if (bGripWheel)
        WheelHands.Batch(Columns,ColumnCount,bUtugDriving,Variant==PosadkaLineup::Torp ? DriverFace.DriverBrake:0.f);
    Pilot->Drive(DeltaSeconds,float(Drive.Steer/.62),&DriverFace,&WheelHands.Current);
    UpdateMotor();
    const float SpeedBlend = FMath::Clamp(GetSpeedKmh() / 165.0f, 0.0f, 1.0f);
    ChaseCamera->SetFieldOfView(FMath::FInterpTo(ChaseCamera->FieldOfView, 73.0f + 9.0f * SpeedBlend, DeltaSeconds, 4.0f));
}

// Локальная поза после перемещения. При перевороте Z актора может
// лежать ниже полотна. Искры выпускает только подтверждённый асфальт.
void APosadkaCar::ScrapeBody(const FVector& Position)
{
    using Contact=PosadkaDamage::SlideTrace::Surface;
    const auto& T=Drive.Tyres;
    const double Angle=FMath::Abs(T.Angle);
    const bool Niva=Variant==PosadkaNiva::Model;
    const bool Roof=Angle>2.35;
    const bool Stopped=Drive.Vx*Drive.Vx+Drive.Vy*Drive.Vy<.0001 && FMath::Abs(T.Rate)<.001;
    // У неподвижной машины сохраняем последнюю опору, в полёте сбрасываем.
    if (T.Overturned && Stopped && bGrounded && (!Niva || SlideLiftCM>0.)) return ContactSlide.Clear();
    SlideLiftCM=0.;
    if (!T.Overturned || Angle<(Niva ? 1.20 : 1.36) || (Roof && Variant==8) || !bGrounded)
        return ContactSlide.Clear();
    FQuat Tip;
    FVector Pivot;
    const auto Mount=ChassisMount(Tip,Pivot);
    const auto Rotation=RoadRotation().Quaternion();
    const auto Layout=PosadkaLineup::Layout(Variant);
    const double Side=T.Angle>0. ? 1. : -1.;
    // Порог у центральной стойки, кромка крыши над дверью либо
    // стальная поперечина дуги Нивы. У «Наташи» крыши нет.
    auto Part=!Roof ? Contact::Side : bRackFitted ? Contact::Rack : Contact::Roof;
    FVector Local=!Roof ? FVector(-14.,Side*Layout.Extent.Y,76.) :
        bRackFitted ? FVector(24.,Side*60.,PosadkaNiva::RackTop) :
        FVector(-45.,Side*39.,Layout.Parked.Z*2.-.7);
    // На Ниве плоский габарит не совпадает со сводом. Выбираем
    // самую низкую точку металла с учётом клевка и поперечного уклона.
    // Координаты панели P35Niva в см, зеркала не служат жёсткой опорой.
    if (Niva)
    {
        FVector Normal=Rotation.GetUpVector();
        for (const auto& Plane:RimFloor)
            if (Plane.Z>.60) { Normal=FVector(Plane.X,Plane.Y,Plane.Z); break; }
        const auto Down=(Rotation*Mount.GetRotation()).UnrotateVector(-Normal);
        const double Sign=Down.Y<0. ? -1. : 1.;
        Local=FVector(-64.5,0.,164.);
        Part=Contact::Roof;
        const auto Consider=[&](double X,double Y,double Z)
        {
            const FVector P(X,Y*Sign,Z);
            if (FVector::DotProduct(P-Local,Down)>0.) Local=P;
        };
        if (bRackFitted)
        {
            // P35NivaTrail. Задняя труба ниже козырька и передней дуги.
            Consider(-147.,65.,174.45);
            Consider(24.,66.5,186.55);
            Consider(32.8,65.,185.81);
            if (Local.Z>164.) Part=Contact::Rack;
        }
        else
        {
            Consider(-64.5,46.72,162.37);
            Consider(-64.5,54.85,161.63);
            for (const double X:{-.38,-128.62})
            {
                Consider(X,0.,163.01);
                Consider(X,46.72,162.17);
            }
            for (const double X:{21.,-150.})
            {
                Consider(X,65.,160.28);
                Consider(X,65.55,160.05);
            }
        }
        // Арки колёс, углы бамперов и опора передней стойки.
        // Концы зеркал не поднимают машину на своих шарнирах.
        Consider(157.,84.,44.5);
        Consider(-144.,84.,44.5);
        Consider(175.4,83.8,59.5);
        Consider(-175.4,83.8,59.5);
        Consider(154.,82.8,85.9);
        Consider(47.,80.9,119.1);
        if (Local.Z<150.) Part=Contact::Side;
    }
    const FVector Arm=Rotation.RotateVector(Mount.TransformPosition(Local));
    const FVector Site=Position+Arm;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaBodySlide),true,this);
    Params.bReturnFaceIndex=true;
    if (!GetWorld()->LineTraceSingleByObjectType(Hit,Site+FVector(0.,0.,28.),Site-FVector(0.,0.,3.),
        FCollisionObjectQueryParams(ECC_WorldStatic),Params) || Hit.bStartPenetrating ||
        Hit.ImpactNormal.Z<=.60 || Hit.FaceIndex<0 || !Hit.GetComponent()) return ContactSlide.Clear();
    const FVector& N=Hit.ImpactNormal;
    double Gap=FVector::DotProduct(Site-Hit.ImpactPoint,N)*.01;
    // Смещаем видимую опору целиком вместе с осями. Устраняем только
    // измеренное проникновение. На отрыве машина не прилипает к полотну.
    const double Along=FVector::DotProduct(Rotation.GetUpVector(),N);
    if (Niva && Gap<0. && Gap>=-.15 && Along>.90)
    {
        SlideLiftCM=-100.*Gap/N.Z;
        Gap=0.;
    }
    int32 Section=INDEX_NONE;
    const auto* Material=Hit.GetComponent()->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex,Section);
    static const FMaterialParameterInfo Dirt{FName(TEXT("DirtRoad"))};
    float Value=1.f;
    if (!Material || !Material->GetScalarParameterValue(Dirt,Value) || !(Value<.5f))
        return ContactSlide.Clear();
    // При движении на крыше решатель гасит Vz. Восстанавливаем
    // движение вдоль плоскости и добавляем скорость точки от вращения.
    const double Vz=-(Drive.Vx*N.X+Drive.Vy*N.Y)/N.Z;
    // Рыскание вокруг начала актора, крен вокруг оси Tip со смещением Pivot.
    const auto Yaw=FVector::CrossProduct(FVector(0.,0.,Drive.YawRate),Arm);
    const auto Roll=FVector::CrossProduct(Rotation.RotateVector(FVector(-T.Rate,0.,0.)),
                                          Arm-Rotation.RotateVector(Pivot));
    const FVector V=FVector(Drive.Vx,Drive.Vy,Vz)+(Yaw+Roll)*.01;
    const FVector Slip=V-N*FVector::DotProduct(N,V);
    const double Level=ContactSlide.Sample(Part,Gap,FMath::Sqrt(Slip.SizeSquared()),Drive.Spec.Kg,
        N.Z,Drive.Wetness,T.Impact,PosadkaDrive::StepTime);
    if (Level>0.)
    {
        FVector Edge=FVector::ZeroVector;
        if (Part==Contact::Roof)
        {
            const FVector Out=(Rotation*Mount.GetRotation()).RotateVector(
                FVector(0.,Local.Y>0. ? 1. : Local.Y<0. ? -1. : Side,0.));
            Edge=Out-N*FVector::DotProduct(Out,N);
            Edge=Edge*(1./FMath::Sqrt(FMath::Max(.0001,Edge.SizeSquared())));
        }
        const auto P=Hit.ImpactPoint*.01+N*(Part==Contact::Roof ? .003 : .012);
        Bodies.Panels().ScrapeBody(P.X,P.Y,P.Z,Slip.X,Slip.Y,Slip.Z,N.X,N.Y,N.Z,Level,
                                   Edge.X,Edge.Y,Edge.Z);
    }
}

void APosadkaCar::Step(FVector& Position, const PosadkaDrive::Controls& Input)
{
    PosadkaDrive::Contact Points[4];
    double RoadRate[4]{};
    FVector ProbeOffset[4];
    PosadkaDamage::Point Wall[4]{},RoadNormal[4]{};
    bool Asphalt[4]{},Inside[4]{};
    FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaWheel), true, this);
    const FCollisionObjectQueryParams StaticObjects(ECC_WorldStatic);
    const FQuat Attitude = RoadRotation().Quaternion();
    const FQuat Heading(FVector::UpVector, Drive.Yaw);
    const double WorldUp=FMath::Max(.1,Attitude.GetUpVector().Z);
    const double Reach = FMath::Max(35.0, -Drive.Vz * 100.0 * PosadkaDrive::StepTime + 10.0);
    for (int32 I = 0; I < 4; ++I)
    {
        const FVector Base=WheelBase(I)+Shift[I];
        const FVector Offset = Attitude.RotateVector(FVector(Base.X,Base.Y,0));
        const FVector Centre = Position + Offset;
        const FVector Local = Heading.UnrotateVector(Offset);
        auto& Point = Points[I];
        Point.X = Local.X * 0.01;
        Point.Y = Local.Y * 0.01;
        Point.MountHeight=(Offset.Z+Shift[I].Z*WorldUp)*.01;
        FHitResult Hit;
        ProbeOffset[I]=Offset;
        RimFloor[I].Z=0.;
        SupportDrop[I]=-1.;
        // Только для обнажённой заводской штамповки. У дорог и грунта
        // один M_Road, различаем их параметром из make_materials.py.
        Params.bReturnFaceIndex=Drive.Tyres.Bare(I) && PosadkaLineup::PressedDisc(Variant) &&
                                !Drive.Tyres.RimDesign[I/2] && !Drive.Tyres.Overturned;
        const bool Found=GetWorld()->LineTraceSingleByObjectType(Hit, Centre + FVector(0, 0, 45),
              Centre - FVector(0, 0, Reach), StaticObjects, Params);
        MissedFloor[I]=!Found;
        Inside[I]=Found && Hit.bStartPenetrating;
        // Внутри геометрии Hit не задаёт плоскость. Ложная опора
        // погасила бы нормальную скорость до настоящего приземления.
        if (Inside[I]) continue;
        if (Found && Hit.ImpactNormal.Z<=.6)
            Wall[I]={Hit.ImpactNormal.X,Hit.ImpactNormal.Y,0.};
        else if (Found)
        {
            Point.Hit = true;
            Point.Height = Hit.ImpactPoint.Z * 0.01;
            if (Params.bReturnFaceIndex && Hit.FaceIndex>=0 && Hit.GetComponent())
            {
                int32 Section=INDEX_NONE;
                const auto* Material=Hit.GetComponent()->GetMaterialFromCollisionFaceIndex(Hit.FaceIndex,Section);
                static const FMaterialParameterInfo Dirt{FName(TEXT("DirtRoad"))};
                float Value=1.f;
                Asphalt[I]=Material && Material->GetScalarParameterValue(Dirt,Value) && Value<.5f;
            }
            const FVector& N=Hit.ImpactNormal;
            RoadNormal[I]={N.X,N.Y,N.Z};
            // Новый разрыв возможен ниже, в RoadSample этого же шага.
            RimFloor[I]=FPlane(Hit.ImpactPoint,N);
            RoadRate[I]=PosadkaTyres::RimDamage::SurfaceRate(N.X,N.Y,N.Z,Drive.Vx,Drive.Vy,Drive.YawRate,
                                                             Offset.X*.01,Offset.Y*.01);
        }
    }

    // Ride.Angle обновляется при отрисовке. Выворот для опоры нужен
    // на каждом шаге шасси, до и после интегрирования руля.
    const auto HubNormal=[&](int32 I,const FQuat& Rotation,const FVector& N)
    {
        const double Turn=I<2 ? Drive.WheelAngle(WheelBase(I).Y*.01) : 0.;
        const FQuat Hub=FQuat(FVector::UpVector,Toe[I]+Turn)*FQuat(FVector::ForwardVector,Ride.Camber(I));
        return (Rotation*Hub).UnrotateVector(N);
    };
    // Просадка конкретной стойки не меняет высоту поверхности для искр.
    for (int32 I=0;I<4;++I)
    {
        RoadZ[I]=Points[I].Height*100.;
        auto& Height=Points[I].Height;
        const double Rubber=Height-Drive.Tyres.Collapse(I)*Drive.Spec.WheelRadius;
        if (!PosadkaTyres::RimPlane::Active(Drive.Tyres,I))
        {
            Height=Rubber;
            continue;
        }
        // Высота центра машины при нулевом ходе стойки. Приводим
        // нормальное расстояние к вертикали исходного луча шасси.
        const double HubZ=WheelBase(I).Z;
        const FVector& N=RimFloor[I];
        const double Along=N.Z>.60 ? FVector::DotProduct(Attitude.GetUpVector(),N) : 0.;
        if (Along>.60 && !Drive.Tyres.Overturned)
        {
            const double Radius=PosadkaTyres::RimPlane::AlongNormal(Drive.Tyres,Variant,I,
                HubNormal(I,Attitude,N),Spin[I]);
            Height+=.01*((Radius-(HubZ+Shift[I].Z)*Along)/N.Z+Shift[I].Z*WorldUp);
        }
        else Height+=.01*(PosadkaTyres::MetalHeight(Drive.Tyres,Variant,I,Ride.Camber(I))-HubZ);
        Height=PosadkaTyres::RimPlane::Support(Drive.Tyres,I,Rubber,Height);
    }
    Drive.HalfTrack=FMath::Max(.45,.005*(WheelBase(1).Y-WheelBase(0).Y));
    Drive.RearHalfTrack=FMath::Max(.45,.005*(WheelBase(3).Y-WheelBase(2).Y));
    PosadkaDrive::Road Ground(Points, Drive.Pitch, Drive.Roll);
    double Z = Position.Z * 0.01;
    if (VehicleIndex) Ride.ConfigureFleet(Drive);
    Drive.Lowering=FMath::Max(0.,Ride.Drop*.01);
    Drive.Support(Ground,Points,WorldUp,Z);
    // Те же опоры с учётом отбоя, что и для сцепления и сопротивления.
    for (int32 I=0;I<4;++I)
    {
        ContactPatch[I]=!Drive.Tyres.Overturned && Ground.Touch[I];
        // Длительность разгрузки по шагам шасси. Только для отображения
        // порванной покрышки, без влияния на опору, давление и сцепление.
        const bool Free=!ContactPatch[I] && Drive.Tyres.Carcass[I].Tear>0. &&
            !Drive.Tyres.Overturned && Drive.Tyres.Angle==0. && !Drive.Tyres.Bare(I);
        FreeTime[I]=Free ? FMath::Min(.5,FreeTime[I]+PosadkaDrive::StepTime) : 0.;
    }
    Params.bReturnFaceIndex=false;
    // Сечение стенки уступа между уже измеренными опорами, только при
    // резкой ступени. Дополнительный луч между опорами нужен только здесь.
    const auto TraceEdge=[&](double X0,double Y0,double X1,double Y1,double Height,
                            double& NX,double& NY)
    {
        FHitResult Edge;
        if (!GetWorld()->LineTraceSingleByObjectType(Edge,FVector(X0,Y0,Height)*100.,
              FVector(X1,Y1,Height)*100.,StaticObjects,Params)) return false;
        NX=Edge.ImpactNormal.X;
        NY=Edge.ImpactNormal.Y;
        return true;
    };
    for (int32 I=0;I<4;++I)
    {
        // Луч изнутри геометрии не подтверждает ни отрыв, ни удар.
        // Оставляем последнее достоверное состояние стойки до новой пробы.
        if (Inside[I]) { Arches.InterruptRoad(I); continue; }
        const FVector& Offset=ProbeOffset[I];
        Arches.RoadSample(Drive,I,RoadZ[I]*.01,ContactPatch[I],Spin[I],RoadRate[I],
            (Position.X+Offset.X)*.01,(Position.Y+Offset.Y)*.01,Wall[I],TraceEdge,Offset.X*.01,Offset.Y*.01,
            RoadNormal[I].Z);
    }
    Drive.Advance(Input, Ground, Z);
    // Ищем низкую вертикальную грань до движения ступицы. Высокие
    // препятствия остаются за MoveSwept. Та же коробка и та же поза
    // используются для ограничения высоты, в том числе при занижении.
    const auto TraceSide=[&](PosadkaDamage::Point A,PosadkaDamage::Point B,
                             PosadkaDamage::Point& Where,PosadkaDamage::Point& Normal)
    {
        FHitResult Side;
        if (!GetWorld()->LineTraceSingleByObjectType(Side,FVector(A.X,A.Y,A.Z)*100.,
              FVector(B.X,B.Y,B.Z)*100.,StaticObjects,Params)) return false;
        // Старт внутри преграды не доказывает свободный проход над гранью.
        if (Side.bStartPenetrating) { Where=A; Normal={}; return true; }
        const FVector P=Side.ImpactPoint*.01;
        Where={P.X,P.Y,P.Z};
        Normal={Side.ImpactNormal.X,Side.ImpactNormal.Y,Side.ImpactNormal.Z};
        return true;
    };
    const auto Bounds=PosadkaLineup::Layout(Variant);
    const auto& Pose=Body->GetRelativeTransform();
    const FQuat Bank=RoadRotation().Quaternion();
    for (int32 I=0;I<4;++I)
    {
        const auto Mount=WheelBase(I)+Shift[I];
        const FVector Bottom(Mount.X,I%2 ? Bounds.Extent.Y : -Bounds.Extent.Y,Bounds.CenterZ-Bounds.Extent.Z);
        const double Gap=Z+.01*(Bank.RotateVector(Pose.TransformPosition(Bottom)).Z-RoadZ[I]);
        const auto& P=Points[I];
        const double Stroke=Drive.RestStroke(((P.Height-Z)*100.-ProbeOffset[I].Z)/WorldUp,Shift[I].Z,P.Hit);
        const double Rise=Z+.01*(Attitude.RotateVector(Mount+FVector(0.,0.,Stroke)).Z-RoadZ[I]);
        const PosadkaDamage::SideKerb::Surface Side{
            {(Position.X+ProbeOffset[I].X)*.01,(Position.Y+ProbeOffset[I].Y)*.01,RoadZ[I]*.01},
            RoadNormal[I],Gap,Rise,Ride.Camber(I),Variant,{P.X,P.Y,0.}};
        Arches.SideSample(Drive,I,Side,ContactPatch[I] && !Inside[I],Spin[I],Input.Handbrake && I>=2,TraceSide);
    }
    uint32 Lost=0;
    if (Drive.Tyres.Mask)
        for (int32 K=0;K<4;++K)
            if (!Drive.Tyres.Bare(K)) Lost|=1u<<K;
    Arches.Step(Drive,Points,ContactPatch,Travel,Spin,Input.Handbrake);
    // На шаге отделения опора уже металлическая. Уточняем только ход
    // стойки, без второго импульса шасси и повторных лучей по дороге.
    for (int32 I=0;Lost && I<4;++I)
    {
        if (!(Lost&(1u<<I))) continue;
        if (!Drive.Tyres.Bare(I))
        {
            Lost&=~(1u<<I);
            // После Advance начинаем с новой высоты резины. Опору
            // на металл уточним ниже с новым наклоном и фазой вращения.
            // Повторно смешивать высоту из Ground с ободом нельзя.
            if (Drive.Tyres.Yielding(I))
                Points[I].Height=.01*RoadZ[I]-Drive.Tyres.Collapse(I)*Drive.Spec.WheelRadius;
        }
        else Points[I].Height=.01*(RoadZ[I]-WheelBase(I).Z+
                                   PosadkaTyres::MetalHeight(Drive.Tyres,Variant,I,Ride.Camber(I)));
    }
    for (int32 I=0;I<4;++I)
    {
        auto& W=Arches.Wheel[I];
        if (!(W.FrictionJ>0. || W.HotJ>0.)) continue;
        const bool Steel=PosadkaLineup::PressedDisc(Variant) && !Drive.Tyres.RimDesign[I/2];
        const double Level=W.SparkLevel(Steel,Asphalt[I],Drive.Wetness);
        if (Level>0.)
        {
            const FVector Site=Position+ProbeOffset[I];
            Bodies.Panels().ScrapeRim(Site.X*.01,Site.Y*.01,RoadZ[I]*.01,Drive.Vx,Drive.Vy,Level);
        }
    }
    if (Drive.Tyres.Impact>0.)
    {
        const auto C=PosadkaLineup::Layout(Variant);
        const bool Roof=FMath::Abs(Drive.Tyres.Angle)>2.6;
        const double Side=Drive.Tyres.Angle>0. ? 1. : -1.;
        const double Top=bRackFitted ? PosadkaNiva::RackTop*.01 : C.Parked.Z*.02;
        const FVector Point=Roof ? FVector(.24,0,Top) : FVector(-.14,Side*C.Extent.Y*.01,.81);
        const FVector Inward=Roof ? FVector(0,0,-1) : FVector(0,-Side,0);
        // На противоположных бортах направление касательной меняется.
        const double Slide=Roof ? FMath::Abs(Drive.Forward()) : Side*Drive.Forward();
        Crash(Point,Inward,Drive.Tyres.Impact,.65,Slide);
    }
    bGrounded = Ground.Count > 0 && Z <= Ground.Height + FMath::Min(.10,Drive.Rebound());
    Position.Z = Z * 100;
    const FQuat Tilt = RoadRotation().Quaternion();
    const double Vertical=FMath::Max(.1,Tilt.GetUpVector().Z);
    for (int32 I = 0; I < 4; ++I)
    {
        const FVector Mount=WheelBase(I);
        if (!Drive.Tyres.Overturned && !(Input.Handbrake && I >= 2))
        {
            const double Hub=Drive.HubSpeed(Points[I],Mount.Y*.01,Toe[I]);
            const double Speed=Drive.Tyres.SpinRate(I,Hub,Drive.Spec.WheelRadius);
            Spin[I] = std::remainder(Spin[I] + Arches.Wheel[I].Roll * Speed * PosadkaDrive::StepTime, 2.0 * UE_DOUBLE_PI);
        }
        const FVector Base=Position+Tilt.RotateVector(FVector(Mount.X+Shift[I].X,Mount.Y+Shift[I].Y,0.));
        Travel[I]=Drive.RestStroke((Points[I].Height*100-Base.Z)/Vertical,Shift[I].Z,Points[I].Hit);
        if (PosadkaTyres::RimPlane::Active(Drive.Tyres,I) && ContactPatch[I] &&
            !Drive.Tyres.Overturned && RimFloor[I].Z>.60)
        {
            // Наклон после Advance отличается от наклона при замере.
            // Учитываем обе полки и смещение относительно точки замера.
            const FVector& N=RimFloor[I];
            const double Along=FVector::DotProduct(Tilt.GetUpVector(),N);
            if (Along<=.60) continue;
            const double Radius=PosadkaTyres::RimPlane::AlongNormal(Drive.Tyres,Variant,I,
                HubNormal(I,Tilt,N),Spin[I]);
            const double Metal=PosadkaTyres::RimPlane::Stroke(Radius,RimFloor[I].PlaneDot(Base),Along,Mount.Z+Shift[I].Z);
            Travel[I]=PosadkaTyres::RimPlane::Support(Drive.Tyres,I,Travel[I],Metal);
            // Запоминаем только потерю радиуса. При ремонте нельзя вернуть
            // ход, который забрали перекос кузова или упор подвески.
            const double Full=Drive.RestStroke((RoadZ[I]-Base.Z)/Vertical,Shift[I].Z,true);
            SupportDrop[I]=FMath::Max(0.,Full-Travel[I]);
        }
    }
    // Сжатая до упора стойка поднимает кузов, не вдавливая колесо в асфальт.
    Position.Z+=Drive.ResolveStrokes(Travel)*Vertical;
    const auto& Early=Arches.BeforeHit;
    MoveSwept(Position,FVector(Drive.Vx,Drive.Vy,0)*(100.*PosadkaDrive::StepTime)+FVector(Early.X,Early.Y,0)*100.);
    if (Lost || Tread.Moving()) StepTread(Position,Lost);
    std::array<double,4> RimHits{},Slip{};
    for (int32 I=0;I<4;++I)
    {
        RimHits[I]=Arches.Wheel[I].RimImpulse;
        Slip[I]=Arches.Wheel[I].MetalSlip;
    }
    TyreAudio.Step(Drive.Tyres,Spin,ContactPatch,Drive.Spec.WheelRadius,RimHits,Slip);
}

void APosadkaCar::MoveSwept(FVector& Position, const FVector& Delta)
{
    if (Delta.IsNearlyZero()) return;
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_WorldStatic);
    Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
    Objects.AddObjectTypesToQuery(ECC_Pawn);
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaBody), false, this);
    const FQuat Rotation = RoadRotation().Quaternion();
    const FTransform BodyPose=Body->GetRelativeTransform();
    const FQuat ShapeRotation=Rotation*BodyPose.GetRotation();
    const auto& C=PosadkaLineup::Layout(Variant);
    const FVector Offset=Rotation.RotateVector(BodyPose.TransformPosition(FVector(0,0,C.CenterZ)));
    const FCollisionShape Shape = FCollisionShape::MakeBox(FVector(C.Extent.X,C.Extent.Y,C.Extent.Z));
    FVector Remaining = Delta;
    // Второй проход допускает скольжение вдоль стены и ловит следующее препятствие в углу.
    for (int32 Pass = 0; Pass < 2; ++Pass)
    {
        FVector Start = Position + Offset;
        FHitResult Hit;
        bool Blocked=GetWorld()->SweepSingleByObjectType(Hit,Start,Start+Remaining,ShapeRotation,Objects,Shape,Params)
            && Hit.ImpactNormal.Z<=.65;
        bool bRackStrike=false;
        if (bRackFitted)
        {
            // Проверяем багажник отдельно, иначе поднятая граница всего кузова
            // цепляет низкие перекрытия пустотой над капотом.
            using namespace PosadkaNiva;
            const FVector Centre(.5*(RackRear+RackFront),0,.5*(RackTop+RackBottom));
            const auto RackShape=FCollisionShape::MakeBox(FVector(.5*(RackFront-RackRear),RackSide,.5*(RackTop-RackBottom)));
            const FVector Roof=Position+Rotation.RotateVector(BodyPose.TransformPosition(Centre));
            FHitResult Strike;
            if (GetWorld()->SweepSingleByObjectType(Strike,Roof,Roof+Remaining,ShapeRotation,Objects,RackShape,Params)
                && Strike.ImpactNormal.Z<=.65 && (!Blocked || Strike.Time<Hit.Time))
            {
                Hit=Strike;
                bRackStrike=true;
                Start=Roof;
                Blocked=true;
            }
        }
        if (!Blocked)
        {
            Position += Remaining;
            return;
        }
        const FVector Normal = Hit.ImpactNormal.GetSafeNormal2D();
        if (Normal.IsNearlyZero()) return;
        Position += Remaining * Hit.Time + Normal * (Hit.bStartPenetrating ? Hit.PenetrationDepth + 0.5 : 0.5);
        const FVector Arm = (Hit.ImpactPoint - Position) * 0.01;
        auto* Civil=Cast<APosadkaCivilCar>(Hit.GetActor());
        if (Civil)
        {
            auto* Mode=GetWorld()->GetAuthGameMode<APosadkaMode>();
            auto* Other=Mode ? Mode->TrafficCar(Civil) : nullptr;
            if (Other)
            {
                PosadkaPair::Contact Pair;
                if (PosadkaPair::Resolve(Drive,VehicleIndex,{.01*Position.X,.01*Position.Y},*Other,Pair,
                                         {-Normal.X,-Normal.Y},Variant,Mode->PatrolVersion(Civil)))
                    StrikeTraffic(*Civil,Other->Type,Pair);
                // При расхождении Resolve не даёт импульс. До следующего Place у компонента
                // остаётся старая скорость, поэтому не обрабатываем его повторно как стену.
                Remaining=FVector::VectorPlaneProject(Remaining*(1.-Hit.Time),Normal);
                if (Remaining.IsNearlyZero()) return;
                continue;
            }
        }
        const FVector Surface=Civil ? Civil->VelocityAt(Hit.ImpactPoint)*.01 : FVector::ZeroVector;
        const double Closing=-((Drive.Vx-Surface.X)*Normal.X+(Drive.Vy-Surface.Y)*Normal.Y+
            Drive.YawRate*(Arm.X*Normal.Y-Arm.Y*Normal.X));
        if (Closing>1.5 && !Hit.bStartPenetrating)
        {
            // Боковые лучи различают плоскую стену, угол и тонкий столб.
            // Не используем габариты всего квартала как ширину контакта.
            const FVector Tangent(-Normal.Y,Normal.X,0);
            FVector Across=Tangent;
            double Width[2]{};
            FVector Centre=Hit.ImpactPoint;
            const auto* Component=Hit.GetComponent();
            const FVector Inward=BodyPose.InverseTransformVectorNoScale(Rotation.UnrotateVector(Normal));
            PosadkaImpact::HeightBand Band;
            PosadkaDamage::StrikeAxes Axes;
            if (Component && !Civil && !bRackStrike && std::abs(Inward.Y)>=.55 &&
                std::abs(Inward.Z)<=.35 && std::abs(Hit.ImpactNormal.Z)<=.35)
            {
                // Поднимаемся вдоль грани на метр по местной вертикали
                // даже на уклоне. Не объединяем соседние элементы квартала.
                const FVector Up=ShapeRotation.GetUpVector();
                const FVector Face=Hit.ImpactNormal;
                const FVector Along=Up-Normal*(FVector::DotProduct(Face,Up)/FVector::DotProduct(Face,Normal));
                const FVector Rise=Along*(100./FVector::DotProduct(Along,Up));
                const double Z=.01*BodyPose.InverseTransformPosition(Rotation.UnrotateVector(Centre-Position)).Z;
                const int Profile=PosadkaPanels::Profile(Variant,VehicleIndex);
                Band=PosadkaImpact::Measure(Z,.01*(C.CenterZ-C.Extent.Z),
                    std::max(.01*(C.CenterZ+C.Extent.Z),PosadkaPanels::Cut[Profile].Roof),[&](double Height)
                {
                    const FVector P=Centre+Rise*(Height-Z);
                    FHitResult Test;
                    return GetWorld()->LineTraceSingleByObjectType(Test,P+Normal*10.,P-Normal*10.,Objects,Params) &&
                        Test.GetComponent()==Component && FVector::DotProduct(Test.ImpactNormal,Face)>.90 &&
                        std::abs(FVector::DotProduct(Test.ImpactPoint-P,Normal))<5.;
                });
                if (Band.Half>0.)
                {
                    Centre+=Rise*(Band.Centre-Z);
                    // Боковые лучи остаются на одной высоте кузова при его крене.
                    Across=Tangent-Rise*(.01*FVector::DotProduct(Tangent,Up));
                    // Обе оси сохраняют измеренную длину. На наклонной
                    // грани это параллелограмм, нормализация срежет край.
                    const auto InBody=[&](const FVector& Axis)
                    {
                        const auto V=BodyPose.InverseTransformVectorNoScale(Rotation.UnrotateVector(Axis));
                        return PosadkaDamage::Point{V.X,V.Y,V.Z};
                    };
                    Axes={InBody(Across),InBody(Rise*.01)};
                }
            }
            if (Band.Half==0.) Centre.Z=FMath::Clamp(Centre.Z,Start.Z-39.,Start.Z+15.);
            for (int32 K=0;K<2;++K)
                for (double Depth : {22.,48.,88.,140.,190.})
                {
                    FHitResult Test;
                    const FVector P=Centre+Across*(K ? Depth : -Depth);
                    if (!GetWorld()->LineTraceSingleByObjectType(Test,P+Normal*24,P-Normal*31,Objects,Params) ||
                        (Band.Half>0. && (Test.GetComponent()!=Component ||
                            std::abs(FVector::DotProduct(Test.ImpactPoint-P,Normal))>=5.)) ||
                        FVector::DotProduct(Test.ImpactNormal,Normal)<.82) break;
                    Width[K]=Depth;
                }
            const double Span=Width[0]+Width[1];
            if (Span>0) Centre+=Across*((Width[1]-Width[0])*.5);
            FVector Contact=BodyPose.InverseTransformPosition(Rotation.UnrotateVector(Centre-Position))*.01;
            if (Band.Half>0.) Contact.Z=Band.Centre;
            Contact.X=FMath::Clamp(Contact.X,-2.14,2.16);
            Contact.Y=FMath::Clamp(Contact.Y,-.86,.86);
            const double Slide=(Drive.Vx-Surface.X)*Tangent.X+(Drive.Vy-Surface.Y)*Tangent.Y+
                Drive.YawRate*(Arm.X*Tangent.Y-Arm.Y*Tangent.X);
            const uint32 Key=Component ? Component->GetUniqueID() : 0;
            if (ImpactContacts.Accept(Key,{-Contact.Y,Contact.Z,Contact.X},
                                      {-Inward.Y,Inward.Z,Inward.X},Closing,Band.Half))
                Crash(Contact,Inward,Closing,Span>0 ? .005*Span+.17 : .18,Slide,Band.Half,Axes,&Position);
        }
        Drive.Impact(Normal.X, Normal.Y, Arm.X, Arm.Y,Surface.X,Surface.Y);
        Remaining = FVector::VectorPlaneProject(Remaining * (1.0 - Hit.Time), Normal);
        if (Remaining.IsNearlyZero()) return;
    }
}

// Оба пути встречи с экипажем используют ключ одной машины. Импульс
// Resolve уже приложен. Отфильтровываем только повтор того же смятия.
void APosadkaCar::StrikeTraffic(APosadkaCivilCar& Civil,int32 Model,const PosadkaPair::Contact& Pair)
{
    const auto& P=Pair.Player;
    const auto& B=Pair.Other;
    if (!ImpactContacts.AcceptPair(Civil.GetUniqueID(),Pair)) return;
    Crash(FVector(P.Point.Z,-P.Point.X,P.Point.Y),FVector(P.Normal.Z,-P.Normal.X,P.Normal.Y),
          P.Speed,Pair.Width,P.Slip);
    Civil.Strike(Bodies.Source(Model),B.Point,B.Normal,B.Speed,Pair.Width,B.Slip);
}

bool APosadkaCar::LoadMotor()
{
    const FString Folder = FPaths::ProjectContentDir() / TEXT("PosadkaData/runtime/fx");
    for (int32 I = 0; I < 15; ++I)
    {
        TArray<uint8> Bytes;
        const FString File = Folder / FString::Printf(TEXT("%s.pcm"), UTF8_TO_TCHAR(Mixer.Names[I]));
        if (!FFileHelper::LoadFileToArray(Bytes, *File) || Bytes.Num() < 64 || Bytes.Num() % 2 ||
            (I < 12 && I % 2 && Mixer.Clips[I - 1].size() != static_cast<size_t>(Bytes.Num() / 2)))
        {
            UE_LOG(LogTemp, Warning, TEXT("Posadka35: invalid PCM %s"), *File);
            return false;
        }
        Mixer.Clips[I].resize(Bytes.Num() / 2);
        FMemory::Memcpy(Mixer.Clips[I].data(), Bytes.GetData(), Bytes.Num());
    }
    // Старый пакет без шума воды остаётся пригодным для езды.
    const FString WetFile = Folder / TEXT("wtyre.pcm");
    TArray<uint8> WetBytes;
    if (FPaths::FileExists(WetFile) && FFileHelper::LoadFileToArray(WetBytes, *WetFile) &&
        WetBytes.Num() >= 64 && WetBytes.Num() % 2 == 0)
    {
        Mixer.WetTyre.resize(WetBytes.Num() / 2);
        FMemory::Memcpy(Mixer.WetTyre.data(), WetBytes.GetData(), WetBytes.Num());
    }
    return true;
}

void APosadkaCar::UpdateMotor()
{
    if (bSoundFailed || !IsLocallyControlled() || GetNetMode() == NM_DedicatedServer) return;
    const bool bStarting = !MotorWave;
    if (bStarting)
    {
        if (Mixer.Clips[0].empty() && !LoadMotor())
        {
            bSoundFailed = true;
            return;
        }
        MotorWave = NewObject<USoundWaveProcedural>(this);
        MotorWave->SetSampleRate(PosadkaDrive::Motor::Rate, false);
        MotorWave->NumChannels = 1;
        MotorWave->Duration = INDEFINITELY_LOOPING_DURATION;
        MotorAudio->SetSound(MotorWave);
    }
    // Запас 80 мс. Только игровой поток меняет параметры микшера.
    constexpr int32 Size = PosadkaDrive::Motor::Block;
    constexpr int32 TargetSamples = Size * 15;
    int16 Buffer[TargetSamples];
    const int32 Pending = FMath::Clamp(MotorWave->GetAvailableAudioByteCount() / 2, 0, TargetSamples);
    int32 Count = 0;
    while (Count + Pending < TargetSamples)
    {
        Mixer.Mix(Buffer + Count, Drive, bGrounded);
        Count += Size;
    }
    static_assert(PosadkaSound::TyreNoise::Rate==PosadkaDrive::Motor::Rate);
    static_assert(PosadkaSound::TyreNoise::Rate*PosadkaDrive::StepTime==PosadkaSound::TyreNoise::Samples);
    TyreAudio.Mix(Buffer,Count);
    ImpactAudio.Mix(Buffer, Count);
    if (Count) MotorWave->QueueAudio(reinterpret_cast<const uint8*>(Buffer), Count * static_cast<int32>(sizeof(int16)));
    if (bStarting) MotorAudio->Play();
}
