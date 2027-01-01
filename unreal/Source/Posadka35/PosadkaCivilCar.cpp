// Машина трафика получает положение на маршруте в метрах UE. Высоту и наклон
// определяет геометрия загруженного квартала под каждой из четырёх шин.
#include "PosadkaCivilCar.h"
#include "PosadkaCivilSuspension.h"
#include "PosadkaLineup.h"

#include "PosadkaCabin.h"
#include "PosadkaDynamics.h"
#include "PosadkaFactoryWheel.h"
#include "PosadkaTraffic.h"
#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include <algorithm>
#include <cmath>

namespace PosadkaCivil
{
static UStaticMesh* Model(const FString& Key)
{
    const FString Path = FString::Printf(TEXT("/Game/Posadka/Meshes/SM_%s.SM_%s"), *Key, *Key);
    return LoadObject<UStaticMesh>(nullptr, *Path);
}

// В пяти штатных кузовах те же два рассеивателя, что и у модулей «Сарая».
// Проверяем имя слота из PosadkaBake, а не только порядок секций меша.
static UMaterialInstanceDynamic* Lens(UStaticMeshComponent* Shell, int32 Id)
{
    const auto& Slots = Shell->GetStaticMesh()->GetStaticMaterials();
    for (int32 I=0; I<Slots.Num(); ++I)
    {
        const FName Slot(*FString::Printf(TEXT("MI_%d_%d"), Id, I));
        if (Slots[I].MaterialSlotName!=Slot) continue;
        if (auto* Existing=Cast<UMaterialInstanceDynamic>(Shell->GetMaterial(I))) return Existing;
        return Shell->CreateDynamicMaterialInstance(I);
    }
    return nullptr;
}

}

APosadkaCivilCar::APosadkaCivilCar()
{
    PrimaryActorTick.bCanEverTick = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Chassis")));
    const auto Part = [this](FName Name,USceneComponent* Parent=nullptr)
    {
        auto* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Mesh->SetupAttachment(Parent ? Parent : GetRootComponent());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        return Mesh;
    };
    Body = Part(TEXT("Body"));
    const FName PiecesNames[]={TEXT("Hood"),TEXT("FrontBumper"),TEXT("RearBumper"),TEXT("UnderHood"),
                               TEXT("LeftLamp"),TEXT("RightLamp"),TEXT("Grille"),TEXT("LeftWing"),TEXT("RightWing"),
                               TEXT("DoorFL"),TEXT("DoorFR"),TEXT("DoorRL"),TEXT("DoorRR"),TEXT("Boot")};
    static_assert(UE_ARRAY_COUNT(PiecesNames)==UE_ARRAY_COUNT(Pieces));
    for (int32 I=0;I<int32(UE_ARRAY_COUNT(Pieces));++I)
    {
        Pieces[I]=Part(PiecesNames[I],Body);
        Pieces[I]->SetVisibility(false);
        Pieces[I]->SetBoundsScale(1.9f);
    }
    Motorist = Part(TEXT("Motorist"));
    Motorist->SetCullDistance(9000.f);
    Steering=Part(TEXT("Steering"),Body);
    Steering->SetCullDistance(9000.f);
    const FName Names[] = {TEXT("FL"), TEXT("FR"), TEXT("RL"), TEXT("RR")};
    for (int32 I=0; I<4; ++I) Wheels[I] = Part(Names[I]);

    Obstacle = CreateDefaultSubobject<UBoxComponent>(TEXT("Obstacle"));
    Obstacle->SetupAttachment(GetRootComponent());
    Obstacle->SetHiddenInGame(true);
    Obstacle->SetGenerateOverlapEvents(false);
    Obstacle->SetCanEverAffectNavigation(false);
    Obstacle->CanCharacterStepUpOn = ECB_No;
    Obstacle->SetCollisionObjectType(ECC_WorldDynamic);
    Obstacle->SetCollisionResponseToAllChannels(ECR_Ignore);
    Obstacle->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
    Obstacle->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
    Obstacle->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block); // Камера машины игрока.
    Obstacle->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Block);
    Obstacle->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    for (int32 I=0; I<2; ++I)
    {
        auto* Beam = CreateDefaultSubobject<USpotLightComponent>(I ? TEXT("RightBeam") : TEXT("LeftBeam"));
        Beam->SetupAttachment(Body);
        Beam->SetMobility(EComponentMobility::Movable);
        Beam->SetIntensityUnits(ELightUnits::Lumens);
        Beam->SetLightColor(FLinearColor(1.f,.84f,.61f));
        Beam->SetOuterConeAngle(25.f);
        Beam->SetInnerConeAngle(11.f);
        Beam->SetSourceRadius(7.f);
        Beam->SetAttenuationRadius(2700.f);
        Beam->SetCastShadows(false);
        Beam->SetVisibility(false);
        Beams[I] = Beam;
    }
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
}

