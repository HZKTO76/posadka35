// №36. Две выставочные машины принадлежат площадке и не влияют на игровую.
// Вариант машины Бпанчика известен из №35 уже до выхода под прожектор.
#include "PosadkaMode.h"
#include "PosadkaSpotStage.h"
#include "PosadkaMeetProps.h"
#include "PosadkaSpareStage.h"
#include "PosadkaTwoYearsStage.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

bool APosadkaMode::PlaceSpotCars(USceneComponent* Root)
{
    const bool Meet=Motel.Number==67 && Motel.Meet.Active();
    const bool Years=Motel.Number==93 && Motel.Summit.Active() && Motel.Summit.CanMeet();
    const bool Yard=Years || (Motel.Number==45 && Motel.Change.Active());
    if (!IsValid(Root) || (!Meet && !Yard && (Motel.Number!=36 || !Motel.Spot.Active())) || Walker || SpotCars.Num()) return false;
    const int Count=Yard ? PosadkaSpare::CarParts:PosadkaSpot::PartCount;
    for (int J=0;J<Count;++J)
    {
        const int I=Yard ? PosadkaSpare::DisplayIndex(J):J;
        auto Key=PosadkaSpot::Asset(Meet ? PosadkaSpot::Take{}:Motel.Spot,I);
        const int Side=PosadkaSpot::SideIndex(I);
        const int Part=I<10 ? I%5:5+(I-10)%4;
        FVector Offset(0.,0.,0.);
        // №67. Комплект Бпанчика из №36 не меняет модель соперника.
        const bool Imported=SpotLocal(!Side ? 3:!Meet && Motel.Spot.Kit ? 2:1,Part,Key,Offset);
        bSpotLocal[Side]=Imported;
        if (Imported && Part>5) {SpotCars.Add(nullptr);continue;}
        const FString Name=UTF8_TO_TCHAR(Key.c_str());
        const FString Path=FString::Printf(TEXT("/Game/Posadka/Meshes/SM_%s.SM_%s"),*Name,*Name);
        UStaticMesh* DisplayMesh=LoadObject<UStaticMesh>(nullptr,*Path);
        if (!IsValid(DisplayMesh)) return false;
        auto* Mesh=NewObject<UStaticMeshComponent>(Root->GetOwner());
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetupAttachment(Root);
        Mesh->SetStaticMesh(DisplayMesh);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->RegisterComponent();
        // №45. На стоянке подвеска неподвижна. Все девять узлов выставляем один раз.
        if (Years) Mesh->SetVisibility(false);
        if (Imported || Yard || Meet)
        {
            const PosadkaFirst::Point MountPoint{Offset.X,Offset.Y,Offset.Z};
            const auto P=Years ? PosadkaTwoYears::Car(J,Imported ? &MountPoint:nullptr):
                Meet ? (Imported ? PosadkaMeet::LocalCar(Motel.Meet,I,MountPoint):
                PosadkaMeet::Car(Motel.Meet,I)):Yard ? PosadkaSpare::Car(J,Imported ? &MountPoint:nullptr):
                PosadkaSpot::Car(Motel.Spot,I,&MountPoint);
            Mesh->SetRelativeLocationAndRotation(FVector(P.X,P.Y,P.Z),FRotator(0.,P.Yaw,0.));
        }
        SpotCars.Add(Mesh);
    }
    return true;
}

bool APosadkaMode::UpdateSpotCars()
{
    const bool Meet=Motel.Number==67 && Motel.Meet.Active();
    const bool Years=Motel.Number==93 && Motel.Summit.Active() && Motel.Summit.CanMeet();
    const bool Yard=Years || (Motel.Number==45 && Motel.Change.Active());
    const int Count=Yard ? PosadkaSpare::CarParts:PosadkaSpot::PartCount;
    if ((!Meet && !Yard && (Motel.Number!=36 || !Motel.Spot.Active())) || Walker || SpotCars.Num()!=Count) return false;
    if (!Meet && !Yard) Motel.Spot.StaticCar=bSpotLocal[int(Motel.Spot.Guest())];
    for (int J=0;J<SpotCars.Num();++J)
    {
        const int I=Yard ? PosadkaSpare::DisplayIndex(J):J;
        const bool Imported=bSpotLocal[PosadkaSpot::SideIndex(I)];
        if (Imported && I>=10 && (I-10)%4) continue;
        auto* Mesh=SpotCars[J];
        if (!IsValid(Mesh) || !Mesh->IsRegistered() || !IsValid(Mesh->GetStaticMesh())) return false;
        if (Years && Mesh->IsVisible()!=Motel.Summit.AtYears()) Mesh->SetVisibility(Motel.Summit.AtYears());
        if (Yard || (!Meet && Imported) || (Meet && I!=0 && !(Imported && I==10))) continue;
        const auto Pose=Imported ? PosadkaMeet::LocalCar(Motel.Meet,I):
            Meet ? PosadkaMeet::Car(Motel.Meet,I):PosadkaSpot::Car(Motel.Spot,I);
        Mesh->SetRelativeLocationAndRotation(FVector(Pose.X,Pose.Y,Pose.Z),FRotator(0.,Pose.Yaw,0.));
    }
    return true;
}
