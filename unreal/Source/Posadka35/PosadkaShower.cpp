// Один прозрачный меш на все капли. Источники брызг двигаются вместе с колёсами,
// а выброшенные частицы продолжают путь в мировых координатах.
#include "PosadkaShower.h"
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "Camera/PlayerCameraManager.h"
#include "PosadkaCivilCar.h"
#include "PosadkaDownpour.h"
#include "PosadkaRainAudio.h"
#include "PosadkaSpray.h"
#include "CollisionQueryParams.h"
#include "Components/AudioComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"

namespace PosadkaRain
{
static Point FromWorld(FVector V) {return {V.X,V.Y,V.Z};}
static FVector ToWorld(Point V) {return FVector(V.X,V.Y,V.Z);}
static PosadkaSpray::Vec SprayPoint(FVector P) {return {P.X,P.Y,P.Z};}
}

struct FPosadkaDrops
{
    using Point=PosadkaRain::Point;
    using Quad=PosadkaRain::Quad;
    static constexpr int32 Capacity=3072;
    struct Cell { int32 X=0,Y=0; double Height=0.,Until=-1.; };
    struct Visible { Quad Shape; double Depth; };
    TArray<Visible> List;
    TArray<FVector> Vertices;
    TArray<FVector2D> UV,Properties;
    TArray<FColor> Colors;
    std::array<Cell,32*32> Grid{};
    int32 Remaining=0,Previous=0;
    PosadkaRain::Field Field;
    PosadkaRainAudio::Shower Mixer;
    // 0 — машина героя, остальные индексы согласованы с постоянным пулом трафика.
    std::vector<PosadkaSpray::Plume> Trails;
    bool Active=false;
    double Ceiling(UWorld* World,Point P,double Reference)
    {
        // Кэшируем высоту навеса в ячейках по 1,5 м. Новые лучи ограничены
        // бюджетом на кадр даже при телепорте и появлении новых тайлов.
        const int32 X=FMath::FloorToInt(P.X/150.),Y=FMath::FloorToInt(P.Y/150.);
        Cell& C=Grid[(X&31)+32*(Y&31)];
        const bool Match=C.X==X && C.Y==Y && C.Until>0.;
        if (Match && C.Until>=Field.Seconds) return C.Height;
        if (Remaining<=0) return Match?C.Height:Reference;
        --Remaining;
        const FVector Center((X+.5)*150.,(Y+.5)*150.,Reference);
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaRainRoof),true);
        FHitResult Hit;
        const bool Block=World->LineTraceSingleByObjectType(Hit,Center+FVector(0,0,2600),
            Center-FVector(0,0,800),FCollisionObjectQueryParams(ECC_WorldStatic),Params);
        C={X,Y,Block?Hit.ImpactPoint.Z:Reference,Field.Seconds+1.2};
        return C.Height;
    }

    void Render(UProceduralMeshComponent* Mesh,Point Eye)
    {
        const bool First=Vertices.IsEmpty();
        if (First)
        {
            Vertices.Init(FVector::ZeroVector,4*Capacity);
            Colors.Init(FColor(0,0,0,0),4*Capacity);
            Properties.Init(FVector2D(0,1),4*Capacity);
            UV.Reserve(4*Capacity);
            for (int32 I=0;I<Capacity;++I)
            {
                UV.Add(FVector2D(0,0)); UV.Add(FVector2D(1,0));
                UV.Add(FVector2D(1,1)); UV.Add(FVector2D(0,1));
            }
        }
        List.Sort([](const Visible& A,const Visible& B){return A.Depth>B.Depth;});
        const int32 Count=FMath::Min(List.Num(),Capacity);
        for (int32 I=0;I<Count;++I)
        {
            const auto& Q=List[List.Num()-Count+I].Shape;
            const Point P=Q.Center-Eye;
            const double Scale=std::clamp(std::max({Q.Energy.X,Q.Energy.Y,Q.Energy.Z}),1.,16000.);
            const FColor Tint=FLinearColor(float(Q.Energy.X/Scale),float(Q.Energy.Y/Scale),
                float(Q.Energy.Z/Scale),float(Q.Alpha)).ToFColor(false);
            const int32 Base=I*4;
            for(int32 J=0;J<4;++J)
            {
                const FVector2D Corner=UV[Base+J];
                Vertices[Base+J]=PosadkaRain::ToWorld(P+Q.Across*(2.*Corner.X-1.)+Q.Along*(2.*Corner.Y-1.));
                Colors[Base+J]=Tint;
                Properties[Base+J]=FVector2D(static_cast<int>(Q.Mask),Scale);
            }
        }
        for(int32 I=Count*4;I<Previous*4;++I) Vertices[I]=FVector::ZeroVector;
        Previous=Count;
        if (First)
        {
            TArray<int32> Triangles;
            Triangles.Reserve(Capacity*6);
            for(int32 I=0;I<4*Capacity;I+=4) Triangles.Append({I,I+1,I+2,I,I+2,I+3});
            Mesh->CreateMeshSection(0,Vertices,Triangles,{},UV,Properties,{},{},Colors,{},false);
        }
        else Mesh->UpdateMeshSection(0,Vertices,{},UV,Properties,{},{},Colors,{});
        Mesh->SetVisibility(Count>0);
    }
};

