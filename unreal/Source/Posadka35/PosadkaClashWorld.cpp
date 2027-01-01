// №92. Модели и камера живут на дороге только до конца воспоминания.
// Игровая Читырка остаётся у площади, транспортные слоты не сбрасываются.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaCivilCar.h"
#include "PosadkaPassAudio.h"
#include "PosadkaHero.h"
#include "PosadkaClashParts.h"
#include "PosadkaTermsStage.h"
#include "PosadkaTermsProps.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

bool APosadkaMode::StartClashWorld()
{
    namespace C=PosadkaClash;
    if (!Motel.Clash.Active() || !CanEnterStarlet() || Walker || StarletRoom || StarletEye ||
        StarletParts.Num() || SpotCars.Num() || StarletLights.Num()) return false;
    StarletReturn=Driver->GetViewTarget();
    StarletCar=Car;
    StarletRoom=GetWorld()->SpawnActor<AActor>();
    if (!IsValid(StarletRoom)) return false;
    auto* Root=NewObject<USceneComponent>(StarletRoom);
    StarletRoom->SetRootComponent(Root);
    const FVector Origin(C::Road::X,C::Road::Y,0.);
    Root->SetWorldLocationAndRotation(Origin,FRotator(0.,C::Road::Yaw,0.));
    Root->RegisterComponent();
    for (int I=0;I<C::Patrol;++I)
    {
        USceneComponent* Mount=Root;
        if (I>C::Coach && I<C::Tyre) Mount=StarletParts[C::Coach];
        auto* Part=PosadkaStory::MakeProp(Mount,C::Part(I),nullptr);
        if (!IsValid(Part)) return false;
        StarletParts.Add(Part);
    }
    auto* Rail=PosadkaStory::MakeProp(Root,PosadkaTerms::Props::Rail(),nullptr);
    if (!IsValid(Rail)) return false;
    Rail->SetVisibility(true);
    TermsProps.Add(Rail);
    auto* Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/MI_2.MI_2"));
    if (!Glass) return false;
    StarletParts[C::Pane]->SetMaterial(0,Glass);
    for (const auto* Key:C::Assets)
    {
        const FString Id=UTF8_TO_TCHAR(Key);
        const FString Path=FString::Printf(TEXT("/Game/Posadka/Meshes/SM_%s.SM_%s"),*Id,*Id);
        auto* Asset=LoadObject<UStaticMesh>(nullptr,*Path);
        if (!IsValid(Asset)) return false;
        auto* Part=NewObject<UStaticMeshComponent>(StarletRoom);
        Part->SetupAttachment(Root);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetStaticMesh(Asset);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->RegisterComponent();
        SpotCars.Add(Part);
    }
    for (const auto& L:C::Lights(Motel.Clash))
    {
        auto* Lamp=NewObject<UPointLightComponent>(StarletRoom);
        Lamp->SetupAttachment(Root);
        Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetIntensityUnits(ELightUnits::Lumens);
        Lamp->SetSourceRadius(7.f);
        Lamp->SetAttenuationRadius(L.Range);
        Lamp->SetLightColor(FLinearColor(L.R,L.G,L.B));
        Lamp->SetCastShadows(!StarletLights.Num());
        Lamp->RegisterComponent();
        StarletLights.Add(Lamp);
    }
    const auto Lead=[&](bool Friend)
    {
        auto* Actor=NewObject<UPosadkaHero>(StarletRoom);
        Actor->SetupAttachment(StarletParts[C::Coach]);
        Actor->ForRecording(Friend,0);
        Actor->RegisterComponent();
        return Actor;
    };
    StarletPatient=Lead(false);
    StarletFriend=Lead(true);
    // Считываем риг один раз до запуска камеры и звука тарана.
    // Витя ждёт склейки скрытым, перегрузки при повторе нет.
    TermsCaptain=NewObject<UPosadkaHero>(StarletRoom);
    TermsCaptain->SetupAttachment(Root);
    TermsCaptain->ForCaptain();
    TermsCaptain->RegisterComponent();
    TermsCaptain->SetVisibility(false,true);
    StarletEye=GetWorld()->SpawnActor<ACameraActor>();
    if (!IsValid(StarletEye)) return false;
    auto* Lens=StarletEye->GetCameraComponent();
    Lens->bConstrainAspectRatio=true;
    Lens->SetAspectRatio(2.39f);
    Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    bStarletPaused=Car->IsActorTickEnabled();
    if (bStarletPaused) Car->SetActorTickEnabled(false);
    if (IsValid(PassAudio)) PassAudio->Silence();
    for (auto* Civil:Civilians) if (IsValid(Civil)) Civil->Hide();
    for (auto* Unit:Patrols) if (IsValid(Unit)) Unit->Hide();
    bClashStream=true;
    Stream(Origin,true);
    return Error.IsEmpty() && UpdateClashWorld();
}

