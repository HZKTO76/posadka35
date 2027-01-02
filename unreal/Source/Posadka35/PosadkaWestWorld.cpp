#include "PosadkaMode.h"
#include "PosadkaWalker.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaMedicVan.h"
#include "PosadkaMedicLift.h"
#include "PosadkaRiverProps.h"
#include "PosadkaWestStage.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

namespace
{
enum EWestPart { Hull, Glass, Port, Starboard, Wheels, Table=Wheels+4, Supports, Bag, Strap, PieceCount };
constexpr int BlueLeft=0,BlueRight=1;
}

void APosadkaMode::WestReturn()
{
    // На отмене и перезагрузке не оставлять пациента и коллизию на трассе.
    if ((bWestStream || WestRun.Active()) && IsValid(WardBase))
    {
        WardBase->SetRelativeLocation(FVector(0.,225.,0.));
        WardBase->SetRelativeRotation(FRotator(0.,0.,0.));
        if (IsValid(WardPatient)) WardPatient->WardTake(WardRun);
    }
    WestStream(false);
}

void APosadkaMode::ClearWest()
{
    WestReturn();
    ClearWestSignals();
    StopWestSound();
    if (IsValid(WestVan)) WestVan->Destroy();
    WestVan=nullptr;
    WestPilot=nullptr;
    WestParts.Reset();
    WestLights.Reset();
    WestRun={};
}

