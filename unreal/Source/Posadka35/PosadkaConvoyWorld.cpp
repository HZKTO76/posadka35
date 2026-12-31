#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaConvoyTraffic.h"
#include "PosadkaSoundcheckVan.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

namespace PosadkaConvoy
{
enum Piece {Body,Pane,DoorLeft,DoorRight,Wheel,Mic=Wheel+4,Rope,Total};

inline PosadkaStory::Handset::Mesh Cable()
{
    using namespace PosadkaStory::FirstDeck::Detail;
    using namespace PosadkaStory::Handset;
    Mesh M;
    // Стропа с двумя световозвращающими метками. Растягивается по X.
    Shell(M,{0.,0.,0.},Axis::Back,4.6,.91,100.,.41,{0xb43708,.75f,.01f},3,.15);
    for (double X:{26.,68.})
        Shell(M,{X,0.,0.},Axis::Back,4.78,1.06,5.,.46,{0xf3c882,.33f,.12f},3,.15);
    return M;
}
}

void APosadkaMode::ClearConvoy()
{
    if (IsValid(SoundVan)) SoundVan->Destroy();
    SoundVan=nullptr;
    SoundParts.Reset();
    SoundLamps.Reset();
}

bool APosadkaMode::ConvoyPresent() const
{
    return IsValid(SoundVan) && SoundParts.Num()==PosadkaConvoy::Total &&
        !SoundParts.ContainsByPredicate([](const auto* Part){return !IsValid(Part);}) &&
        SoundLamps.Num()==2 &&
        !SoundLamps.ContainsByPredicate([](const auto* Lamp){return !IsValid(Lamp);});
}

double APosadkaMode::ConvoyClear() const
{
    if (!IsValid(Car)) return 0.;
    const auto P=Car->GetActorLocation(),F=Car->GetActorForwardVector();
    double Gap=PosadkaConvoy::Free(Convoy.At,{P.X*.01,P.Y*.01,std::atan2(F.Y,F.X)});
    for (const auto& Slot:Traffic.Slots)
        if (Slot.Active()) Gap=std::min(Gap,PosadkaConvoy::Free(Convoy.At,Slot.Car));
    for (const auto& Unit:Pursuit.Units)
        if (Unit.Active()) Gap=std::min(Gap,PosadkaConvoy::Free(Convoy.At,Unit.Car));
    return Gap;
}

