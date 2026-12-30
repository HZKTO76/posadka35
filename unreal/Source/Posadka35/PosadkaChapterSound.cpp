#include "PosadkaMode.h"
#include "PosadkaChapterSound.h"
#include "PosadkaRowSound.h"
#include "PosadkaRiverSound.h"
#include "PosadkaBeatSound.h"
#include "PosadkaCafeFoley.h"
#include "PosadkaCafeStart.h"
#include "PosadkaDebtSound.h"
#include "PosadkaVerseSound.h"
#include "PosadkaDitchSound.h"
#include "PosadkaGateSound.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
void PlayChapterSignal(APosadkaMode* Owner,TWeakObjectPtr<UAudioComponent>& Signal,
                       const std::vector<int16_t>& Samples,double Begin)
{
    if (Signal.IsValid()) Signal->FadeOut(.008f,0.f);
    const auto First=2*size_t(Begin*PosadkaEncore::Detail::Rate);
    if (First>=Samples.size()) return;
    const auto Count=Samples.size()-First;
    auto* Wave=NewObject<USoundWaveProcedural>(Owner);
    Wave->SetSampleRate(PosadkaEncore::Detail::Rate,false);
    Wave->NumChannels=2;
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.data()+First),int32(Count*sizeof(int16)));
    // У процедурной волны нет события конца файла. Закрываем и при паузе ввода.
    if (auto* Sound=UGameplayStatics::CreateSound2D(Owner,Wave))
    {
        Signal=Sound;
        Sound->Play();
        Sound->StopDelayed(float(Count)/(2.f*PosadkaEncore::Detail::Rate)+.08f);
    }
}
}

void APosadkaMode::RiverSound(PosadkaRiver::Cue Sound)
{
    if (GetNetMode()!=NM_DedicatedServer)
        PlayChapterSignal(this,Sound==PosadkaRiver::Cue::Tap ? GateEcho:ChapterSignal,PosadkaRiver::Sound(Sound),0.);
}

void APosadkaMode::ChapterReply(bool bBell)
{
    if (GetNetMode()!=NM_DedicatedServer)
        PlayChapterSignal(this,ChapterSignal,PosadkaChapters::RoofReply(bBell),0.);
}

void APosadkaMode::CafeSound()
{
    if (GetNetMode()!=NM_DedicatedServer)
        PlayChapterSignal(this,ChapterSignal,PosadkaCafe::Foley(Cafe.Return,Cafe.Actual(),Cafe.Paid),Cafe.T);
}

void APosadkaMode::StarterSound(PosadkaCafe::Ignition::Event Turn)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    using E=PosadkaCafe::Ignition::Event;
    if (Turn==E::Crank) PlayChapterSignal(this,ChapterSignal,PosadkaCafe::Crank(Starter.Paid),0.);
    else if (Turn==E::Started) PlayChapterSignal(this,ChapterSignal,PosadkaCafe::Running(),0.);
    else if (ChapterSignal.IsValid()) ChapterSignal->FadeOut(.008f,0.f);
}

void APosadkaMode::PlayDebt()
{
    const auto& Samples=Debt.Kiosk ? PosadkaDebt::Station():PosadkaDebt::Garage();
    Debt.Waveform(Samples);
    if (GetNetMode()!=NM_DedicatedServer)
        PlayChapterSignal(this,ChapterSignal,Samples,0.);
}

void APosadkaMode::PlayIdent(int Cuts)
{
    if (GetNetMode()!=NM_DedicatedServer)
        PlayChapterSignal(this,ChapterSignal,PosadkaDebt::Ident(Cuts),0.);
}

void APosadkaMode::CloseDebt()
{
    if (ChapterSignal.IsValid()) ChapterSignal->FadeOut(.008f,0.f);
    Debt={};
}

void APosadkaMode::PlayVerse()
{
    if (GetNetMode()==NM_DedicatedServer) return;
    LoadStoryMaster();
    PlayChapterSignal(this,ChapterSignal,
        PosadkaVerse::TakeAudio(&StoryMaster,Verse.Truth,Verse.Roof),0.);
}

void APosadkaMode::StopVerseSound()
{
    if (ChapterSignal.IsValid()) ChapterSignal->FadeOut(.008f,0.f);
}

void APosadkaMode::BeginPull()
{
    StopBeacon();
    if (GetNetMode()!=NM_DedicatedServer)
        PlayChapterSignal(this,ChapterSignal,PosadkaDitch::RescueAudio(),0.);
}

