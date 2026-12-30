// Маяк живёт только возле стоящей машины. Трафик и сирены игрока управляются отдельно.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaCivilCar.h"
#include "PosadkaWalker.h"
#include "PosadkaDitchSound.h"
#include "Components/AudioComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundWaveProcedural.h"

void APosadkaMode::StopBeacon()
{
    if (IsValid(DitchAudio))
    {
        DitchAudio->Stop();
        DitchAudio->SetSound(nullptr);
        DitchAudio->DestroyComponent();
    }
    DitchAudio=nullptr;
    DitchWave=nullptr;
    DitchMix={};
}

void APosadkaMode::UpdateDitchWorld(float Dt)
{
    auto& E=Ditch.Ear;
    E={};
    const auto& B=Chapters.Book;
    const bool Active=B.Page==5;
    const auto Site=PosadkaDitch::NearClub(B.First(3));
    const bool Foot=IsValid(Walker);
    const FVector P=Foot ? Walker->GetActorLocation():Car->GetActorLocation();
    FVector Eye;
    FRotator Look;
    Driver->GetPlayerViewPoint(Eye,Look);
    E.Locate(Site,.01*P.X,.01*P.Y,FMath::DegreesToRadians(double(Look.Yaw)));
    const FVector Target(100.*Site.X,100.*Site.Y,0.);
    // После спасения оставляем машину на обочине до отъезда.
    if (IsValid(LostCar) && (LostCar->IsHidden() ? (!Active || E.M>155.):FVector::DistSquared2D(P,LostCar->GetActorLocation())>18000.*18000.)) ClearLostCar();
    // В читке можно откатить выбор пути, не выезжая из зоны развилки.
    if (Active && IsValid(LostCar) && !LostCar->IsHidden() &&
        FVector::DistSquared2D(Target,LostCar->GetActorLocation())>=100.) ClearLostCar();
    if (Active && E.M<=155. && !bGarage)
    {
        const bool Same=IsValid(LostCar) && !LostCar->IsHidden() && FVector::DistSquared2D(Target,LostCar->GetActorLocation())<100.;
        // При загрузке рядом с местом ДТП не накрываем своим кузовом игрока.
        if (!Same)
        {
            E.MoveCar=FVector::DistSquared2D(Target,Car->GetActorLocation())<=500.*500.;
            E.StepBack=Foot && E.M<=5.;
        }
        if (!E.MoveCar && !E.StepBack)
            E.Ready=PlaceLostCar(Site.X,Site.Y,Site.Yaw,Dt);
    }
    else if (IsValid(LostCar) && !LostCar->IsHidden()) PlaceLostCar(Site.X,Site.Y,Site.Yaw,Dt);
    if (Foot && E.Ready)
    {
        E.Standing=Driver->GetPawn()==Walker && Walker->HasHero() &&
            Walker->GetCharacterMovement()->IsMovingOnGround() && Walker->GetVelocity().SizeSquared()<100. &&
            FMath::Abs(P.Z-LostCar->GetActorLocation().Z)<165.;
    }
    if (!E.Ready || Ditch.Pull || Ditch.Freed || Chapters.Open || bMap || bGarage ||
        Pursuit.Stars || !ChapterRole() || GetNetMode()==NM_DedicatedServer)
    {
        if (DitchAudio || DitchWave) StopBeacon();
        return;
    }
    using Radio=PosadkaDitch::Radio;
    const bool Start=!IsValid(DitchAudio) || !IsValid(DitchWave);
    if (Start)
    {
        StopBeacon();
        LoadStoryMaster();
        DitchMix.Samples=PosadkaDitch::Beacon(&StoryMaster);
        const double At=std::fmod(std::max(0.,double(LostCar->GetGameTimeSinceCreation())),8.);
        DitchMix.Index=2*size_t(At*48000.);
        DitchAudio=NewObject<UAudioComponent>(this);
        DitchAudio->bAutoActivate=false;
        DitchAudio->bAutoDestroy=false;
        DitchAudio->bAllowSpatialization=false;
        DitchAudio->RegisterComponent();
        DitchWave=NewObject<USoundWaveProcedural>(this);
        DitchWave->SetSampleRate(48000,false);
        DitchWave->NumChannels=2;
        DitchWave->Duration=INDEFINITELY_LOOPING_DURATION;
        DitchAudio->SetSound(DitchWave);
    }
    int16 Block[Radio::Block*2];
    constexpr int32 Bytes=sizeof(Block);
    for (int32 N=DitchWave->GetAvailableAudioByteCount();N<8*Bytes;N+=Bytes)
    {
        DitchMix.Mix(E,Block);
        DitchWave->QueueAudio(reinterpret_cast<const uint8*>(Block),Bytes);
    }
    if (Start) DitchAudio->Play();
}
