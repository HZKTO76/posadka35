// Номер снимает пассажир из салона. Вращение внешней камеры игроком
// не открывает обзор через грузовик или здание.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaCivilCar.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

PosadkaStory::NumberView APosadkaMode::StationPlate() const
{
    using PosadkaStory::NumberView;
    using PosadkaStory::StationLens;
    const int Index=StationPickup.Target(Traffic);
    if (!Civilians.IsValidIndex(Index) || !IsValid(Car) || !IsValid(Car->Body))
        return NumberView::Hidden;
    const auto* Taxi=Civilians[Index];
    if (!IsValid(Taxi) || !Taxi->bPlaced || Taxi->IsHidden() || Taxi->IsDamaged() ||
        !IsValid(Taxi->Body) || !IsValid(Taxi->TaxiSign) || !Taxi->TaxiSign->IsVisible())
        return NumberView::Hidden;
    const auto& Cabin=Car->Body->GetComponentTransform();
    const auto& Shell=Taxi->Body->GetComponentTransform();
    const FVector Eye=Cabin.TransformPosition(FVector(StationLens::EyeX,StationLens::EyeY,StationLens::EyeZ));
    const FVector At=Shell.InverseTransformPosition(Eye);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaStation),false,Car);
    Query.AddIgnoredActor(Taxi);
    return StationLens::Inspect(At.X,At.Y,At.Z,[&](double X,double Z)
    {
        const FVector Plate=Shell.TransformPosition(FVector(X,0.,Z));
        return FVector::DotProduct((Plate-Eye).GetSafeNormal(),Cabin.GetUnitAxis(EAxis::X));
    },[&](double X,double Y,double Z)
    {
        const FVector Point=Shell.TransformPosition(FVector(X,Y,Z));
        return GetWorld()->LineTraceTestByChannel(Eye,Point,ECC_Visibility,Query);
    });
}
