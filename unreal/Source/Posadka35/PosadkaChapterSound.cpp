#include "PosadkaMode.h"
#include "PosadkaChapterSound.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

void APosadkaMode::ChapterReply(bool bBell)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    if (ChapterSignal.IsValid()) ChapterSignal->Stop();
    const auto Samples=PosadkaChapters::RoofReply(bBell);
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(PosadkaEncore::Detail::Rate,false);
    Wave->NumChannels=2;
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.data()),int32(Samples.size()*sizeof(int16)));
    // У процедурной волны нет события конца файла. Закрываем и при паузе ввода.
    if (auto* Sound=UGameplayStatics::CreateSound2D(this,Wave))
    {
        ChapterSignal=Sound;
        Sound->Play();
        Sound->StopDelayed(float(Samples.size())/(2.f*PosadkaEncore::Detail::Rate)+.08f);
    }
}