APosadkaShower::APosadkaShower()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork;
    Sheet=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("RainAndSpray"));
    SetRootComponent(Sheet);
    Sheet->SetMobility(EComponentMobility::Movable);
    Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Sheet->SetCanEverAffectNavigation(false);
    Sheet->SetCastShadow(false);
    Sheet->SetVisibility(false);
    Bed=CreateDefaultSubobject<UAudioComponent>(TEXT("RainSound"));
    Bed->SetupAttachment(Sheet);
    Bed->bAllowSpatialization=false;
    Bed->bAutoActivate=false;
    Bed->bAutoDestroy=false;
}

bool APosadkaShower::Start(APosadkaMode* InGame)
{
    auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Posadka/Materials/M_Rain.M_Rain"));
    auto* Values=GetWorld()->GetParameterCollectionInstance(InGame->WeatherParams);
    if (!Material || !Values || !Values->SetScalarParameterValue(TEXT("RainAmount"),0.f) ||
        !Values->SetScalarParameterValue(TEXT("RainSeconds"),0.f)) return false;
    Sheet->SetMaterial(0,Material);
    Game=InGame;
    Drops=MakeShared<FPosadkaDrops>();
    Drops->Trails.resize(1+Game->Civilians.Num());
    return true;
}

bool APosadkaShower::HasRain() const
{
    return Drops && Drops->Active && Sheet->IsVisible() && Drops->Previous>0;
}

void APosadkaShower::HideWeather()
{
    if (!Drops || !Drops->Active) return;
    if (IsValid(Game))
        if (auto* Values=GetWorld()->GetParameterCollectionInstance(Game->WeatherParams))
            Values->SetScalarParameterValue(TEXT("RainAmount"),0.f);
    Drops->Active=false;
    Drops->Field.HasEye=false;
    for (auto& Trail:Drops->Trails) Trail.Reset();
    Sheet->SetVisibility(false);
    UpdateBed(0.);
}

void APosadkaShower::EndPlay(const EEndPlayReason::Type Reason)
{
    HideWeather();
    Game=nullptr;
    Super::EndPlay(Reason);
}

void APosadkaShower::Tick(float Dt)
{
    Super::Tick(Dt);
    if (IsValid(Game) && IsValid(Game->Car) && IsValid(Game->Driver) && Game->Error.IsEmpty()) UpdateRain(Dt);
    else HideWeather();
}