bool APosadkaCivilCar::Build(const TSharedPtr<FJsonObject>& Config)
{
    Hide();
    ClearDamage();
    Radius = 0.;
    FString Key;
    double Tyre = 0.;
    const TArray<TSharedPtr<FJsonValue>>* Corners = nullptr;
    if (!Config || !Config->TryGetStringField(TEXT("body"),Key) ||
        !Config->TryGetNumberField(TEXT("radius"),Tyre) || !(Tyre>10. && Tyre<60.) ||
        !Config->TryGetArrayField(TEXT("wheels"),Corners) || Corners->Num()!=4) return false;
    UStaticMesh* Shell = PosadkaCivil::Model(Key);
    const FString PanelKey=FString::Printf(TEXT("panel_%s_"),*Key);
    UStaticMesh* Dense = PosadkaCivil::Model(PanelKey+TEXT("0"));
    // Для 2110 ДПС экспортируется только кузов. Посадка у «Партнёра» общая с ним.
    UStaticMesh* Person = PosadkaCivil::Model(Key==TEXT("dps") ? FString(TEXT("driver_partner")) :
        FString(TEXT("driver_"))+Key);
    const int32 ModelIndex=PosadkaFleet::SplitIndex(TCHAR_TO_UTF8(*Key));
    UStaticMesh* Column=PosadkaCivil::Model(PosadkaLineup::Samara(ModelIndex) && !Config->HasField(TEXT("localOverride")) ?
        TEXT("samara_steering") : TEXT("saray_steering"));
    if (!Shell || !Dense || !Person || !Column || !ModelIndex) return false;
    // После разрезания номера могут целиком уйти на крышку багажника,
    // стёкла — на двери, а рассеиватели — на отдельные фары.
    TSet<UMaterialInterface*> PanelMaterials;
    for (int32 I=0;I<int32(UE_ARRAY_COUNT(Pieces));++I)
    {
        auto* Detail=PosadkaCivil::Model(PanelKey+FString::FromInt(I+1));
        if (!Detail || Detail->GetStaticMaterials().IsEmpty()) return false;
        for (const auto& Slot:Detail->GetStaticMaterials())
        {
            if (!Slot.MaterialInterface || !Slot.MaterialInterface->GetName().StartsWith(TEXT("MI_Crash_"))) return false;
            PanelMaterials.Add(Slot.MaterialInterface);
        }
        Pieces[I]->SetStaticMesh(Detail);
    }
    // Старый .uasset уже содержит неподвижный руль, к нему нельзя добавлять второй.
    const auto& Slots=Shell->GetStaticMaterials();
    const auto& Detailed=Dense->GetStaticMaterials();
    if (!Slots.IsValidIndex(1) || !Detailed.IsValidIndex(1) ||
        Detailed[1].MaterialSlotName!=Slots[1].MaterialSlotName ||
        Slots[1].MaterialSlotName!=FName(UTF8_TO_TCHAR(PosadkaFleet::SplitName())))
    {
        UE_LOG(LogTemp,Error,TEXT("SM_%s: steering split missing. Run Prepare.ps1 again."),*Key);
        return false;
    }
    // Материалы неподвижной части должны присутствовать в цельном кузове.
    for (const auto& DenseSlot:Detailed)
    {
        if (!DenseSlot.MaterialInterface || DenseSlot.MaterialInterface->GetName()==TEXT("MI_Crash_3") ||
            !Slots.ContainsByPredicate([&](const auto& Slot){ return Slot.MaterialInterface==DenseSlot.MaterialInterface; }))
            return false;
        PanelMaterials.Add(DenseSlot.MaterialInterface);
    }
    const auto& Layout=PosadkaLineup::Layout(ModelIndex);
    const bool Imported=Config->HasField(TEXT("localOverride"));
    UStaticMesh* Rims[4]{};
    for (int32 I=0; I<4; ++I)
    {
        const TSharedPtr<FJsonObject>* Wheel = nullptr;
        const TArray<TSharedPtr<FJsonValue>>* Mount = nullptr;
        FString Id;
        const auto& Entry = (*Corners)[I];
        if (!Entry || !Entry->TryGetObject(Wheel) || !*Wheel || !(*Wheel)->TryGetStringField(TEXT("model"),Id) ||
            !(*Wheel)->TryGetArrayField(TEXT("position"),Mount) || Mount->Num()!=3) return false;
        for (int32 K=0; K<3; ++K)
            if (!(*Mount)[K] || !(*Mount)[K]->TryGetNumber(Rest[I][K])) return false;
        if (Rest[I].ContainsNaN() || Rest[I].X*(I<2 ? 1. : -1.)<50. ||
            Rest[I].Y*(I%2 ? 1. : -1.)<30. || FMath::Abs(Rest[I].Z-Tyre)>2.) return false;
        if (!Imported && PosadkaLineup::CustomHubs(ModelIndex))
        {
            const auto Hub=PosadkaLineup::Hub(I,ModelIndex);
            Rest[I]=FVector(Hub.X,Hub.Y,Hub.Z);
        }
        Rims[I] = PosadkaCivil::Model(Id);
        if (!Rims[I]) return false;
        // LoadObject переиспользует общий ресурс. Ссылку удерживаем до
        // смены модели, чтобы при первом ударе не обращаться к диску.
        BrakeMeshes[I]=nullptr;
        if (!Imported)
        {
            const auto KeyBrake=PosadkaFactory::Brake(Layout.Id,I);
            BrakeMeshes[I]=PosadkaCivil::Model(UTF8_TO_TCHAR(KeyBrake.c_str()));
            if (!BrakeMeshes[I]) return false;
        }
    }
    // В свободном потоке обходится без WPO. Обе сетки и материалы обычного
    // кузова держим загруженными, чтобы ничего не читать с диска при ударе.
    TrafficPaint.Reset();
    for (int32 I=0; I<Slots.Num(); ++I)
    {
        UMaterialInterface* Source=Slots[I].MaterialInterface;
        FString Id=Source ? Source->GetName() : FString();
        if (!Id.RemoveFromStart(TEXT("MI_Crash_")) || !Id.IsNumeric() || !PanelMaterials.Contains(Source))
        {
            UE_LOG(LogTemp,Error,TEXT("SM_%s: outdated body material in slot %d. Run Prepare.ps1 again."),*Key,I);
            return false;
        }
        const FString Path=FString::Printf(TEXT("/Game/Posadka/Materials/MI_%s.MI_%s"),*Id,*Id);
        auto* Original=LoadObject<UMaterialInterface>(nullptr,*Path);
        if (!Original) return false;
        TrafficPaint.Add(Original);
    }
    // До удара ручник уже в цельном салоне. Показываем отдельную
    // неподвижную деталь только вместе с разрезанной основой.
    if (BrakeLever)
    {
        BrakeLever->DestroyComponent();
        BrakeLever=nullptr;
    }
    if (ModelIndex==PosadkaLineup::Torp && Dense->FindSocket(TEXT("P35Handbrake")))
    {
        auto* Lever=PosadkaCivil::Model(TEXT("torp_handbrake"));
        if (!Lever) return false;
        BrakeLever=NewObject<UStaticMeshComponent>(this);
        BrakeLever->SetMobility(Body->Mobility);
        BrakeLever->SetupAttachment(Body);
        BrakeLever->SetStaticMesh(Lever);
        BrakeLever->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        BrakeLever->SetVisibility(false);
        BrakeLever->RegisterComponent();
    }
    TrafficMesh=Shell;
    DriveMesh=Dense;
    Variant=VehicleIndex=ModelIndex;
    if (!SetPanels(TrafficMesh,TrafficPaint)) return false;
    for (int32 I=0; I<TrafficPaint.Num(); ++I) TrafficPaint[I]=Body->GetMaterial(I);
    Motorist->SetStaticMesh(Person);
    const auto& Seat=PosadkaFleet::Cabin(ModelIndex).Driver;
    Motorist->SetRelativeLocation(FVector(Layout.Driver.X-Seat.X,0.,Layout.Driver.Z-Seat.Z));
    Steering->SetStaticMesh(Column);
    SteeringPivot=FVector(Layout.Pivot.X,Layout.Pivot.Y,Layout.Pivot.Z);
    for (int32 I=0; I<4; ++I)
    {
        Wheels[I]->SetStaticMesh(Rims[I]);
        SetWheel(I,Rest[I],0.,0.);
    }
    const FBox Bounds = Shell->GetBoundingBox();
    // Зеркала не входят в сплошной объём. Учитываем разные свесы кузовов.
    const double Width = FMath::Max(Rest[1].Y,Rest[3].Y)+14.;
    BoxCenter=FVector(Bounds.GetCenter().X,0,Bounds.Max.Z*.5);
    BoxHalf=FVector(Bounds.GetExtent().X,Width,Bounds.Max.Z*.5);
    Obstacle->SetRelativeLocation(BoxCenter);
    Obstacle->SetBoxExtent(BoxHalf,false);
    for (int32 I=0; I<2; ++I)
    {
        const double Side = I ? 1. : -1.;
        LampBase[I]=FVector(Bounds.Max.X+2.,Side*Layout.Light.Y,Layout.Light.Z);
        Beams[I]->SetRelativeLocationAndRotation(LampBase[I],
                                                FRotator(-3.1,Side*4.,0));
    }
    Radius = Tyre;
    return true;
}

