#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaHero.h"
#include "PosadkaRiverProps.h"
#include "PosadkaStranded.h"
#include "PosadkaGurney.h"
#include "Components/BoxComponent.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

namespace
{
void RemoveRiverActor(AActor*& Part)
{
    if (IsValid(Part)) Part->Destroy();
    Part=nullptr;
}

void RiverBlock(USceneComponent* Root,FVector Middle,FVector Half)
{
    auto* Shape=NewObject<UBoxComponent>(Root->GetOwner());
    Shape->SetupAttachment(Root);
    Shape->InitBoxExtent(Half);
    Shape->SetRelativeLocation(Middle);
    Shape->SetGenerateOverlapEvents(false);
    Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Shape->SetCollisionObjectType(ECC_WorldStatic);
    Shape->SetCollisionResponseToAllChannels(ECR_Block);
    Shape->RegisterComponent();
}
}

void APosadkaMode::ClearRiver()
{
    RemoveRiverActor(ClinicCart);
    WardBase=nullptr;
    WardPatient=nullptr;
    bWardAnimated=false;
    WardRun={};
    RemoveRiverActor(StrandedBus);
    RemoveRiverActor(RiverStore);
    RemoveRiverActor(RiverPier);
    RiverLamps=StoreDoor=StoreBag=RiverPlank=nullptr;
    River={};
}