void APosadkaShower::UpdateBed(double Amount)
{
    if (Amount<.001)
    {
        if (Wave)
        {
            Bed->Stop();
            Bed->SetSound(nullptr);
            Wave=nullptr;
            Drops->Mixer.Reset();
        }
        return;
    }
    if (!Game->Driver->IsLocalController() || GetNetMode()==NM_DedicatedServer) return;
    const bool Begin=!Wave;
    if (Begin)
    {
        Wave=NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(48000,false);
        Wave->NumChannels=2;
        Wave->Duration=INDEFINITELY_LOOPING_DURATION;
        Bed->SetSound(Wave);
    }
    constexpr int32 Frames=3840;
    const int32 Count=Frames-FMath::Clamp(Wave->GetAvailableAudioByteCount()/4,0,Frames);
    if (Count>0)
    {
        int16 PCM[2*Frames];
        Drops->Mixer.Render(PCM,Count,Amount,Game->Car->GetSpeedKmh(),!Game->Walker);
        Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM),4*Count);
    }
    if (Begin) Bed->Play();
}

void APosadkaShower::UpdateRain(float Dt,bool Test)
{
    using namespace PosadkaRain;
    const auto Conditions=Game->Weather.Read();
    const double Rainfall=Game->Weather.Rain.Value();
    if (Game->bGarage || (Rainfall<.001 && Conditions.Wet<.001))
    {
        HideWeather();
        return;
    }
    FVector Location;
    FRotator Rotation;
    Game->Driver->GetPlayerViewPoint(Location,Rotation);
    APosadkaCar* Player=Game->Car;
    if (Test)
    {
        Location=Player->GetActorLocation()+FVector(-520,0,265);
        Rotation=FRotator(-12,0,0);
    }
    SetActorLocation(Location);
    auto& R=*Drops;
    R.Active=true;
    View Camera;
    Camera.Eye=FromWorld(Location);
    Camera.Front=FromWorld(Rotation.Vector());
    Camera.Amount=Rainfall;
    Camera.SunLux=Conditions.SunLux;
    Camera.Sky=Conditions.Sky;
    if (R.Field.HasEye && (Camera.Eye-R.Field.Last).Squared()>25000000.)
    {
        R.Grid.fill({});
        for (auto& Trail:R.Trails) Trail.Reset();
    }
    R.Field.Advance(Dt,Camera.Eye);
    Camera.Motion=R.Field.Motion;
    if (auto* Values=GetWorld()->GetParameterCollectionInstance(Game->WeatherParams))
    {
        Values->SetScalarParameterValue(TEXT("RainAmount"),float(Rainfall));
        if (Rainfall>0.)
            Values->SetScalarParameterValue(TEXT("RainSeconds"),float(std::fmod(R.Field.Seconds,1024.)));
    }
    const auto AddLight=[&Camera](USpotLightComponent* Cone,double Power)
    {
        if (Cone && Cone->IsVisible() && Cone->Intensity>0.f)
            Camera.Nearest({FromWorld(Cone->GetComponentLocation()),FromWorld(Cone->GetForwardVector()),Power});
    };
    for (auto* Lamp:Game->Headlights) AddLight(Lamp,18.);
    for (auto* Lamp:Game->StreetLights) AddLight(Lamp,17.*Conditions.Lamps);
    for (const auto* Vehicle:Game->Civilians)
        if (IsValid(Vehicle) && !Vehicle->IsHidden())
            for (auto* Lamp:Vehicle->Beams) AddLight(Lamp,11.);

    int32 W=0,H=0;
    Game->Driver->GetViewportSize(W,H);
    const auto& Manager=Game->Driver->PlayerCameraManager;
    const double HFov=Test || !Manager ? 90. : FMath::Clamp(double(Manager->GetFOVAngle()),45.,145.);
    const double TanH=FMath::Tan(HFov*UE_DOUBLE_PI/360.);
    const double TanV=TanH*(W>0 && H>0 ? double(H)/W : 9./16.);
    const Point Side=FromWorld(Rotation.RotateVector(FVector::RightVector));
    const Point Up=FromWorld(Rotation.RotateVector(FVector::UpVector));
    R.List.Reset();
    const auto Emit=[&](Quad Q)
    {
        const Point Delta=Q.Center-Camera.Eye;
        const double Depth=Delta.Dot(Camera.Front);
        const double Edge=2.*std::sqrt(Q.Along.Squared()+Q.Across.Squared());
        if (Q.Alpha<.003 || std::abs(Delta.Dot(Side))>Depth*TanH+Edge ||
            std::abs(Delta.Dot(Up))>Depth*TanV+Edge) return;
        R.List.Add(FPosadkaDrops::Visible{Q,Depth});
    };
    if (Conditions.Wet>.001)
    {
        for (int32 Row=0;Row<int32(R.Trails.size());++Row)
        {
            auto& Trail=R.Trails[Row];
            APosadkaCivilCar* Civil=Row ? Game->Civilians[Row-1] : nullptr;
            const auto* Vehicle=Row ? static_cast<AActor*>(Civil) : static_cast<AActor*>(Player);
            if (!IsValid(Vehicle) || Vehicle->IsHidden() || FVector::DistSquared(Location,Vehicle->GetActorLocation())>3300.*3300.)
            {
                Trail.Reset();
                continue;
            }
            std::array<PosadkaSpray::Wheel,4> Axles{};
            for(int32 I=0;I<4;++I)
            {
                const USceneComponent* Hub=Civil ? static_cast<USceneComponent*>(Civil->Wheels[I]) : Player->Hubs[I];
                FVector Hit=Hub->GetComponentLocation();
                Hit.Z=Civil?Civil->RoadZ[I]:Player->RoadZ[I];
                // В потоке шина вращается вокруг поперечной оси, направление
                // получаем через её ось, чтобы вращение не влияло на выброс.
                const FVector Axis=FVector::CrossProduct(Hub->GetRightVector(),FVector::UpVector).GetSafeNormal();
                const bool Touch=Civil ? Civil->ContactPatch[I] : Player->ContactPatch[I] && !Player->IsParked();
                Axles[I]={SprayPoint(Hit),SprayPoint(Axis),Touch};
            }
            Trail.Tick(Dt,Conditions.Wet,Axles,Civil ? .30 : 1.);
            for(const auto& Part:Trail.Particles())
            {
                const Point P{Part.Center.X,Part.Center.Y,Part.Center.Z};
                const Point Diff=P-Camera.Eye;
                const double Depth=Diff.Dot(Camera.Front);
                if (Depth<18. || Depth*Depth<.06*Diff.Squared()) continue;
                const double Fade=1.-PosadkaWeather::Smooth(2100.,3150.,std::sqrt(Diff.Squared()));
                const Point Speed{Part.Velocity.X,Part.Velocity.Y,Part.Velocity.Z};
                // В потоке частиц втрое меньше. Взвесь представляет больший
                // объём воды, иначе шлейф исчезает за боковиной шины.
                const double Size=Part.Radius*(Civil && Part.Mist ? 1.8 : 1.);
                Emit(Sprite(Camera,P,Speed,Size,Part.Alpha*Fade*(Civil ? 1.4 : 1.),Part.Mist?Kind::Haze:Kind::Splash));
            }
        }
    }
    else for (auto& Trail:R.Trails) Trail.Reset();
    if (Rainfall>.001)
    {
        R.Field.Init();
        R.Remaining=24;
        const bool OnFoot=IsValid(Game->Walker);
        const Point Listener=OnFoot ? FromWorld(Game->Walker->GetActorLocation())+Point{0,0,63}
            : FromWorld(Player->GetActorLocation())+Point{0,0,155};
        const double Z=Listener.Z-155.;
        auto* World=GetWorld();
        auto Roof=[&](Point P){return R.Ceiling(World,P,Z);};
        const bool Covered=Roof(Listener)>Listener.Z+8.;
        R.Field.Draw(Camera,Roof,Emit);
        if (!Test) UpdateBed(Rainfall*(Covered ? .32 : 1.));
    }
    else UpdateBed(0.);
    if (!R.List.IsEmpty()) R.Render(Sheet,Camera.Eye);
    else Sheet->SetVisibility(false);
}