bool APosadkaCivilCar::SetPanels(UStaticMesh* Model,const TArray<UMaterialInterface*>& Materials)
{
    if (!Model || Materials.Num()!=Model->GetStaticMaterials().Num()) return false;
    for (int32 I=Materials.Num(); I<Body->GetNumMaterials(); ++I) Body->SetMaterial(I,nullptr);
    Body->SetStaticMesh(Model);
    if (BrakeLever) BrakeLever->SetVisibility(Model==DriveMesh);
    for (int32 I=0; I<Materials.Num(); ++I) Body->SetMaterial(I,Materials[I]);
    Body->SetBoundsScale(Model==DriveMesh ? 1.6f : 1.f);
    HeadLens[0]=PosadkaCivil::Lens(Model==DriveMesh ? Pieces[4] : Body,3);
    HeadLens[1]=Model==DriveMesh ? PosadkaCivil::Lens(Pieces[5],3) : HeadLens[0];
    TailLens=PosadkaCivil::Lens(Body,4);
    const int32 Previous=LensMask;
    LensMask=-1;
    BeamPower=-1.f;
    if (bPlaced && Previous>=0) Lights((Previous&1)!=0,(Previous&2)!=0);
    return HeadLens[0] && HeadLens[1] && TailLens;
}

void APosadkaCivilCar::Hide()
{
    if (!bPlaced) return;
    bPlaced = false;
    WorldVelocity = FVector::ZeroVector;
    AngularSpeed=0.;
    SetActorEnableCollision(false);
    SetActorHiddenInGame(true);
    for (auto* Beam : Beams) Beam->SetVisibility(false);
    BeamPower = 0.f;
}

