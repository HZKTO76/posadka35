// Процедурный поток мастерской. Только игровой поток изменяет состояние RoomTone.
#include "PosadkaMode.h"
#include "PosadkaRoomTone.h"
#include "PosadkaFirstFoley.h"
#include "PosadkaEncoreFoley.h"
#include "PosadkaCar.h"
#include "Components/AudioComponent.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

void APosadkaMode::LoadStoryMaster()
{
    if (GetNetMode()==NM_DedicatedServer || StoryMaster.Ready()) return;
    const auto Path=FPaths::ProjectContentDir() / TEXT("PosadkaData/runtime/music/r02.mp3");
    TArray<uint8> File;
    if (IFileManager::Get().FileSize(*Path)!=PosadkaSound::Master::Bytes ||
        !FFileHelper::LoadFileToArray(File,*Path) || !StoryMaster.Load(File.GetData(),File.Num()))
        UE_LOG(LogTemp,Warning,TEXT("YA TSAREV — нет мастер-записи. Воспоминания идут только с шумами бокса."));
}

void APosadkaMode::GarageAudio(int32 Event)
{
    using FRoom = PosadkaSound::RoomTone;
    if (Event < 0)
    {
        if (RoomAudio)
        {
            RoomAudio->Stop();
            RoomAudio->DestroyComponent();
            RoomAudio = nullptr;
        }
        RoomWave = nullptr;
        FirstAudioNext=-1.;
        RoomTone.Reset();
        return;
    }
    if (GetNetMode() == NM_DedicatedServer) return;
    const bool bStarting = !RoomWave;
    if (bStarting)
    {
        const FString Folder = FPaths::ProjectContentDir() / TEXT("PosadkaData/runtime/fx");
        for (int32 I = 0; I < FRoom::ClipCount; ++I)
        {
            auto& Clip = RoomTone.Clips[I];
            if (!Clip.empty()) continue;
            const FString Path = Folder / FString::Printf(TEXT("%s.pcm"), UTF8_TO_TCHAR(FRoom::Names[I]));
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes, *Path) || Bytes.Num() < 64 || Bytes.Num() % 2)
            {
                UE_LOG(LogTemp, Warning, TEXT("Posadka35: invalid PCM %s"), *Path);
                continue;
            }
            Clip.resize(Bytes.Num() / 2);
            FMemory::Memcpy(Clip.data(), Bytes.GetData(), Bytes.Num());
        }
        RoomAudio = NewObject<UAudioComponent>(this);
        RoomAudio->bAutoActivate = false;
        RoomAudio->bAutoDestroy = false;
        RoomAudio->bAllowSpatialization = false;
        RoomAudio->bIsUISound = true;
        RoomAudio->RegisterComponent();
        RoomWave = NewObject<USoundWaveProcedural>(this);
        RoomWave->SetSampleRate(FRoom::Rate, false);
        RoomWave->NumChannels = FRoom::Channels;
        RoomWave->Duration = INDEFINITELY_LOOPING_DURATION;
        RoomAudio->SetSound(RoomWave);
    }
    RoomTone.Trigger(Event);
    // Буфер 50 мс. Отсчёты после щелчка идут поверх фона без перезапуска петель.
    constexpr int32 Target = FRoom::Rate / 20;
    constexpr int32 FrameBytes = FRoom::Channels * sizeof(int16);
    const int32 Frames = Target - FMath::Clamp(RoomWave->GetAvailableAudioByteCount() / FrameBytes, 0, Target);
    if (Frames > 0)
    {
        int16 Buffer[Target * FRoom::Channels];
        RoomTone.Mix(Buffer, Frames);
        if (Debut.Open())
        {
            static_assert(FRoom::Rate==48000 && FRoom::Channels==2);
            const double Wait=Debut.KeyWait();
            const double At=PosadkaFirst::Packet(FirstAudioNext,Debut.Time+Wait,Target-Frames,Frames);
            PosadkaFirst::Foley(Buffer,Frames,At,Debut.Delay(),Wait);
            StoryMaster.FirstRow(Buffer,Frames,At,Debut.Delay(),Wait);
        }
        else if (Remix.Open())
        {
            const double At=PosadkaFirst::Packet(FirstAudioNext,Remix.Time,Target-Frames,Frames);
            PosadkaEncore::Foley(Buffer,Frames,At,Remix.Sampled);
            StoryMaster.OnTheBet(Buffer,Frames,At);
        }
        if (bBenchEnabled)
        {
            static_assert(FRoom::Rate==PosadkaSound::Impact::Rate && FRoom::Channels==2);
            int16 Pulse[Target]{};
            Car->MixImpact(Pulse,Frames);
            for (int I=0;I<Frames*2;++I)
                Buffer[I]=int16(FMath::Clamp(int32(Buffer[I])+Pulse[I/2],-32768,32767));
        }
        RoomWave->QueueAudio(reinterpret_cast<const uint8*>(Buffer), Frames * FrameBytes);
    }
    if (bStarting || !RoomAudio->IsPlaying()) RoomAudio->Play();
}
