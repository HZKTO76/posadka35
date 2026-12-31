// №36. Две выставочные машины принадлежат площадке и не влияют на игровую.
// Вариант машины Бпанчика известен из №35 уже до выхода под прожектор.
#include "PosadkaMode.h"
#include "PosadkaSpotStage.h"
#include "PosadkaSpareStage.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

bool APosadkaMode::PlaceSpotCars(USceneComponent* Root)
{
    const bool Yard=Motel.Number==45 && Motel.Change.Active();
    if (!IsValid(Root) || (!Yard && (Motel.Number!=36 || !Motel.Spot.Active())) || Walker || SpotCars.Num()) return false;
    const int Count=Yard ? PosadkaSpare::CarParts:PosadkaSpot::PartCount;
    for (int J=0;J<Count;++J)
    {
        const int I=Yard ? PosadkaSpare::DisplayIndex(J):J;
        auto Key=PosadkaSpot::Asset(Motel.Spot,I);
        const int Side=PosadkaSpot::SideIndex(I);
        const int Part=I<10 ? I%5:5+(I-10)%4;
        FVector Offset(0.,0.,0.);
        const bool Imported=SpotLocal(!Side ? 3:Motel.Spot.Kit ? 2:1,Part,Key,Offset);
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
        if (Imported || Yard)
        {
            const PosadkaFirst::Point MountPoint{Offset.X,Offset.Y,Offset.Z};
            const auto P=Yard ? PosadkaSpare::Car(J,Imported ? &MountPoint:nullptr):
                PosadkaSpot::Car(Motel.Spot,I,&MountPoint);
            Mesh->SetRelativeLocationAndRotation(FVector(P.X,P.Y,P.Z),FRotator(0.,P.Yaw,0.));
        }
        SpotCars.Add(Mesh);
    }
    return true;
}

bool APosadkaMode::UpdateSpotCars()
{
    const bool Yard=Motel.Number==45 && Motel.Change.Active();
    const int Count=Yard ? PosadkaSpare::CarParts:PosadkaSpot::PartCount;
    if ((!Yard && (Motel.Number!=36 || !Motel.Spot.Active())) || Walker || SpotCars.Num()!=Count) return false;
    if (!Yard) Motel.Spot.StaticCar=bSpotLocal[int(Motel.Spot.Guest())];
    for (int J=0;J<SpotCars.Num();++J)
    {
        const int I=Yard ? PosadkaSpare::DisplayIndex(J):J;
        const bool Imported=bSpotLocal[PosadkaSpot::SideIndex(I)];
        if (Imported && I>=10 && (I-10)%4) continue;
        auto* Mesh=SpotCars[J];
        if (!IsValid(Mesh) || !Mesh->IsRegistered() || !IsValid(Mesh->GetStaticMesh())) return false;
        if (Imported || Yard) continue;
        const auto Pose=PosadkaSpot::Car(Motel.Spot,I);
        Mesh->SetRelativeLocationAndRotation(FVector(Pose.X,Pose.Y,Pose.Z),FRotator(0.,Pose.Yaw,0.));
    }
    return true;
}