FVector APosadkaCivilCar::VelocityAt(const FVector& WorldPoint) const
{
    const FVector Arm=WorldPoint-GetActorLocation();
    return WorldVelocity+FVector(-Arm.Y,Arm.X,0)*AngularSpeed;
}

void APosadkaCivilCar::Lights(bool Night, bool Brake)
{
    const int32 Mask = (Night ? 1 : 0) | (Brake ? 2 : 0);
    if (Mask!=LensMask)
    {
        static const FName Emission(TEXT("Emission"));
        for (int32 I=0;I<2;++I)
            if (HeadLens[I]) HeadLens[I]->SetScalarParameterValue(Emission,Night && !LostLight[I] ? 840.f : 0.f);
        if (TailLens) TailLens->SetScalarParameterValue(Emission,Brake ? 285.f : Night ? 64.f : 0.f);
        LensMask = Mask;
    }
    // Вдали остаются светящиеся рассеиватели без расходов на динамические конусы.
    float Power = 0.f;
    if (Night)
    {
        auto* PC = GetWorld()->GetFirstPlayerController();
        const auto* Target = PC ? PC->GetViewTarget() : nullptr;
        const double Range = Target ? FVector::Dist(Target->GetActorLocation(),GetActorLocation()) : 0.;
        Power = 750.f*float(1.-PosadkaDrive::Smooth(4000.,6500.,Range));
    }
    if ((Power>0.f)==(BeamPower>0.f) && FMath::Abs(Power-BeamPower)<1.f) return;
    for (int32 I=0;I<2;++I)
    {
        if (Power>0.f) Beams[I]->SetIntensity(Power);
        Beams[I]->SetVisibility(Power>0.f && !LostLight[I]);
    }
    BeamPower = Power;
}

