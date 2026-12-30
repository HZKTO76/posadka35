// Игра подаёт короткие пакеты по часам истории. При потере фокуса
// очередь выбрасывается сразу, без доигрывания удара за кадром.
#include "PosadkaFinaleAudio.h"
#include "PosadkaMode.h"
#include "Components/AudioComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "Sound/SoundWaveProcedural.h"

void APosadkaMode::StopFinaleAudio()
{
    if (FinaleFocus.IsValid())
    {
        if (FSlateApplication::IsInitialized())
            FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(FinaleFocus);
        FinaleFocus.Reset();
    }
    if (IsValid(FinaleSound))
    {
        FinaleSound->Stop();
        FinaleSound->SetSound(nullptr);
        FinaleSound->DestroyComponent();
    }
    FinaleSound=nullptr;
    FinaleWave=nullptr;
    FinaleMix={};
}

void APosadkaMode::FinaleAudio()
{
    using FTrack=PosadkaSound::FinaleTrack;
    const bool bForeground=GetNetMode()!=NM_DedicatedServer && FSlateApplication::IsInitialized() &&
        FSlateApplication::Get().IsActive();
    if (!FTrack::Enabled(Story,bForeground))
    {
        StopFinaleAudio();
        return;
    }
    constexpr int32 FrameBytes=FTrack::Channels*sizeof(int16);
    int32 Pending=IsValid(FinaleWave) ? FinaleWave->GetAvailableAudioByteCount()/FrameBytes:0;
    const bool bRestart=!IsValid(FinaleSound) || !IsValid(FinaleWave) || FinaleMix.Restart(Story,Pending);
    if (bRestart)
    {
        StopFinaleAudio();
        Pending=0;
        FinaleMix.Start(Story);
        FinaleSound=NewObject<UAudioComponent>(this);
        FinaleSound->bAutoActivate=false;
        FinaleSound->bAutoDestroy=false;
        FinaleSound->bAllowSpatialization=false;
        FinaleSound->RegisterComponent();
        FinaleWave=NewObject<USoundWaveProcedural>(this);
        FinaleWave->SetSampleRate(FTrack::Rate,false);
        FinaleWave->NumChannels=FTrack::Channels;
        FinaleWave->Duration=INDEFINITELY_LOOPING_DURATION;
        FinaleSound->SetSound(FinaleWave);
        FinaleFocus=FSlateApplication::Get().OnApplicationActivationStateChanged().AddWeakLambda(
            this,[this](bool bActive){if (!bActive) StopFinaleAudio();});
    }
    int16 Buffer[FTrack::Buffer*FTrack::Channels];
    const int32 Count=FinaleMix.Fill(Story,Pending,Buffer);
    FinaleMix.Playback(Story,StoryMaster,Count,Buffer);
    if (Count>0) FinaleWave->QueueAudio(reinterpret_cast<const uint8*>(Buffer),Count*FrameBytes);
    if (bRestart) FinaleSound->Play();
}
