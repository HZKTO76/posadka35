// Экипажи ДПС используют подвеску, свет и контакт кузовов дорожного потока.
// Индекс варианта кузова не попадает в массив семи физических моделей.
#include "PosadkaMode.h"
#include "PosadkaPursuit.h"
#include "PosadkaPair.h"
#include "PosadkaLineup.h"
#include "PosadkaFactoryWheel.h"
#include "PosadkaCar.h"
#include "PosadkaCivilCar.h"
#include "PosadkaWalker.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Dom/JsonValue.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace PosadkaPursuit
{
static UStaticMesh* LoadPatrol(const FString& Asset)
{
    const FString Path=FString::Printf(TEXT("/Game/Posadka/Meshes/SM_%s.SM_%s"),*Asset,*Asset);
    return LoadObject<UStaticMesh>(nullptr,*Path);
}

// У донора колесо цельное. На 21213 шина и диск с пятью гайками
// наследуют общий поворот и масштаб при ходе подвески и повреждениях.
static bool FitNivaWheel(APosadkaCivilCar* Unit,UStaticMeshComponent* Wheel,int32 Corner)
{
    const auto TyreId=PosadkaFactory::Part(true,Corner);
    const auto RimId=PosadkaNiva::Rim(Corner,PosadkaFactory::Diameter(true));
    auto* Tyre=LoadPatrol(UTF8_TO_TCHAR(TyreId.c_str()));
    auto* Steel=LoadPatrol(UTF8_TO_TCHAR(RimId.c_str()));
    if (!Tyre || !Steel || !Wheel->SetStaticMesh(Tyre)) return false;
    auto* Rim=NewObject<UStaticMeshComponent>(Unit);
    if (!Rim) return false;
    Rim->SetupAttachment(Wheel);
    Rim->SetMobility(EComponentMobility::Movable);
    Rim->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Rim->SetGenerateOverlapEvents(false);
    Rim->SetCanEverAffectNavigation(false);
    if (!Rim->SetStaticMesh(Steel)) return false;
    Rim->RegisterComponent();
    return Rim->IsRegistered();
}

static UMaterialInstanceDynamic* Lens(UStaticMeshComponent* Mesh,int Section)
{
    if (!Mesh || !Mesh->GetStaticMesh()) return nullptr;
    const auto& Slots=Mesh->GetStaticMesh()->GetStaticMaterials();
    for (int32 I=0;I<Slots.Num();++I)
        if (Slots[I].MaterialSlotName==FName(*FString::Printf(TEXT("MI_%d_%d"),Section,I)))
        {
            if (auto* D=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(I))) return D;
            return Mesh->CreateDynamicMaterialInstance(I);
        }
    return nullptr;
}

static void AddBar(APosadkaCivilCar* Unit,int PatrolModel)
{
    for (int Side:{-1,1})
    {
        auto* Light=NewObject<UPointLightComponent>(Unit);
        Light->SetupAttachment(Unit->GetRootComponent());
        Light->SetRelativeLocation(FVector(PatrolModel==18 ? -20. : -8.,Side*37.,PatrolModel==18 ? 177. : PatrolModel==19 ? 159. : 162.));
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetLightColor(Side<0 ? FLinearColor(.01f,.1f,1.f) : FLinearColor(1.f,.008f,.004f));
        Light->SetSourceRadius(9.f);
        Light->SetAttenuationRadius(520.f);
        Light->SetCastShadows(false);
        Light->SetVisibility(false);
        Light->ComponentTags.Add(FName(TEXT("PatrolBeacon")));
        Light->RegisterComponent();
    }
}

static void Flash(APosadkaCivilCar* Unit,UStaticMeshComponent* Shell,double Seconds,int I,bool Night,Duty Role,bool Released)
{
    // Перехват — частая двойная вспышка. В поиске одиночная с длинной паузой.
    const double Period=Role==Duty::Search ? .64 : Role==Duty::Intercept ? .29 : .36;
    const double Phase=std::fmod(Seconds+I*.157,Period*2.);
    const double Pulse=std::fmod(Phase,Period);
    const bool On=!Released && (Pulse<.095 || (Role!=Duty::Search && Pulse>.145 && Pulse<.23));
    TInlineComponentArray<UPointLightComponent*> Lights(Unit);
    for (auto* Light:Lights)
    {
        if (!Light->ComponentHasTag(FName(TEXT("PatrolBeacon")))) continue;
        // Прикрытие предупреждает одновременно обеими половинами балки.
        const bool Active=On && (Role==Duty::Cover || (Light->GetRelativeLocation().Y<0)==(Phase<Period));
        if (Active) Light->SetIntensity(Night ? 1550.f : 3600.f);
        if (Light->IsVisible()!=Active) Light->SetVisibility(Active);
    }
    if (auto* Bar=Lens(Shell,26)) Bar->SetScalarParameterValue(TEXT("Emission"),On ? (Night ? 90.f : 270.f) : 0.f);
}
}

