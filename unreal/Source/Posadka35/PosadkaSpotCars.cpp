// №36. Две выставочные машины принадлежат площадке и не влияют на игровую.
// Вариант машины Бпанчика известен из №35 уже до выхода под прожектор.
#include "PosadkaMode.h"
#include "PosadkaSpotStage.h"
#include "PosadkaMeetProps.h"
#include "PosadkaSpareStage.h"
#include "PosadkaLegacyStage.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

bool APosadkaMode::PlaceSpotCars(USceneComponent* Root)
{
    const bool Meet=Motel.Number==67 && Motel.Meet.Active();
    const bool Finale=Motel.Number==93 && Motel.Summit.Active() && Motel.Summit.NeedsCar();
    const bool Yard=Finale || (Motel.Number==45 && Motel.Change.Active());
    if (!IsValid(Root) || (!Meet && !Yard && (Motel.Number!=36 || !Motel.Spot.Active())) || Walker || SpotCars.Num()) return false;
    static_assert(PosadkaSpare::CarParts==9);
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
        if (Finale) Mesh->SetVisibility(false);
        if (Imported || Yard || Meet)
        {
            const PosadkaFirst::Point MountPoint{Offset.X,Offset.Y,Offset.Z};
            const auto P=Finale ? PosadkaTwoYears::Car(J,Imported ? &MountPoint:nullptr):
                Meet ? (Imported ? PosadkaMeet::LocalCar(Motel.Meet,I,MountPoint):
                PosadkaMeet::Car(Motel.Meet,I)):Yard ? PosadkaSpare::Car(J,Imported ? &MountPoint:nullptr):
                PosadkaSpot::Car(Motel.Spot,I,&MountPoint);
            const FVector Rest(P.X,P.Y,P.Z);
            if (Finale) SummitMounts[J]=Rest;
            Mesh->SetRelativeLocationAndRotation(Rest,FRotator(0.,P.Yaw,0.));
        }
        SpotCars.Add(Mesh);
    }
    return true;
}

bool APosadkaMode::UpdateSpotCars()
{
    const bool Meet=Motel.Number==67 && Motel.Meet.Active();
    const bool Finale=Motel.Number==93 && Motel.Summit.Active() && Motel.Summit.NeedsCar();
    const bool Yard=Finale || (Motel.Number==45 && Motel.Change.Active());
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
        if (Finale)
        {
            const auto& V=Motel.Summit;
            const bool InBay=V.AtLegacy();
            const bool Show=InBay || V.AtYears();
            if (InBay || (Mesh->IsVisible() && !Show))
            {
                // Всегда от монтажной метки. В локальном комплекте узел 5 — руль.
                const auto& Rest=SummitMounts[J];
                const double Height=InBay ? PosadkaLegacy::Offset(V.LegacyTime(),J,Imported):0.;
                Mesh->SetRelativeLocationAndRotation(FVector(Rest.X,Rest.Y,Rest.Z+Height),FRotator(0.,-90.,0.));
            }
            if (Mesh->IsVisible()!=Show) Mesh->SetVisibility(Show);
            continue;
        }
        if (Yard || (!Meet && Imported) || (Meet && I!=0 && !(Imported && I==10))) continue;
        const auto Pose=Imported ? PosadkaMeet::LocalCar(Motel.Meet,I):
            Meet ? PosadkaMeet::Car(Motel.Meet,I):PosadkaSpot::Car(Motel.Spot,I);
        Mesh->SetRelativeLocationAndRotation(FVector(Pose.X,Pose.Y,Pose.Z),FRotator(0.,Pose.Yaw,0.));
    }
    return true;
}