void APosadkaMode::UpdateRiverWorld()
{
    using namespace PosadkaRiver;
    using namespace PosadkaRiver::Props;
    if (bGarage || bMap) return;
    const int N=Chapters.Book.Page;
    const FVector C=Car->GetActorLocation(),F=Car->GetActorForwardVector();
    const bool Foot=IsValid(Walker);
    const auto Person=Foot ? Walker->GetActorLocation():C;
    const double X=C.X*.01,Y=C.Y*.01,P=Person.X*.01,Q=Person.Y*.01;
    auto& V=River;
    V.Ready=V.OnFoot=V.NearDoor=V.AtRamp=false;
    V.FootM=-1.;
    V.Road(X,Y,F.X,F.Y);
    // Не убирать автобус на глазах при принятии результата или возврате из читки.
    const double NearBus=std::min(Bus.Range(X,Y),Bus.Range(P,Q));
    const double NearEnd=std::min(V.EndM,Parking.Range(P,Q));
    if (IsValid(RiverStore) && (!IsValid(StoreBag) || !IsValid(StoreDoor)))
    {
        RemoveRiverActor(RiverStore);
        StoreBag=StoreDoor=nullptr;
    }
    if (IsValid(RiverPier) && !IsValid(RiverPlank))
    {
        RemoveRiverActor(RiverPier);
        RiverPlank=nullptr;
    }
    if (NearBus>175. || (IsValid(StrandedBus) && !IsValid(RiverLamps))) {RemoveRiverActor(StrandedBus);RiverLamps=nullptr;}
    if (NearEnd>140.)
    {
        RemoveRiverActor(RiverStore);
        RemoveRiverActor(RiverPier);
        StoreDoor=StoreBag=RiverPlank=nullptr;
    }
    auto* World=GetWorld();
    const auto Place=[&](AActor*& Out,Site At,double Height,bool Wheels,bool Trolley=false)
    {
        // Высоты из P35M служат только началом поиска. Машину и пешехода
        // проверяем до появления коллизии, чтобы не вытолкнуть их со стоянки.
        const double Reach=Wheels ? 4.5:Trolley ? 1.25:2.5;
        // В №22 занятость проверена в точке Rolled. Старое место теперь свободно.
        if (!(Trolley && N==22) && (At.Range(X,Y)<Reach+2.45 || (Foot && At.Range(P,Q)<Reach+.5))) return false;
        const double Co=std::cos(At.Yaw),Si=std::sin(At.Yaw);
        double Sum=0.,Slope=0.,Banking=0.;
        for (double I:{-1.,1.}) for (double J:{-1.,1.})
        {
            const double Ahead=(Wheels ? 207.:Trolley ? 30.:22.)*I,Side=(Wheels ? 106.:Trolley ? 79.5:52.)*J;
            const FVector L(At.X*100.+Co*Ahead-Si*Side,At.Y*100.+Si*Ahead+Co*Side,Height);
            FHitResult Hit;
            if (!World->LineTraceSingleByObjectType(Hit,L+FVector(0,0,100),L-FVector(0,0,100),
                FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(SCENE_QUERY_STAT(RiverGround),true,Car))
                || Hit.bStartPenetrating || !(Hit.ImpactNormal.Z>=.83) || !std::isfinite(Hit.ImpactPoint.Z)) return false;
            const double Z=Hit.ImpactPoint.Z;
            Sum+=Z; Slope+=Z*I; Banking+=Z*J;
        }
        if (Wheels && (std::abs(Slope)>124. || std::abs(Banking)>63.)) return false;
        if (Trolley && (std::abs(Slope)>18. || std::abs(Banking)>45.)) return false;
        Out=World->SpawnActor<AActor>();
        if (!IsValid(Out)) return false;
        auto* Root=NewObject<USceneComponent>(Out);
        Out->SetRootComponent(Root);
        const double Pitch=Wheels ? std::atan(Slope/828.):Trolley ? std::atan(Slope/120.):0.;
        const double Roll=Wheels ? -std::atan(Banking/424.):Trolley ? -std::atan(Banking/318.):0.;
        Root->SetWorldLocationAndRotation(FVector(At.X*100.,At.Y*100.,Sum*.25),
            FRotator(FMath::RadiansToDegrees(Pitch),FMath::RadiansToDegrees(At.Yaw),FMath::RadiansToDegrees(Roll)));
        Root->RegisterComponent();
        return true;
    };
    const auto& Ward=PosadkaBeat::Cot;
    const double NearWard=std::min(Ward.Range(X,Y),Ward.Range(P,Q));
    // Старый слот может открыться за Царёва. Не создавать второго,
    // пока водитель сам не передаст управление Утюгу.
    const bool Rescue=N==21 || N==22;
    const bool Patient=Rescue && ChapterRole();
    if ((Rescue && !Patient) || NearWard>110. || (!Rescue && WardBase) || (Patient && IsValid(ClinicCart) &&
        (!IsValid(WardBase) || !IsValid(WardPatient) || !WardPatient->HasRole(false))))
    {
        RemoveRiverActor(ClinicCart);
        WardBase=nullptr;
        WardPatient=nullptr;
        bWardAnimated=false;
        WardRun.Ready=WardRun.AtGrip=WardRun.Ground=false;
    }
    // После повторной загрузки №22 проверяем также конечное положение каталки.
    const Site Rolled{Ward.X-2.25*std::sin(Ward.Yaw),Ward.Y+2.25*std::cos(Ward.Yaw),Ward.Yaw};
    const bool Occupied=N==22 && (Rolled.Range(X,Y)<3.7 || (Foot && Rolled.Range(P,Q)<1.62));
    if ((N==18 || Patient) && !Occupied && NearWard<80. && !IsValid(ClinicCart) && Place(ClinicCart,Ward,-21.5,false,true))
    {
        auto* Root=ClinicCart->GetRootComponent();
        auto* Bed=PosadkaStory::MakeProp(Root,PosadkaBeat::Gurney(!Patient),nullptr);
        if (!IsValid(Bed)) RemoveRiverActor(ClinicCart);
        else
        {
            Bed->SetVisibility(true);
            if (Patient)
            {
                if (N==22) Bed->SetRelativeLocation(FVector(0.,225.,0.));
                WardBase=Bed;
                if (PlacePatient()) RiverBlock(Bed,FVector(0,0,53),FVector(47,112,53));
                else
                {
                    RemoveRiverActor(ClinicCart);
                    WardBase=nullptr;
                    WardPatient=nullptr;
                }
            }
            else RiverBlock(Root,FVector(0,0,53),FVector(47,112,53));
        }
    }
    if (Rescue || WardBase) UpdateWardWorld();
    if (N==15 && NearBus<145. && !IsValid(StrandedBus) && Place(StrandedBus,Bus,-234.,true))
    {
        auto* Root=StrandedBus->GetRootComponent();
        auto* Body=PosadkaStory::MakeProp(Root,PosadkaStranded::Bus(),nullptr);
        RiverLamps=PosadkaStory::MakeProp(Root,PosadkaStranded::Hazards(),nullptr);
        if (!IsValid(Body) || !IsValid(RiverLamps))
        {
            RemoveRiverActor(StrandedBus);RiverLamps=nullptr;
        }
        else
        {
            Body->SetVisibility(true);
            RiverBlock(Root,FVector(0,0,146),FVector(408,124,131));
        }
    }
    if (N==15 && IsValid(StrandedBus) && IsValid(RiverLamps))
        V.Ready=std::abs(C.Z-StrandedBus->GetActorLocation().Z)<180.;
    if (!Page(N)) return;
    if (NearEnd<100.)
    {
        if (!IsValid(RiverStore) && Place(RiverStore,Bank,145.,false))
        {
            auto* Root=RiverStore->GetRootComponent();
            auto* Metal=PosadkaStory::MakeProp(Root,Cabinet(),nullptr);
            StoreDoor=PosadkaStory::MakeProp(Root,Hatch(),nullptr);
            StoreBag=PosadkaStory::MakeProp(Root,Satchel(),nullptr);
            if (!IsValid(Metal) || !IsValid(StoreDoor) || !IsValid(StoreBag))
            {
                RemoveRiverActor(RiverStore);StoreBag=StoreDoor=nullptr;
            }
            else
            {
                StoreDoor->SetRelativeLocation(FVector(HingeX,HingeY,91.));
                StoreDoor->SetVisibility(true);
                Metal->SetVisibility(true);
                RiverBlock(Root,FVector(0,0,87),FVector(32,117,87));
            }
        }
        if (!IsValid(RiverPier) && Place(RiverPier,Landing,151.,false))
        {
            auto* Root=RiverPier->GetRootComponent();
            auto* Rail=PosadkaStory::MakeProp(Root,Support(),nullptr);
            RiverPlank=PosadkaStory::MakeProp(Root,Gangway(),nullptr);
            if (!IsValid(Rail) || !IsValid(RiverPlank))
            {
                RemoveRiverActor(RiverPier);RiverPlank=nullptr;
            }
            else
            {
                Rail->SetVisibility(true);
                RiverPlank->SetRelativeLocation(FVector(0,0,Axle));
                RiverPlank->SetVisibility(true);
                RiverBlock(Root,FVector(-96,0,55),FVector(105,70,55));
            }
        }
    }
    if (N==15) return;
    const auto* Goal=N==16 ? RiverStore:RiverPier;
    V.Ready=IsValid(Goal);
    if (Foot)
    {
        FVector Eye;
        FRotator Look;
        Driver->GetPlayerViewPoint(Eye,Look);
        const bool Still=V.Ready && std::abs(Person.Z-Goal->GetActorLocation().Z)<170. &&
            Driver->GetPawn()==Walker && Walker->HasHero() && Walker->GetCharacterMovement()->IsMovingOnGround() &&
            Walker->GetVelocity().SizeSquared()<100.;
        // После нажатия E предметная камера смотрит вдоль трапа.
        // Отмена движением зависит от положения героя, а не от оси объектива.
        const auto& Mark=N==16 ? Bank:Landing;
        V.Foot(P,Q,V.Open() ? std::atan2(Mark.Y-Q,Mark.X-P):
            FMath::DegreesToRadians(double(Look.Yaw)),Still,N);
    }
}

