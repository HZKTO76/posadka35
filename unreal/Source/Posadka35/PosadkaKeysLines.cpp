#include "PosadkaKeysLines.h"
#include "PosadkaMode.h"
#include "Components/AudioComponent.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

namespace PosadkaStory::Keys
{
std::vector<int16_t> Load(Cue At,EncoreBed* Bed)
{
    if (Bed) *Bed={};
    if (!At.Part) return {};
    const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaStory/Voices/Keys")/
        (FString(UTF8_TO_TCHAR(At.Part->Key))+TEXT(".pcm"));
    const auto Bytes=IFileManager::Get().FileSize(*Path);
    TArray<uint8> Pcm;
    if (Bytes<0 || !Size(*At.Part,size_t(Bytes)) ||
        !FFileHelper::LoadFileToArray(Pcm,*Path) || Pcm.Num()!=Bytes) return {};
    return Render(At,Pcm.GetData(),Pcm.Num(),Bed);
}
}

struct FPosadkaKeysPlayer
{
    PosadkaStory::Keys::Cursor Clock;
    PosadkaStory::Keys::EncoreBed Bed;
    TWeakObjectPtr<UAudioComponent> Voice;
    FDelegateHandle Focus;
};

void APosadkaMode::StopKeysAudio()
{
    if (!KeysPlayer) return;
    if (Remix.Open() && IsValid(RoomAudio)) RoomAudio->SetVolumeMultiplier(1.f);
    if (KeysPlayer->Focus.IsValid() && FSlateApplication::IsInitialized())
        FSlateApplication::Get().OnApplicationActivationStateChanged().Remove(KeysPlayer->Focus);
    if (KeysPlayer->Voice.IsValid()) KeysPlayer->Voice->Stop();
    KeysPlayer.Reset();
}

void APosadkaMode::UpdateKeysAudio()
{
    namespace Dub=PosadkaStory::Keys;
    // «На спор» можно повторить из главы. Остальные реплики относятся
    // исключительно к -PosadkaStory. При потере фокуса очищаем очередь.
    const auto At=Dub::Select(Story,Debut,Remix,MixerSignal,Reel.Solved,Order.Copied);
    if (!At.Part || (!bStory && !Remix.Open()) || !Error.IsEmpty() || GetNetMode()==NM_DedicatedServer ||
        UGameplayStatics::IsGamePaused(this) || !FSlateApplication::IsInitialized() ||
        !FSlateApplication::Get().IsActive())
    {
        StopKeysAudio();
        return;
    }
    if (!KeysPlayer) KeysPlayer=MakeShared<FPosadkaKeysPlayer>();
    // Регулируем компонент, включая уже поставленные в очередь 50 мс.
    // Вставка куплета 9,4–14 с идёт без голоса и с полным уровнем фона.
    const auto MixBed=[&]()
    {
        if (!Remix.Open() || !IsValid(RoomAudio)) return;
        const bool Playing=KeysPlayer->Voice.IsValid() && KeysPlayer->Voice->IsPlaying();
        RoomAudio->SetVolumeMultiplier(Playing ? KeysPlayer->Bed.Gain(At.Elapsed):1.f);
    };
    if (!KeysPlayer->Clock.Change(At)) { MixBed(); return; }
    if (KeysPlayer->Voice.IsValid()) KeysPlayer->Voice->Stop();
    KeysPlayer->Voice.Reset();
    const auto Samples=Dub::Load(At,Remix.Open() ? &KeysPlayer->Bed:nullptr);
    if (Samples.empty()) { MixBed(); return; }
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Dub::Rate,false);
    Wave->NumChannels=2;
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.data()),int32(Samples.size()*sizeof(int16)));
    if (auto* Sound=UGameplayStatics::CreateSound2D(this,Wave))
    {
        KeysPlayer->Voice=Sound;
        if (!KeysPlayer->Focus.IsValid())
            KeysPlayer->Focus=FSlateApplication::Get().OnApplicationActivationStateChanged().AddWeakLambda(
                this,[this](bool bActive){if (!bActive) StopKeysAudio();});
        Sound->bIsUISound=false;
        Sound->Play();
        Sound->StopDelayed(float(Samples.size())/(2.f*Dub::Rate)+.08f);
    }
    MixBed();
}
