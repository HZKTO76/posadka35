// Двор остаётся частью карты. Рельеф читаем до установки заплаток,
// затем их треугольники участвуют в тех же лучах колёс, что и грунт.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaBoxYard.h"
#include "PosadkaFirstCamera.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

PosadkaBox::Pose APosadkaMode::BoxPosition() const
{
    const auto P=Car->GetActorLocation();
    const double Yaw=FMath::DegreesToRadians(Car->GetActorRotation().Yaw);
    return {PosadkaBox::EntryX-.01*P.X,PosadkaBox::EntryY-.01*P.Y,
            -std::cos(Yaw),-std::sin(Yaw),Car->GetVelocity().Size()*.036,
            P.Z*10.+Car->Ride.Clearance(),1000.*(Car->GetActorForwardVector().Z+Car->Ride.Applied.Pitch()),
            1000.*Car->GetActorRightVector().Z};
}

void APosadkaMode::CloseSpotter()
{
    if (IsValid(BoxGuide))
    {
        // Skin и Head регистрируются на общем актёре двора. Удаление
        // родителя лишь отвязывает их, и повторный вызов оставит дубль.
        TArray<USceneComponent*> GuideChildren;
        BoxGuide->GetChildrenComponents(false,GuideChildren);
        for (auto* Part:GuideChildren)
        {
            if (IsValid(Part) && Part->GetOwner()==BoxGuide->GetOwner() &&
                Part->GetAttachParent()==BoxGuide && Part->IsA<UProceduralMeshComponent>())
                Part->DestroyComponent();
        }
        BoxGuide->DestroyComponent();
    }
    BoxGuide=nullptr;
    BoxCue={};
}

bool APosadkaMode::ShowSpotter(float Dt)
{
    using namespace PosadkaBox;
    const auto& P=BoxRun.Here;
    const double Gap=std::hypot(GuideS-P.S,GuideB-P.B);
    if (!BoxRun.Ready || !IsValid(BoxSite) || Gap<1.35 || Gap>29.) return false;
    const bool Utug=Story.Partner()==PosadkaStory::Hero::Utyug;
    if (!IsValid(BoxGuide))
    {
        BoxGuide=NewObject<UPosadkaHero>(BoxSite);
        BoxGuide->SetupAttachment(BoxSite->GetRootComponent());
        BoxGuide->ForRecording(Utug,PosadkaFirst::Costume(Utug));
        BoxGuide->SetRelativeLocation(FVector(GuideS*100.,GuideB*100.,BoxFootZ));
        BoxGuide->RegisterComponent();
        BoxGuide->SetVisibility(true,true);
    }
    if (!BoxGuide->HasRole(Utug)) return false;
    BoxGuide->SetRelativeRotation(FRotator(0.,FMath::RadiansToDegrees(std::atan2(P.B-GuideB,P.S-GuideS)),0.));
    PosadkaSpotter::Sign Command=PosadkaSpotter::Sign::Easy;
    switch (BoxRun.Tell())
    {
    case Signal::Left: Command=PosadkaSpotter::Sign::Left; break;
    case Signal::Right: Command=PosadkaSpotter::Sign::Right; break;
    case Signal::Brake: Command=PosadkaSpotter::Sign::Brake; break;
    case Signal::Stuck: Command=PosadkaSpotter::Sign::Stuck; break;
    case Signal::Clear: Command=PosadkaSpotter::Sign::Clear; break;
    default: break;
    }
    BoxCue.Advance(Command,Dt);
    BoxGuide->SpotterTake(BoxCue);
    return true;
}

void APosadkaMode::UpdateBoxSite()
{
    using namespace PosadkaBox;
    if (bGarage || bMap) return;
    const auto P=BoxPosition();
    if (!P.Valid()) return;
    if (IsValid(BoxSite) && P.StartDistance()>110.)
    {
        CloseSpotter();
        BoxSite->Destroy();
        BoxSite=nullptr;
        BoxRun={};
    }
    if (IsValid(BoxSite)) return;
    BoxRun.Ready=false;
    if (Chapters.Book.Page!=10 || P.StartDistance()>85. || Walker ||
        (std::abs(P.B)<4.2 && P.S>3. && P.S<22.)) return;
    auto* World=GetWorld();
    if (BoxRetryAt>World->GetTimeSeconds()) return;
    BoxRetryAt=World->GetTimeSeconds()+1.;
    const auto Height=[&](double S,double B,double& Out)
    {
        const FVector V(100.*(EntryX-S),100.*(EntryY-B),0.);
        FHitResult Hit;
        if (!World->LineTraceSingleByObjectType(Hit,V+FVector(0,0,290),V-FVector(0,0,90),
            FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionQueryParams(SCENE_QUERY_STAT(BoxFloor),true,Car)) ||
            Hit.bStartPenetrating || Hit.ImpactNormal.Z<.86 || !std::isfinite(Hit.ImpactPoint.Z)) return false;
        Out=Hit.ImpactPoint.Z;
        return true;
    };
    double StartZ,EndZ;
    if (!Height(GuideS,GuideB,BoxFootZ) || !Height(0.,0.,StartZ) || !Height(24.6,0.,EndZ)) return;
    for (int I=0;I<2;++I) for (int J=0;J<=8;++J) for (int K=0;K<=12;++K)
    {
        double& H=BoxRun.Land.Z[I][J][K];
        if (!Height(Crest(I)+(J-4)*.5,(K-6)*.5,H) ||
            (J && std::abs(BoxRun.Land.Z[I][J-1][K]-H)>8.) ||
            (K && std::abs(BoxRun.Land.Z[I][J][K-1]-H)>8.)) return;
    }
    auto* Site=World->SpawnActor<AActor>();
    if (!IsValid(Site)) return;
    auto* Root=NewObject<USceneComponent>(Site);
    Site->SetRootComponent(Root);
    Root->SetWorldLocationAndRotation(FVector(EntryX*100.,EntryY*100.,0.),FRotator(0.,180.,0.));
    Root->RegisterComponent();
    auto* Floor=PosadkaStory::MakeProp(Root,Fill(BoxRun.Land),nullptr);
    auto* Cones=PosadkaStory::MakeProp(Root,Markers(StartZ,EndZ),nullptr);
    if (!IsValid(Floor) || !IsValid(Cones) || !Floor->GetProcMeshSection(0))
    {
        Site->Destroy();
        return;
    }
    FProcMeshSection Road=*Floor->GetProcMeshSection(0);
    Road.bEnableCollision=true;
    Floor->bUseComplexAsSimpleCollision=true;
    Floor->SetCollisionObjectType(ECC_WorldStatic);
    Floor->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Floor->SetProcMeshSection(0,Road);
    Floor->SetVisibility(true);
    Cones->SetVisibility(true);
    BoxSite=Site;
    BoxRun.Ready=true;
}