void APosadkaMode::StopPull()
{
    if (ChapterSignal.IsValid()) ChapterSignal->FadeOut(.012f,0.f);
}

void APosadkaMode::GateSound()
{
    if (GateEcho.IsValid()) GateEcho->Stop();
    if (GetNetMode()!=NM_DedicatedServer)
        PlayChapterSignal(this,ChapterSignal,PosadkaGate::Ambience(),0.);
}

void APosadkaMode::GateReply()
{
    if (GetNetMode()!=NM_DedicatedServer)
        PlayChapterSignal(this,GateEcho,PosadkaGate::Reply(),Gate.Scene.T);
}

// Удар подрамника, короткая гребёнка щебня и звон ослабшего щитка.
// Единственный сигнал при переходе Drive → Scrape. Сторона по месту удара.
void APosadkaMode::BoxContact(double Side,double Kmh)
{
    if (GetNetMode()==NM_DedicatedServer || !std::isfinite(Side+Kmh)) return;
    using namespace PosadkaCafe::WindowSound;
    static const Impulses Metal;
    const double Gain=std::clamp(.26+.063*Kmh,.26,1.);
    const double Pan=std::clamp(Side,-.8,.8);
    Pcm Out(2*Ms*530);
    Place(Out,0,525,Pan,[Gain,Rough=Air{}](int I) mutable
    {
        const double Low=std::sin(I*Tau*97./Rate)*std::exp(-I/1740.);
        const double Grain=Rough.Band(Noise(I+7431),.064,.57)*
            (.82+.43*std::sin(.0077*I)+.23*std::sin(.0113*I))*std::exp(-I/7350.);
        return Gain*(7600.*Low+10800.*Grain+5500.*Impulses::At(Metal.Sheet,I)+
            2800.*Impulses::At(Metal.Steel,I-61*Ms)+1800.*Impulses::At(Metal.Sheet,I-135*Ms));
    });
    PlayChapterSignal(this,ChapterSignal,Out,0.);
}

void APosadkaMode::PlayCheck(int32 I)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    if (I<0)
    {
        if (GateEcho.IsValid()) GateEcho->Stop();
        LoadStoryMaster();
        PlayChapterSignal(this,ChapterSignal,PosadkaSoundcheck::Bed(&StoryMaster,CheckSet.Tape),0.);
    }
    else if (I<3)
        PlayChapterSignal(this,GateEcho,PosadkaSoundcheck::Answer(&StoryMaster,CheckSet,I),CheckSet.T);
}

void APosadkaMode::StopCheck()
{
    if (ChapterSignal.IsValid()) ChapterSignal->FadeOut(.012f,0.f);
    if (GateEcho.IsValid()) GateEcho->FadeOut(.012f,0.f);
    CheckSet={};
    bBoxMenu=false;
}

void APosadkaMode::StopRowSound()
{
    if (ChapterSignal.IsValid()) ChapterSignal->Stop();
    if (GateEcho.IsValid()) GateEcho->Stop();
}

void APosadkaMode::RowSound(bool bReply)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    const auto& S=RowScene.Scene;
    if (RowScene.Live())
    {
        if (bReply)
            PlayChapterSignal(this,GateEcho,PosadkaRow::Handoff(S.Pick),S.T);
        else
        {
            StopRowSound();
            LoadStoryMaster();
            PlayChapterSignal(this,ChapterSignal,PosadkaRow::Front(&StoryMaster,S.Pick,S.Refusal),0.);
        }
    }
    else if (bReply)
    {
        PlayChapterSignal(this,ChapterSignal,PosadkaRow::Call(1),S.T);
        PlayChapterSignal(this,GateEcho,PosadkaRow::Capture(),S.T);
    }
    else
    {
        StopRowSound();
        PlayChapterSignal(this,ChapterSignal,PosadkaRow::Call(S.Pick),0.);
    }
}

void APosadkaMode::BeatSound(bool bReply)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    const int Mix=BeatRide.Track(Chapters.Book);
    if (!bReply)
    {
        StopRowSound();
        LoadStoryMaster();
        PlayChapterSignal(this,ChapterSignal,PosadkaBeat::Phrase(&StoryMaster,BeatRide.Line,Mix),0.);
        return;
    }
    const double At=std::clamp(BeatRide.T,2.4,4.2);
    PlayChapterSignal(this,GateEcho,PosadkaBeat::Echo(&StoryMaster,BeatRide.Line,Mix,BeatRide.Hit,At),At);
}