void APosadkaCivilCar::SetWheel(int32 I,const FVector& Hub,double Angle,double Spin)
{
    WheelAngle[I]=Angle;
    const FQuat Turn(FVector::UpVector,Angle);
    Wheels[I]->SetRelativeLocationAndRotation(Hub,Turn*FQuat(FVector::RightVector,Spin));
    if (Brakes[I]) Brakes[I]->SetRelativeLocationAndRotation(Hub,Turn);
}

bool APosadkaCivilCar::Place(const PosadkaTraffic::Pose& State, bool Night, float Dt)
{
    if (Radius<=0. || !FMath::IsFinite(State.X) || !FMath::IsFinite(State.Y) ||
        !FMath::IsFinite(State.Heading) || !FMath::IsFinite(State.Speed) ||
        !FMath::IsFinite(State.Distance) || !FMath::IsFinite(State.Steer) ||
        (State.Wreck && (!FMath::IsFinite(State.SlideX) || !FMath::IsFinite(State.SlideY) ||
                         !FMath::IsFinite(State.Spin))))
    {
        Hide();
        return false;
    }

    FVector Origin(State.X*100.,State.Y*100.,0.);
    const FQuat Heading(FVector::UpVector,State.Heading);
    const bool bNear = bPlaced && Dt>0 && FVector::DistSquared2D(Origin,GetActorLocation())<500.*500.;
    // Весь экспортированный дорожный рельеф в пределах -427…+435 см.
    // После первого попадания короткий луч проходит под козырьками и проводами.
    const double Z = bNear ? GetActorLocation().Z : 0.;
    const FVector Probe(0,0,bNear ? 55. : 500.);
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaCivilTyre),true,this);
    const FCollisionObjectQueryParams Static(ECC_WorldStatic);
    PosadkaDrive::Contact Contacts[4]{};
    double Heights[4]{};
    int32 Count = 0;
    for (int32 I=0; I<4; ++I)
    {
        const FVector P=Rest[I]+Shift[I];
        const FVector Mount = Origin + Heading.RotateVector(FVector(P.X,P.Y,Z));
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByObjectType(Hit,Mount+Probe,Mount-Probe,Static,Params) ||
            Hit.ImpactNormal.Z<.60) continue;
        Heights[Count++] = Hit.ImpactPoint.Z*.01;
        Contacts[I] = {P.X*.01,P.Y*.01,Hit.ImpactPoint.Z*.01,true};
    }
    // Сохраняем реальную высоту бордюра, но не ставим одно колесо на ограду.
    if (Count>=3)
    {
        std::sort(Heights,Heights+Count);
        const double Median = .5*(Heights[(Count-1)/2]+Heights[Count/2]);
        for (auto& C : Contacts) C.Hit = C.Hit && FMath::Abs(C.Height-Median)<.45;
    }
    const PosadkaDrive::Road Surface(Contacts,Pitch,Roll);
    if (Surface.Count<3)
    {
        Hide();
        return false;
    }

    const double Follow = bNear ? 1.-FMath::Exp(-20.*Dt) : 1.;
    Pitch += (Surface.Pitch-Pitch)*Follow;
    Roll += (Surface.Roll-Roll)*Follow;
    const FRotator Attitude(FMath::RadiansToDegrees(Pitch),FMath::RadiansToDegrees(State.Heading),
                            FMath::RadiansToDegrees(Roll));
    const FQuat Frame = Attitude.Quaternion();
    const double Vertical = Frame.GetUpVector().Z;
    Origin.Z = Surface.Height*100.;
    // Центры из world.json уже учитывают 4 мм обжатия. Неровность под
    // каждым колесом отрабатывает подвеска, после упора поднимается кузов.
    const auto Resolve=[&]()
    {
        PosadkaCivil::WheelProbe Samples[4];
        for (int32 I=0; I<4; ++I)
        {
            const FVector P=Rest[I]+Shift[I];
            const double Height=Frame.RotateVector(FVector(P.X,P.Y,0)).Z;
            Samples[I]={Contacts[I].Height*100.,Height,Shift[I].Z,Contacts[I].Hit};
        }
        return PosadkaCivil::FitSuspension(Samples,Surface.Height*100.,Vertical);
    };
    auto Support=Resolve();
    Origin.Z+=Support.Lift*Vertical;
    SetActorLocationAndRotation(Origin,Frame);
    // Длина маршрута измерена в плане. На склоне сохраняем скорость XY симулятора.
    AngularSpeed=State.Wreck ? State.Spin : 0.;
    if (State.Wreck)
    {
        const FVector Up=Frame.GetUpVector();
        WorldVelocity=FVector(State.SlideX,State.SlideY,0)*100.;
        WorldVelocity.Z=-FVector::DotProduct(WorldVelocity,Up)/Vertical;
    }
    else WorldVelocity = Heading.RotateVector(FVector(1,0,FMath::Tan(Pitch)))*(State.SignedSpeed()*100.);

    // Свободные детали остаются в координатах мира и после остановки.
    if (IsDamaged())
    {
        StepPanels(FMath::Clamp(double(Dt),0.,.1));
        // На тех же отметках дороги пересчитываем и ход, и общий упор.
        // Смещение стойки может как приподнять, так и разгрузить кузов.
        const double PreviousLift=Support.Lift;
        Support=Resolve();
        if (FMath::Abs(Support.Lift-PreviousLift)>1.e-8)
        {
            Origin.Z=Surface.Height*100.+Support.Lift*Vertical;
            SetActorLocation(Origin);
            // Перепривязываем свободные детали в мире без нового шага физики.
            if (IsDamaged()) StepPanels(0.);
        }
    }

    const double Axle = Rest[0].X-Rest[2].X;
    const auto& BasePivot=PosadkaFleet::Cabin(0).Pivot;
    const FQuat SteeringTurn(FVector(-FMath::Cos(.42),0,-FMath::Sin(.42)),3.2*State.Steer);
    const FVector Offset=SteeringPivot-SteeringTurn.RotateVector(FVector(BasePivot.X,BasePivot.Y,BasePivot.Z));
    Steering->SetRelativeLocationAndRotation(Offset,SteeringTurn);
    const double Spin = std::remainder(State.Distance*100./Radius,2.*UE_DOUBLE_PI);
    const double Sin = FMath::Sin(State.Steer), Cos = FMath::Cos(State.Steer);
    const double Fast = PosadkaDrive::Smooth(3.,15.,FMath::Abs(State.Speed));
    for (int32 I=0; I<4; ++I)
    {
        double Angle = 0.;
        if (I<2)
        {
            const double Inner = FMath::Atan2(Axle*Sin,Axle*Cos-Rest[I].Y*Sin);
            Angle = FMath::Clamp(Inner+(State.Steer-Inner)*Fast,-.62,.62);
        }
        RoadZ[I]=Contacts[I].Height*100.;
        ContactPatch[I]=Support.Contact[I];
        const FVector Hub = Rest[I]+Shift[I]+FVector(0,0,Support.Travel[I]);
        SetWheel(I,Hub,Angle+Toe[I],Spin);
    }
    if (!bPlaced)
    {
        SetActorHiddenInGame(false);
        SetActorEnableCollision(true);
        bPlaced = true;
    }
    Lights(Night,State.Brake);
    return true;
}