// Сначала проверяем доступность места, затем обрабатываем ввод. Только
// теперь ставим предметы, чтобы монтаж, стук и движение шли по одному T.
void APosadkaMode::PoseRiver()
{
    using namespace PosadkaRiver;
    if (bGarage || bMap) return;
    const auto& V=River;
    const int N=Chapters.Book.Page;
    if (IsValid(StrandedBus) && IsValid(RiverLamps))
    {
        const bool Started=N==15 ? ((V.Now==Beat::Battery && V.Moving) ||
            (V.Now==Beat::Review && V.Pick==1)):N>15 && Chapters.Book.First(15);
        RiverLamps->SetVisibility(!Started && std::fmod(double(GetWorld()->GetTimeSeconds()),.84)<.42);
    }
    if (!Page(N))
    {
        if (IsValid(RiverPlank))
            RiverPlank->SetRelativeRotation(FRotator(N>17 && !Chapters.Book.First(17) ? 22.:0.,0.,0.));
        if (IsValid(StoreBag)) StoreBag->SetVisibility(N<15);
        if (IsValid(StoreDoor)) StoreDoor->SetRelativeRotation(FRotator(0.,N>17 ? -98.:0.,0.));
        return;
    }
    if (IsValid(StoreDoor) && IsValid(StoreBag))
    {
        StoreDoor->SetRelativeRotation(FRotator(0.,-98.*V.Door(N),0.));
        const double Pull=V.LiftBag();
        StoreBag->SetRelativeLocation(FVector(Pull*44.,0.,V.BagHeight()));
        StoreBag->SetVisibility(V.HasBag(N));
    }
    if (IsValid(RiverPlank))
        RiverPlank->SetRelativeRotation(FRotator(N==17 ? V.Tilt():0.,0.,0.));
}