bool APosadkaMode::UpdateClashWorld()
{
    namespace C=PosadkaClash;
    const auto& V=Motel.Clash;
    const auto Lights=Motel.Terms.Active() ? PosadkaTerms::Lights(Motel.Terms):C::Lights(V);
    if (!V.Active() || !Motel.Active() || Motel.Number!=92 || Walker || !IsValid(Driver) || !IsValid(Car) || !IsValid(StarletRoom) ||
        TermsProps.Num()<1 || !IsValid(TermsProps[0]) || !TermsProps[0]->IsRegistered() ||
        !IsValid(StarletEye) || !StarletReturn.IsValid() || StarletCar.Get()!=Car ||
        Driver->GetPawn()!=StarletReturn.Get() || (StarletCut>=0 && Driver->GetViewTarget()!=StarletEye) ||
        !IsValid(StarletPatient) || !StarletPatient->HasRole(false) ||
        !IsValid(StarletFriend) || !StarletFriend->HasRole(true) ||
        StarletParts.Num()!=C::Patrol || SpotCars.Num()!=C::Count-C::Patrol ||
        StarletLights.Num()!=int(Lights.size())) return false;
    for (int I=0;I<C::Count;++I)
    {
        USceneComponent* Part=nullptr;
        if (I<C::Patrol) Part=StarletParts[I];
        else Part=SpotCars[I-C::Patrol];
        if (!IsValid(Part) || !Part->IsRegistered() ||
            (I>=C::Patrol && !IsValid(SpotCars[I-C::Patrol]->GetStaticMesh()))) return false;
        Part->SetVisibility(C::Visible(V,I));
        if (I==C::Left || I==C::Right)
        {
            const double Side=I==C::Left ? -1.:1.;
            Part->SetRelativeLocationAndRotation(FVector(-215.,76.*Side,0.),FRotator(0.,-Side*V.DoorAngle(),0.));
        }
        if (I>C::Coach && I<C::Tyre) continue;
        const auto P=C::Position(V,I);
        Part->SetRelativeLocationAndRotation(FVector(P.X,P.Y,P.Z),FRotator(P.Pitch,P.Yaw,P.Roll));
    }
    for (int I=0;I<StarletLights.Num();++I)
    {
        auto* Light=StarletLights[I];
        if (!IsValid(Light)) return false;
        const auto& L=Lights[I];
        Light->SetRelativeLocation(FVector(L.P.X,L.P.Y,L.P.Z));
        if (Motel.Terms.Active())
        {
            Light->SetLightColor(FLinearColor(L.R,L.G,L.B));
            Light->SetAttenuationRadius(L.Range);
        }
        Light->SetIntensity(L.Power);
    }
    if (Motel.Terms.Active())
    {
        if (!UpdateTermsWorld()) return false;
    }
    else for (bool Friend:{false,true})
    {
        auto* Actor=Friend ? StarletFriend:StarletPatient;
        const auto P=C::Where(V,Friend);
        Actor->SetRelativeLocationAndRotation(FVector(P.X,P.Y,P.Z),FRotator(0.,P.Yaw,0.));
        if (StarletCut<0) Actor->SetVisibility(true,true);
        Actor->StarletTake(Motel);
    }
    const auto Frame=Motel.Terms.Active() ? PosadkaTerms::Camera(Motel.Terms):C::Camera(V);
    const auto Point=[this](C::Coord P)
    {
        return StarletRoom->GetActorTransform().TransformPosition(FVector(P.X,P.Y,P.Z));
    };
    const FVector Eye=Point(Frame.Eye),Target=Point(Frame.Target);
    StarletEye->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
    StarletEye->GetCameraComponent()->SetFieldOfView(float(Frame.Fov));
    if (StarletCut<0)
    {
        Driver->SetViewTarget(StarletEye);
        if (Driver->GetViewTarget()!=StarletEye) return false;
    }
    if (StarletCut!=Frame.Cut && Driver->PlayerCameraManager)
        Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    StarletCut=Frame.Cut;
    return true;
}

void APosadkaMode::ReleaseClash(bool bResume)
{
    ReleaseTerms();
    StopBendSound();
    // Камера могла быть уничтожена при смене вида. Опору нужно вернуть
    // даже после сборки мусора, обнулившей ссылку на неё.
    if (!bClashStream) return;
    bClashStream=false;
    if (!bResume || !StarletCar.IsValid()) return;
    Stream(StarletCar.Get()->GetActorLocation(),true);
    if (!Error.IsEmpty() || !IsValid(Car) || Walker || !IsValid(PassAudio)) return;
    for (auto* Civil:Civilians) if (!IsValid(Civil)) return;
    for (auto* Unit:Patrols) if (!IsValid(Unit)) return;
    UpdateTraffic(0.f,false);
}
