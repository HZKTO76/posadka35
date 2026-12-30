// Номер снимает пассажир из салона. Вращение внешней камеры игроком
// не открывает обзор через грузовик или здание.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHandset.h"
#include "PosadkaHero.h"
#include "PosadkaCivilCar.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Misc/App.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

// Поиск такси до подъёма — от глаз пассажира. После подъёма и до конца
// экспозиции все пять лучей и снимок исходят из одной линзы, в том числе
// в кадре, где Campaign уже перевела игрока на площадь.
FVector APosadkaMode::StationEye(const FTransform& Cabin) const
{
    using PosadkaStory::StationLens;
    if (PhoneTake.Ready() && IsValid(HandsetMesh) && HandsetMesh->IsVisible())
    {
        using namespace PosadkaStory::Handset;
        return HandsetMesh->GetComponentTransform().TransformPosition(FVector(LensX,LensY,LensZ));
    }
    return Cabin.TransformPosition(FVector(StationLens::EyeX,StationLens::EyeY,StationLens::EyeZ));
}

PosadkaStory::NumberView APosadkaMode::StationPlate() const
{
    using PosadkaStory::NumberView;
    using PosadkaStory::StationLens;
    // До начала съёмки ищем цель глазами. Выдержку с места считаем
    // исключительно от поднятой камеры реально видимого напарника.
    if (Story.Tripod && (!PhoneTake.Ready() || !IsValid(HandsetMesh) || !HandsetMesh->IsVisible() ||
                         !IsValid(Passenger) || !Passenger->IsVisible())) return NumberView::Hidden;
    const int Index=StationPickup.Target(Traffic);
    if (!Civilians.IsValidIndex(Index) || !IsValid(Car) || !IsValid(Car->Body))
        return NumberView::Hidden;
    const auto* Taxi=Civilians[Index];
    if (!IsValid(Taxi) || !Taxi->bPlaced || Taxi->IsHidden() || Taxi->IsDamaged() ||
        !IsValid(Taxi->Body) || !IsValid(Taxi->TaxiSign) || !Taxi->TaxiSign->IsVisible())
        return NumberView::Hidden;
    const auto& Cabin=Car->Body->GetComponentTransform();
    const auto& Shell=Taxi->Body->GetComponentTransform();
    const FVector Eye=StationEye(Cabin);
    const FVector At=Shell.InverseTransformPosition(Eye);
    if (PhoneTake.Ready() && IsValid(HandsetMesh) && HandsetMesh->IsVisible())
    {
        const auto Facing=At.X>0. ? NumberView::Front:NumberView::Rear;
        const FVector Aim=Shell.TransformPosition(FVector(StationLens::X(Facing),0.,StationLens::CentreZ))-Eye;
        const auto Axis=HandsetMesh->GetComponentTransform().GetUnitAxis(EAxis::X);
        if (!StationLens::Fits(FVector::DotProduct(Aim.GetSafeNormal(),Axis),Aim.Size()))
            return NumberView::Hidden;
    }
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

// Один кадр в момент остановки. Отсутствие рендера не меняет исход
// уже проверенного заезда. На диск снимок и указатели на акторов не идут.
void APosadkaMode::TakeStationPhoto(PosadkaStory::NumberView Plate)
{
    using PosadkaStory::StationLens;
    StationPhoto=nullptr;
    const int Index=StationPickup.Target(Traffic);
    if (!FApp::CanEverRender() || Plate==PosadkaStory::NumberView::Hidden ||
        !Civilians.IsValidIndex(Index) || !IsValid(Civilians[Index])) return;
    const auto& Cabin=Car->Body->GetComponentTransform();
    const auto& Shell=Civilians[Index]->Body->GetComponentTransform();
    const FVector Eye=StationEye(Cabin);
    const FVector Aim=Shell.TransformPosition(FVector(StationLens::X(Plate),0.,StationLens::CentreZ))-Eye;
    auto* Print=NewObject<UTextureRenderTarget2D>(this);
    Print->RenderTargetFormat=RTF_RGBA8_SRGB;
    Print->ClearColor=FLinearColor::Black;
    Print->InitAutoFormat(StationLens::Width,StationLens::Height);
    auto* Camera=NewObject<USceneCaptureComponent2D>(Car);
    Camera->bCaptureEveryFrame=false;
    Camera->bCaptureOnMovement=false;
    Camera->CaptureSource=ESceneCaptureSource::SCS_FinalColorLDR;
    Camera->PostProcessSettings.bOverride_MotionBlurAmount=true;
    Camera->PostProcessSettings.MotionBlurAmount=0.f;
    Camera->TextureTarget=Print;
    Camera->FOVAngle=float(StationLens::Field(Aim.Size()));
    Camera->HiddenActors.Add(Car);
    Camera->SetWorldLocationAndRotation(Eye,Aim.Rotation());
    Camera->RegisterComponent();
    if (Camera->IsRegistered())
    {
        Camera->CaptureScene();
        StationPhoto=Print;
    }
    Camera->DestroyComponent();
}