PosadkaTraffic::Pose* APosadkaMode::PatrolCar(APosadkaCivilCar* Civil)
{
    if (!Civil) return nullptr;
    const int32 I=Patrols.IndexOfByKey(Civil);
    if (I==INDEX_NONE || !Pursuit.Units[I].Active()) return nullptr;
    return &Pursuit.Units[I].Car;
}

void APosadkaMode::UpdatePursuit(float Dt,bool Restart)
{
    using PosadkaPursuit::Chase;
    using PosadkaTraffic::Pose;
    using PosadkaTraffic::Occupant;
    if (Restart || bGarage)
    {
        Pursuit.Reset();
        for (auto* Unit:Patrols) if (Unit)
        {
            Unit->Hide();
            Unit->ClearDamage();
        }
    }
    if (bGarage || !Car || !Driver || !Data || GetWorld()->IsPaused()) return;
    if (Patrols.IsEmpty()) Patrols.SetNumZeroed(Chase::Capacity);
    // GoToStart выполняется перед открытием мастерской. Дождёмся первого кадра на дороге.
    if (bPendingStars && !Restart && Dt>0.)
    {
        bPendingStars=false;
        int32 Level=0;
        if (!EscapeOrder.Active() && !LineOrder.Active() && !Pursuit.BankActive() && FParse::Value(FCommandLine::Get(),TEXT("Stars="),Level)) Pursuit.SetStars(Level);
    }


    const auto BodyAt=[](const AActor* Actor,bool Foot)
    {
        const FVector P=Actor->GetActorLocation()*.01,V=Actor->GetVelocity()*.01;
        return Occupant{P.X,P.Y,FMath::DegreesToRadians(Actor->GetActorRotation().Yaw),V.X,V.Y,Foot};
    };
    auto Player=BodyAt(Car,false);
    const auto Size=PosadkaLineup::Layout(Variant);
    Player.HalfLength=Size.TrafficLength;
    Player.HalfWidth=Size.TrafficWidth;
    const auto Foot=Walker ? BodyAt(Walker,true) : Occupant{};
    const auto WeatherNow=Weather.Read();
    PosadkaPursuit::World Scene;
    const auto Waiting=IsValid(Companion) ? BodyAt(Companion,true) : Occupant{};
    if (IsValid(Companion)) Scene.Companion=&Waiting;
    Scene.Context=this;
    Scene.OnCamera=[](void* Context,const Pose& P)
    {
        auto* Mode=static_cast<APosadkaMode*>(Context);
        auto* PC=Mode->Driver;
        int32 W=0,H=0;
        PC->GetViewportSize(W,H);
        if(W<=0 || H<=0) return true;
        FVector2D Pixel;
        const FVector Centre(P.X*100.,P.Y*100.,Mode->Car->GetActorLocation().Z+95.);
        if(!PC->ProjectWorldLocationToScreen(Centre,Pixel)) return false;
        // Запас на габарит, высоту профиля дороги и поворот камеры.
        return Pixel.X>-.16*W && Pixel.X<1.16*W && Pixel.Y>-.25*H && Pixel.Y<1.25*H;
    };
    if (!Restart && Dt>0 && !EscapeOrder.Active() && !LineOrder.Active() && Driver->WasInputKeyJustPressed(EKeys::F6))
        Pursuit.CycleStars(Scene);
    Scene.Guide=[](void* Context,const Pose& P,Pose& Aim,double& Goal,double Wet)
    {
        static_cast<APosadkaMode*>(Context)->Roadblock.Guide(P,Aim,Goal,Wet);
    };
    Scene.Hidden=[](void* Context,int I,const Occupant& Goal)
    {
        auto* Mode=static_cast<APosadkaMode*>(Context);
        auto* Unit=Mode->Patrols[I];
        if (!Unit || Unit->IsHidden()) return true;
        FVector To=Goal.Foot && Mode->Walker ? Mode->Walker->GetActorLocation() :
            Mode->Car->GetActorLocation()+FVector(0,0,90);
        return Mode->GetWorld()->LineTraceTestByObjectType(Unit->GetActorLocation()+FVector(0,0,118),To,
            FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(SCENE_QUERY_STAT(PatrolSight),false,Unit));
    };
    Scene.CanPark=[](void* Context,const Pose& Lane,const Pose& Spot)
    {
        auto* Mode=static_cast<APosadkaMode*>(Context);
        if (Mode->Roadblock.Barrier(Lane,Spot)) return false;
        const FCollisionObjectQueryParams Static(ECC_WorldStatic);
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(PatrolPost),true);
        const auto Ground=[&](const Pose& P,FHitResult& Hit)
        {
            return Mode->GetWorld()->LineTraceSingleByObjectType(Hit,FVector(P.X*100.,P.Y*100.,500.),
                FVector(P.X*100.,P.Y*100.,-500.),Static,Query) && Hit.ImpactNormal.Z>.91;
        };
        FHitResult Road,Edge;
        if (!Ground(Lane,Road) || !Ground(Spot,Edge) || FMath::Abs(Road.ImpactPoint.Z-Edge.ImpactPoint.Z)>24.)
            return false;
        return !Mode->GetWorld()->OverlapAnyTestByObjectType(Edge.ImpactPoint+FVector(0,0,95),
            FQuat(FVector::UpVector,Spot.Heading),Static,FCollisionShape::MakeBox(FVector(237,104,68)),Query);
    };
    Scene.Blocked=[](void* Context,int I,const Pose& From,const Pose& To)
    {
        auto* Mode=static_cast<APosadkaMode*>(Context);
        if (Mode->Roadblock.Barrier(From,To)) return true;
        auto* Unit=Mode->Patrols[I];
        if (!Unit || Unit->IsHidden()) return false;
        const double Z=Unit->GetActorLocation().Z+Unit->BoxCenter.Z;
        FHitResult Hit;
        return Mode->GetWorld()->SweepSingleByObjectType(Hit,
            FVector(From.X*100.,From.Y*100.,Z),FVector(To.X*100.,To.Y*100.,Z),
            FQuat(FVector::UpVector,To.Heading),FCollisionObjectQueryParams(ECC_WorldStatic),
            FCollisionShape::MakeBox(FVector(Unit->BoxHalf.X,Unit->BoxHalf.Y,FMath::Max(10.,Unit->BoxHalf.Z-26.))),
            FCollisionQueryParams(SCENE_QUERY_STAT(PatrolBarrier),false,Unit)) && Hit.ImpactNormal.Z<.65;
    };
    // MoveSwept ловит удар со стороны водителя. При наезде патруля на
    // стоящий автомобиль его собственное перемещение равно нулю.
    Scene.Impact=[](void* Context,int I,Pose& P)
    {
        auto* Mode=static_cast<APosadkaMode*>(Context);
        auto* Unit=Mode->Patrols[I];
        auto* Vehicle=Mode->Car;
        if (!Unit || Unit->IsHidden() || Vehicle->IsParked() ||
            FMath::Abs(Unit->GetActorLocation().Z-Vehicle->GetActorLocation().Z)>145.) return;
        const auto At=Vehicle->GetActorLocation()*.01;
        PosadkaPair::Contact Contact;
        if (PosadkaPair::Resolve(Vehicle->Drive,Vehicle->ModelIndex(),{At.X,At.Y},P,Contact,{},Mode->Variant,Chase::Model(I)))
            Vehicle->StrikeTraffic(*Unit,P.Type,Contact);
    };

    Pursuit.Advance(Dt,Traffic,Player,Walker ? &Foot : nullptr,Car->IsDamaged(),WeatherNow.Wet,Scene);
    for (int32 I=0;I<Chase::Capacity;++I)
    {
        auto*& Unit=Patrols[I];
        const auto& A=Pursuit.Units[I];
        if (!A.Active())
        {
            if (Unit) { Unit->Hide(); Unit->ClearDamage(); }
            continue;
        }
        const int PatrolModel=Chase::Model(I);
        if (!Unit)
        {
            const auto& Cars=Data->GetArrayField(TEXT("vehicles"));
            Unit=GetWorld()->SpawnActor<APosadkaCivilCar>();
            if (!Unit || !Cars.IsValidIndex(A.Car.Type) || !Unit->Build(Cars[A.Car.Type]->AsObject()))
            {
                if (Unit) Unit->Destroy();
                Unit=nullptr;
                Pursuit.Retire(I);
                Error=TEXT("Не удалось собрать экипаж ДПС. Проверьте ресурсы трафика.");
                return;
            }
            if (PatrolModel==18 || PatrolModel==19)
            {
                Unit->Variant=PatrolModel;
                const bool Niva=PatrolModel==18;
                const FString Asset(UTF8_TO_TCHAR(PosadkaLineup::Cars[PatrolModel].Spec.Type));
                // Для потока — целая машина, после первого контакта — остов
                // и 14 отдельных панелей той же модификации. Донор даёт шасси.
                Unit->TrafficMesh=PosadkaPursuit::LoadPatrol(TEXT("drive_")+Asset);
                bool Complete=Unit->TrafficMesh!=nullptr;
                for (int32 K=0;Complete && K<=int32(UE_ARRAY_COUNT(Unit->Pieces));++K)
                {
                    auto* Panel=PosadkaPursuit::LoadPatrol(TEXT("panel_")+Asset+TEXT("_")+FString::FromInt(K));
                    Complete=Panel && !Panel->GetStaticMaterials().IsEmpty();
                    if (!K) Unit->DriveMesh=Panel;
                    else Unit->Pieces[K-1]->SetStaticMesh(Panel);
                }
                for (int32 K=0;Niva && Complete && K<4;++K)
                    Complete=PosadkaPursuit::FitNivaWheel(Unit,Unit->Wheels[K],K);
                if (!Complete)
                {
                    Unit->Destroy();
                    Unit=nullptr;
                    Pursuit.Retire(I);
                    Error=TEXT("Не хватает деталей ДПС ")+Asset+TEXT(". Обновите ресурсы через Prepare.ps1.");
                    return;
                }
                Unit->TrafficPaint.Reset();
                for (const auto& Slot:Unit->TrafficMesh->GetStaticMaterials()) Unit->TrafficPaint.Add(Slot.MaterialInterface);
                if (!Unit->SetPanels(Unit->TrafficMesh,Unit->TrafficPaint))
                {
                    Unit->Destroy();
                    Unit=nullptr;
                    Pursuit.Retire(I);
                    Error=TEXT("Ошибка материалов кузова ДПС ")+Asset;
                    return;
                }
                for (int32 K=0;K<Unit->TrafficPaint.Num();++K) Unit->TrafficPaint[K]=Unit->Body->GetMaterial(K);
                const double Lift=Niva ? 12. : -3.;
                Unit->Motorist->SetRelativeLocation(FVector(0,0,Lift));
                Unit->SteeringPivot.Z+=Lift;
                for (int32 Side=0;Side<2;++Side)
                {
                    auto& Lamp=Unit->LampBase[Side];
                    if (Niva) Lamp=FVector(190,Side ? 57. : -57.,81);
                    else Lamp.Z+=Lift;
                    Unit->Beams[Side]->SetRelativeLocation(Lamp);
                }
                if (Niva)
                {
                    Unit->Radius=34.32;
                    for (int32 K=0;K<4;++K)
                    {
                        const auto Mount=PosadkaLineup::Hub(K,PatrolModel);
                        Unit->Rest[K]=FVector(Mount.X,Mount.Y,Mount.Z);
                        const double Scale=PosadkaLineup::WheelScale(PatrolModel);
                        Unit->Wheels[K]->SetRelativeScale3D(FVector(Scale,1,Scale));
                    }
                    Unit->BoxCenter=FVector(0,0,82);
                    Unit->BoxHalf=FVector(187,84,82);
                    Unit->Obstacle->SetRelativeLocation(Unit->BoxCenter);
                    Unit->Obstacle->SetBoxExtent(Unit->BoxHalf,false);
                }
            }
            PosadkaPursuit::AddBar(Unit,PatrolModel);
        }
        if (!A.Car.Wreck && Unit->IsDamaged()) Unit->ClearDamage();
        if (PatrolModel!=6)
        {
            const auto RGB=PosadkaLineup::Cars[PatrolModel].RGB;
            const FLinearColor Pigment=FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)));
            const auto Repaint=[&](UStaticMeshComponent* Part)
            {
                if (auto* Color=PosadkaPursuit::Lens(Part,PatrolModel==18 ? 17 : 23))
                    Color->SetVectorParameterValue(TEXT("PaintColor"),Pigment);
            };
            Repaint(Unit->Body);
            if (Unit->IsDamaged()) for (auto* Part:Unit->Pieces) Repaint(Part);
        }
        if (!Unit->Place(A.Car,WeatherNow.Headlights,Dt))
        {
            Unit->ClearDamage();
            Pursuit.Retire(I);
            continue;
        }
        PosadkaPursuit::Flash(Unit,Unit->Body,Pursuit.Seconds,I,WeatherNow.Headlights,A.Task.Role,
            Pursuit.AtBank(I) ? !Pursuit.Posted(I):I>=Pursuit.Stars);
    }
}
