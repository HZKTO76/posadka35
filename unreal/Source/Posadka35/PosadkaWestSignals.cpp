#include "PosadkaMode.h"
#include "PosadkaWestWorks.h"
#include "ProceduralMeshComponent.h"
#include "Components/PointLightComponent.h"

void APosadkaMode::ClearWestSignals()
{
    // Компоненты принадлежат фургону и уничтожаются вместе с ним.
    WestMarkers.Reset();
    WestLamp=nullptr;
}

void APosadkaMode::UpdateWestSignals()
{
    namespace W=PosadkaWest;
    auto& V=WestRun;
    if (!WestMarkers.Num() && V.Running())
    {
        auto* Root=WestVan->GetRootComponent();
        for (int I=0;I<int(std::size(W::Bays));++I)
        {
            const int Side=W::Course::Direction(I);
            auto* Mesh=PosadkaStory::MakeProp(Root,Side ? W::Works::Joint(Side):W::Works::Signal(),nullptr);
            WestMarkers.Add(Mesh);
            if (!IsValid(Mesh)) {ClearWest();return;}
            W::Escape Station;
            Station.At=W::Course::Crossing(I);
            const auto Pose=W::Path().Place(Station);
            Mesh->SetAbsolute(true,true,true);
            Mesh->SetWorldLocationAndRotation(FVector(100.*Pose.X,100.*Pose.Y,100.*Pose.Z),
                FRotator(FMath::RadiansToDegrees(Pose.Grade),FMath::RadiansToDegrees(Pose.Yaw),0.));
            if (Side) continue;
            WestLamp=NewObject<UPointLightComponent>(WestVan);
            WestLamp->SetupAttachment(Mesh);
            WestLamp->SetMobility(EComponentMobility::Movable);
            WestLamp->SetSourceRadius(6.f);
            WestLamp->SetAttenuationRadius(52.f);
            WestLamp->SetIntensityUnits(ELightUnits::Lumens);
            WestLamp->SetCastShadows(false);
            WestLamp->SetIntensity(105.f);
            WestLamp->RegisterComponent();
        }
    }
    for (int I=0;I<WestMarkers.Num();++I)
    {
        auto* Marker=WestMarkers[I];
        if (!IsValid(Marker) || !IsValid(WestLamp)) {ClearWest();return;}
        const double D=W::Course::Crossing(I)-V.At;
        const bool Show=V.Running() && D<275. && D> -50.;
        if (Marker->IsVisible()!=Show) Marker->SetVisibility(Show);
        if (W::Course::Direction(I)) continue;
        WestLamp->SetVisibility(Show);
        if (!Show) continue;
        const bool Clear=V.Siren || V.Speed<=7.;
        WestLamp->SetRelativeLocation(FVector(-18.,188.,Clear ? 173.:201.));
        WestLamp->SetLightColor(Clear ? FLinearColor(.046f,1.f,.18f):FLinearColor(1.f,.012f,.003f));
    }
}
