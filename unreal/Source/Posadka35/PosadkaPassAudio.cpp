// Чтение петель выполняется единожды, тот же PCM-микшер используется для записи повторов.
#include "PosadkaPassAudio.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

UPosadkaPassAudio::UPosadkaPassAudio(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    bAutoActivate=false;
    bAutoDestroy=false;
    bAllowSpatialization=false;
}

bool UPosadkaPassAudio::LoadLoops()
{
    const FString Folder=FPaths::ProjectContentDir()/TEXT("PosadkaData/runtime/fx");
    for (size_t I=0;I<TrafficMixer.Clips.size();++I)
    {
        const FString File=Folder/FString::Printf(TEXT("%s.pcm"),UTF8_TO_TCHAR(TrafficMixer.Names[I]));
        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes,*File) || Bytes.Num()<64 || Bytes.Num()%2)
        {
            // В старом пакете может отсутствовать только wtyre.
            if (I+1==TrafficMixer.Clips.size()) continue;
            return false;
        }
        auto& Loop=TrafficMixer.Clips[I];
        Loop.resize(Bytes.Num()/2);
        FMemory::Memcpy(Loop.data(),Bytes.GetData(),Bytes.Num());
    }
    return TrafficMixer.Ready();
}

void UPosadkaPassAudio::Silence()
{
    if (!PassWave) return;
    Stop();
    SetSound(nullptr);
    PassWave=nullptr;
    TrafficMixer.Reset();
}

void UPosadkaPassAudio::Update(const PosadkaTraffic::Flow& Traffic,const PosadkaTraffic::Occupant& Listener,
                               APlayerController* Driver,float Wetness,bool Restart)
{
    if (Restart) Silence();
    if (bLoadFailed || !Driver || !Driver->IsLocalController() || !GetWorld() ||
        GetWorld()->GetNetMode()==NM_DedicatedServer) return;
    const bool bStartPass=!PassWave;
    if (bStartPass)
    {
        if (!TrafficMixer.Ready() && !LoadLoops())
        {
            UE_LOG(LogTemp,Warning,TEXT("Posadka35: invalid traffic PCM in PosadkaData/runtime/fx"));
            bLoadFailed=true;
            return;
        }
        PassWave=NewObject<USoundWaveProcedural>(this);
        PassWave->SetSampleRate(PosadkaPassBy::Mixer::Rate,false);
        PassWave->NumChannels=2;
        PassWave->Duration=INDEFINITELY_LOOPING_DURATION;
        SetSound(PassWave);
    }
    FVector EyeLocation;
    FRotator EyeRotation;
    Driver->GetPlayerViewPoint(EyeLocation,EyeRotation);
    const FVector Right=EyeRotation.RotateVector(FVector::RightVector);
    const PosadkaPassBy::Listener Ear{EyeLocation.X*.01,EyeLocation.Y*.01,Right.X,Right.Y,Listener.Vx,Listener.Vy};
    // До 80 мс в очереди, четыре байта на стереокадр. Игровой поток владеет микшером.
    constexpr int32 Frames=16*PosadkaPassBy::Mixer::Block;
    const int32 Pending=FMath::Clamp(PassWave->GetAvailableAudioByteCount()/4,0,Frames);
    int16 Buffer[Frames*2];
    int32 Count=0;
    while (Count+Pending<Frames)
    {
        TrafficMixer.Mix(Buffer+2*Count,Traffic.Slots,Ear,Wetness);
        Count+=PosadkaPassBy::Mixer::Block;
    }
    if (Count) PassWave->QueueAudio(reinterpret_cast<const uint8*>(Buffer),4*Count);
    if (bStartPass) Play();
}