void APosadkaMode::UpdateWestWorld(float Dt)
{
    namespace W=PosadkaWest;
    namespace Medic=PosadkaMedic;
    auto& V=WestRun;
    if (Chapters.Book.Page!=22 || !IsValid(Car))
    {
        ClearWest();
        return;
    }
    const auto C=Car->GetActorLocation(),F=Car->GetActorForwardVector();
    WardRun.Road(.01*C.X,.01*C.Y,F.X,F.Y,.01*C.Z);
    if (!WardRun.Ready || !IsValid(ClinicCart) || !IsValid(WardBase) ||
        !IsValid(WardPatient) || !WardPatient->HasRole(false) || !ChapterRole())
    {
        if (WestVan || V.Active()) ClearWest();
        return;
    }
    if (!V.Active())
    {
        WestReturn();
        V.InPlace=false;
        const auto& Cot=PosadkaBeat::Cot;
        const auto P=IsValid(Walker) ? Walker->GetActorLocation():C;
        const double X=P.X*.01,Y=P.Y*.01;
        V.Near=Cot.Range(X,Y)<25.;
        V.Handle=std::hypot(Cot.Ahead(X,Y),Cot.Right(X,Y)-.6);
        if (IsValid(Walker) && Walker->HasHero() && Driver->GetPawn()==Walker && WardRun.Parked &&
            Walker->GetCharacterMovement()->IsMovingOnGround() && Walker->GetVelocity().SizeSquared()<100. &&
            std::abs(P.Z-ClinicCart->GetActorLocation().Z)<166.)
        {
            FVector Eye;
            FRotator Angle;
            Driver->GetPlayerViewPoint(Eye,Angle);
            V.InPlace=V.Handle<=.36 && std::cos(FMath::DegreesToRadians(double(Angle.Yaw))-PosadkaWard::PullOver.Yaw)>.72;
        }
    }
    auto* World=GetWorld();
    const auto Pose=W::Path().Place(V);
    const FVector Center(100.*Pose.X,100.*Pose.Y,100.*Pose.Z);
    const FRotator Aim(FMath::RadiansToDegrees(Pose.Grade),FMath::RadiansToDegrees(Pose.Yaw),
        FMath::RadiansToDegrees(Pose.Bank));
    if (!IsValid(WestVan))
    {
        if (WestParts.Num() || V.Active()) {ClearWest();return;}
        V.Ready=false;
        if (!World || FVector::DistSquared2D(C,Center)<510.*510. ||
            (IsValid(Walker) && FVector::DistSquared2D(Walker->GetActorLocation(),Center)<295.*295.)) return;
        WestVan=World->SpawnActor<AActor>();
        if (!IsValid(WestVan)) return;
        auto* Root=NewObject<USceneComponent>(WestVan);
        WestVan->SetRootComponent(Root);
        Root->SetMobility(EComponentMobility::Movable);
        Root->SetWorldLocationAndRotation(Center,Aim);
        Root->RegisterComponent();
        auto* Shell=NewObject<UBoxComponent>(WestVan);
        Shell->SetupAttachment(Root);
        Shell->InitBoxExtent(FVector(215.,97.,104.));
        Shell->SetRelativeLocation(FVector(0.,0.,109.));
        Shell->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Shell->SetCollisionResponseToAllChannels(ECR_Block);
        Shell->SetGenerateOverlapEvents(false);
        Shell->RegisterComponent();
        const auto Add=[&](const PosadkaStory::Handset::Mesh& Part)
        {
            auto* Mesh=PosadkaStory::MakeProp(Root,Part,nullptr);
            WestParts.Add(Mesh);
            if (IsValid(Mesh)) Mesh->SetVisibility(true);
        };
        Add(Medic::Body());
        Add(Medic::Windshield());
        for (int Side:{-1,1}) Add(Medic::Door(Side));
        for (int I=0;I<4;++I) Add(Medic::Wheel((I&1) ? 1:-1));
        Add(Medic::Lift());
        Add(Medic::Jacks());
        Add(PosadkaRiver::Props::Satchel());
        Add(Medic::Belt());
        auto* Pane=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/MI_2.MI_2"));
        if (!Pane || !IsValid(WestParts[Glass])) {ClearWest();return;}
        WestParts[Glass]->SetMaterial(0,Pane);
        WestPilot=NewObject<UPosadkaHero>(WestVan);
        WestPilot->SetupAttachment(Root);
        WestPilot->SetRelativeLocation(FVector(112.,-49.,86.));
        WestPilot->ForMedicDriver();
        WestPilot->RegisterComponent();
        WestPilot->SetVisibility(false,true);
        const auto Lamp=[&](FVector At,FLinearColor Color,float Power,float Radius)
        {
            auto* Light=NewObject<UPointLightComponent>(WestVan);
            Light->SetupAttachment(Root);
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetRelativeLocation(At);
            Light->SetSourceRadius(9.f);
            Light->SetIntensityUnits(ELightUnits::Lumens);
            Light->SetAttenuationRadius(Radius);
            Light->SetLightColor(Color);
            Light->SetCastShadows(false);
            Light->SetIntensity(Power);
            Light->RegisterComponent();
            WestLights.Add(Light);
        };
        for (int Side:{-1,1}) Lamp(FVector(116.,47.*Side,239.),FLinearColor(.035f,.172f,1.f),0.f,510.f);
        Lamp(FVector(-106.,0.,191.),FLinearColor(.85f,.94f,1.f),125.f,168.f);
        Lamp(FVector(167.,-30.,177.),FLinearColor(1.f,.73f,.52f),48.f,139.f);
    }
    if (!IsValid(WestPilot) || !WestPilot->HasRole(true) || WestParts.Num()!=PieceCount ||
        WestParts.ContainsByPredicate([](const auto* Part){return !IsValid(Part);}) ||
        WestLights.Num()!=4 || WestLights.ContainsByPredicate([](const auto* Light){return !IsValid(Light);}))
    {
        ClearWest();
        return;
    }
    V.Ready=true;
    WestVan->SetActorLocationAndRotation(Center,Aim);
    if (V.Active())
    {
        WestStream(true);
        // При ошибке дороги WestStream уже вернулся к ЦРБ. Снять сцену
        // до переноса пациента и регистрации маркеров на сорванном маршруте.
        if (!bWestStream) {ClearWest();return;}
    }
    for (int I=0;I<4;++I)
    {
        const int Side=(I&1) ? 1:-1;
        if (I<2) WestParts[Port+I]->SetRelativeLocationAndRotation(FVector(-215.,76.*Side,0.),FRotator(0.,-Side*V.Door(),0.));
        const double Spin=-FMath::RadiansToDegrees(V.At*100./37.);
        WestParts[Wheels+I]->SetRelativeLocationAndRotation(FVector(I<2 ? 115.:-115.,73.*Side,37.),
            FRotator(Spin,I<2 ? 31.*V.Turn:0.,0.));
    }
    const bool Platform=V.Active() && W::Pack(V)<1.;
    WestParts[Table]->SetVisibility(Platform);
    WestParts[Supports]->SetVisibility(Platform && V.Hoist()>.001 && V.LoadTime()<3.91);
    if (Platform)
    {
        WestParts[Table]->SetRelativeLocation(FVector(W::Dock(V),0.,W::Lower(V)));
        WestParts[Table]->SetRelativeScale3D(FVector(W::Fold(V),1.,1.));
        WestParts[Supports]->SetRelativeScale3D(FVector(1.,1.,std::max(.001,W::Lower(V)/62.)));
    }
    const auto Pack=W::Case(V);
    for (int I:{Bag,Strap})
    {
        WestParts[I]->SetRelativeLocationAndRotation(FVector(Pack.X,Pack.Y,Pack.Z),FRotator(0.,90.,0.));
        WestParts[I]->SetVisibility(V.LoadTime()>=3.52 && (I==Bag || V.Strapped));
    }
    WestLights[BlueLeft]->SetIntensity(float(1720.*V.LeftLight()));
    WestLights[BlueRight]->SetIntensity(float(1720.*V.RightLight()));
    const bool Seated=V.LoadTime()>=5.5;
    if (WestPilot->IsVisible()!=Seated) WestPilot->SetVisibility(Seated,true);
    if (Seated)
    {
        const auto Cue=W::Face(V,true);
        WestPilot->Drive(Dt,float(V.Turn),&Cue);
    }
    if (V.Active())
    {
        const auto Bed=W::Cot(V);
        const auto& Base=WestVan->GetActorTransform();
        WardBase->SetWorldLocationAndRotation(Base.TransformPositionNoScale(FVector(Bed.X,Bed.Y,Bed.Z)),
            Base.TransformRotation(FRotator(0.,-90.,0.).Quaternion()));
        WardPatient->WestTake(V);
    }
    UpdateWestSignals();
}