void APosadkaMode::UpdateConvoy()
{
    namespace C=PosadkaConvoy;
    namespace Cargo=PosadkaSoundcheck::Van;
    if (!IsValid(Car)) {ClearConvoy();return;}
    const auto P=Car->GetActorLocation();
    if (Chapters.Book.Page!=47)
    {
        // Фургон не исчезает в зеркале после принятия микрофона.
        if (!IsValid(SoundVan) || FVector::DistSquared2D(P,SoundVan->GetActorLocation())>16000.*16000.)
            ClearConvoy();
        return;
    }
    const auto& V=Convoy;
    const auto A=C::Place(V.At);
    const FVector Base(A.X*100.,A.Y*100.,A.Z*100.);
    const double D2=FVector::DistSquared2D(P,Base);
    if (D2>29000.*29000.) {ClearConvoy();return;}
    if (SoundVan && !ConvoyPresent()) {ClearConvoy();return;}
    const FRotator Aim(FMath::RadiansToDegrees(A.Pitch),FMath::RadiansToDegrees(A.Yaw),0.);
    if (!SoundVan)
    {
        if (D2>21000.*21000. || D2<530.*530. || Walker || Chapters.Open || ConvoyClear()<=0.) return;
        auto* World=GetWorld();
        if (!World) return;
        SoundVan=World->SpawnActor<AActor>();
        if (!IsValid(SoundVan)) {ClearConvoy();return;}
        auto* Root=NewObject<USceneComponent>(SoundVan);
        SoundVan->SetRootComponent(Root);
        Root->SetMobility(EComponentMobility::Movable);
        Root->SetWorldLocationAndRotation(Base,Aim);
        Root->RegisterComponent();
        auto* Shell=NewObject<UBoxComponent>(SoundVan);
        Shell->SetupAttachment(Root);
        Shell->InitBoxExtent(FVector(222.,98.,107.));
        Shell->SetRelativeLocation(FVector(0.,0.,113.));
        Shell->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Shell->SetCollisionResponseToAllChannels(ECR_Block);
        Shell->SetGenerateOverlapEvents(false);
        Shell->RegisterComponent();
        const auto Add=[&](const PosadkaStory::Handset::Mesh& Section)
        {
            auto* Mesh=PosadkaStory::MakeProp(Root,Section,nullptr);
            SoundParts.Add(Mesh);
            if (IsValid(Mesh)) Mesh->SetVisibility(true);
        };
        Add(Cargo::Body());Add(PosadkaMedic::Windshield());
        for (int Side:{-1,1}) Add(Cargo::Door(Side));
        for (int I=0;I<4;++I) Add(PosadkaMedic::Wheel(I%2 ? 1:-1));
        Add(Cargo::Microphone());Add(C::Cable());
        for (double Side:{-1.,1.})
        {
            auto* Lamp=NewObject<UPointLightComponent>(SoundVan);
            Lamp->SetupAttachment(Root);
            Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->SetRelativeLocation(FVector(-221.,84.5*Side,116.));
            Lamp->SetIntensityUnits(ELightUnits::Lumens);
            Lamp->SetSourceRadius(4.f);
            Lamp->SetAttenuationRadius(135.f);
            Lamp->SetLightColor(FLinearColor(1.f,.25f,.018f));
            Lamp->SetCastShadows(false);
            Lamp->SetIntensity(0.f);
            Lamp->RegisterComponent();
            SoundLamps.Add(Lamp);
        }
        auto* Glass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/MI_2.MI_2"));
        if (!Glass || !ConvoyPresent()) {ClearConvoy();return;}
        SoundParts[C::Pane]->SetMaterial(0,Glass);
        SoundParts[C::Rope]->SetAbsolute(true,true,true);
    }
    SoundVan->SetActorLocationAndRotation(Base,Aim);
    for (int I=0;I<4;++I)
    {
        const int Side=I%2 ? 1:-1;
        if (I<2)
        {
            SoundParts[C::DoorLeft+I]->SetRelativeLocationAndRotation(FVector(-215.,76.*Side,0.),
                FRotator(0.,-Side*V.Doors(),0.));
            SoundLamps[I]->SetIntensity(V.Flash() ? 180.f:0.f);
        }
        SoundParts[C::Wheel+I]->SetRelativeLocationAndRotation(FVector(I<2 ? 115.:-115.,73.*Side,37.),
            FRotator(-FMath::RadiansToDegrees(V.At/.37),I<2 ? FMath::RadiansToDegrees(A.Steer):0.,0.));
    }
    const bool Loading=V.Playing==C::Cue::Rescue;
    const double Lift=Loading ? std::clamp((V.T-1.36)/.75,0.,1.):0.;
    SoundParts[C::Mic]->SetRelativeLocation(FVector(-78.*Lift,0.,24.*std::sin(2.*Lift)));
    SoundParts[C::Mic]->SetVisibility(Loading ? V.T+1.e-6<2.1:ConvoyOrder.Pick!=1 || V.Phase==C::Leg::Return);
    auto* Line=SoundParts[C::Rope];
    const bool Hitch=V.Phase==C::Leg::Haul && (V.Playing!=C::Cue::Crew || V.T+1.e-6>=2.1);
    Line->SetVisibility(Hitch);
    if (Hitch)
    {
        const auto Start=SoundVan->GetActorTransform().TransformPositionNoScale(FVector(223.,0.,38.));
        const auto Stop=Car->GetActorTransform().TransformPositionNoScale(FVector(-197.,0.,32.));
        const auto Link=Stop-Start;
        const double Length=std::sqrt(Link.SizeSquared());
        if (Length<20. || Length>1250.) {Line->SetVisibility(false);return;}
        const auto Angle=FRotator(FMath::RadiansToDegrees(std::asin(Link.Z/Length)),
            FMath::RadiansToDegrees(std::atan2(Link.Y,Link.X)),0.);
        Line->SetWorldLocationAndRotation(Start,Angle);
        Line->SetRelativeScale3D(FVector(.01*Length,1.,1.));
    }
}
