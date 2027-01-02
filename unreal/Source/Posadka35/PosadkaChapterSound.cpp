#include "PosadkaMode.h"
#include "PosadkaChapterSound.h"
#include "PosadkaChapterSpeech.h"
#include "PosadkaRowSound.h"
#include "PosadkaRiverSound.h"
#include "PosadkaBeatSound.h"
#include "PosadkaSmokeSound.h"
#include "PosadkaWardSound.h"
#include "PosadkaWestSound.h"
#include "PosadkaStarletSound.h"
#include "PosadkaBulletinSound.h"
#include "PosadkaShiftSound.h"
#include "PosadkaBillSound.h"
#include "PosadkaDawnSound.h"
#include "PosadkaStepsSound.h"
#include "PosadkaDelightsSound.h"
#include "PosadkaFairSound.h"
#include "PosadkaFamiliarMix.h"
#include "PosadkaCheckoutSound.h"
#include "PosadkaHomeSound.h"
#include "PosadkaDeliverySound.h"
#include "PosadkaSpotSound.h"
#include "PosadkaSoundcheckSound.h"
#include "PosadkaConvoyLines.h"
#include "PosadkaSidingSound.h"
#include "PosadkaEightLines.h"
#include "PosadkaBraceLines.h"
#include "PosadkaCourtesyLines.h"
#include "PosadkaBusStopLines.h"
#include "PosadkaCylinderLines.h"
#include "PosadkaEscapeLines.h"
#include "PosadkaTourLines.h"
#include "PosadkaSoloLines.h"
#include "PosadkaCinemaLines.h"
#include "PosadkaBackwaterLines.h"
#include "PosadkaPierLines.h"
#include "PosadkaLineLines.h"
#include "PosadkaGraceLines.h"
#include "PosadkaRoofLines.h"
#include "PosadkaRoccoLines.h"
#include "PosadkaBendSound.h"
#include "PosadkaClashSound.h"
#include "PosadkaTermsLines.h"
#include "PosadkaSummitLines.h"
#include "PosadkaDeskLines.h"
#include "PosadkaPardonLines.h"
#include "PosadkaLandingLines.h"
#include "PosadkaRotorLines.h"
#include "PosadkaPriceLines.h"
#include "PosadkaWharfLines.h"
#include "PosadkaGiftLines.h"
#include "PosadkaReelLines.h"
#include "PosadkaHaltLines.h"
#include "PosadkaSpoolLines.h"
#include "PosadkaLotLines.h"
#include "PosadkaSilenceLines.h"
#include "PosadkaApronLines.h"
#include "PosadkaCargoLines.h"
#include "PosadkaRelayLines.h"
#include "PosadkaMidnightLines.h"
#include "PosadkaAirliftLines.h"
#include "PosadkaLeftLines.h"
#include "PosadkaMeetLines.h"
#include "PosadkaScoreLines.h"
#include "PosadkaHeirLines.h"
#include "PosadkaSuiteLines.h"
#include "PosadkaFundLines.h"
#include "PosadkaFundHorn.h"
#include "PosadkaBankYardLines.h"
#include "PosadkaAdvanceLines.h"
#include "PosadkaStudioLines.h"
#include "PosadkaWindowLines.h"
#include "PosadkaContractLines.h"
#include "PosadkaOpenAirLines.h"
#include "PosadkaSpareSound.h"
#include "PosadkaLatchSound.h"
#include "PosadkaWallSound.h"
#include "PosadkaLetterSound.h"
#include "PosadkaDuetSound.h"
#include "PosadkaProofSound.h"
#include "PosadkaAppraisalSound.h"
#include "PosadkaMarketSound.h"
#include "PosadkaWarmLines.h"
#include "Sound/SoundAttenuation.h"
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
                       const std::vector<int16_t>& Samples,double Begin,bool bWorldTime=false,
                       bool bDialogue=false)
{
    if (bWorldTime) Owner->VoiceTail={};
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
        if (bWorldTime) Sound->bIsUISound=false;
        Sound->Play();
        const double Seconds=double(Count)/(2.*PosadkaEncore::Detail::Rate);
        if (bDialogue) Owner->VoiceTail.Arm(Seconds);
        Sound->StopDelayed(float(Count)/(2.f*PosadkaEncore::Detail::Rate)+float(PosadkaPlayout::Margin));
    }
}

// Для точки в мире оставляем панорамирование движку. В собственных стерео
// примерах у кашля правая сторона, здесь человек может обойти калитку.
std::vector<int16> SmokeMono(PosadkaSmoke::Cue Event)
{
    auto Pcm=PosadkaSmoke::Sound(Event);
    for (size_t I=0;I<Pcm.size()/2;++I)
        Pcm[I]=int16((int32(Pcm[I*2])+int32(Pcm[I*2+1]))/2);
    Pcm.resize(Pcm.size()/2);
    return Pcm;
}

UAudioComponent* SmokeEmitter(APosadkaMode* Owner,USoundWaveProcedural* Wave,
                              const FVector& Position,bool bTransient)
{
    auto* Sound=NewObject<UAudioComponent>(Owner);
    Sound->bAutoActivate=false;
    Sound->bAutoDestroy=bTransient;
    Sound->bIsUISound=false;
    Sound->bAllowSpatialization=true;
    Sound->bOverrideAttenuation=true;
    auto& Range=Sound->AttenuationOverrides;
    Range.bAttenuate=true;
    Range.bSpatialize=true;
    Range.AttenuationShape=EAttenuationShape::Sphere;
    Range.AttenuationShapeExtents=FVector(bTransient ? 230.:410.,0.,0.);
    Range.FalloffDistance=bTransient ? 2800.f:5400.f;
    Sound->SetSound(Wave);
    Sound->RegisterComponent();
    Sound->SetWorldLocation(Position);
    return Sound;
}

USoundWaveProcedural* SmokeWave(APosadkaMode* Owner)
{
    auto* Wave=NewObject<USoundWaveProcedural>(Owner);
    Wave->SetSampleRate(48000,false);
    Wave->NumChannels=1;
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    return Wave;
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
    WardReel=nullptr;
    if (SmokeAlert.IsValid()) SmokeAlert->Stop();
    SmokeAlert=nullptr;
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

void APosadkaMode::ConvoySound(PosadkaSoundcheck::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Mix=PosadkaConvoy::Dialogue::Play(Cue,ConvoyOrder.Driver(),Chapters.Book.Extra(46),Convoy.Recorded);
    PlayChapterSignal(this,ConvoyNotice,Mix,0.,true);
}

void APosadkaMode::FundHorn(int Reply)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Pcm=PosadkaFund::Foley::Horn(Reply);
    if (Pcm.empty()) return;
    StopFundSound();
    auto* Wave=SmokeWave(this);
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.data()),int32(Pcm.size()*sizeof(int16)));
    const auto& Site=PosadkaFund::Stadium;
    FundNotice=SmokeEmitter(this,Wave,FVector(Site.X*100.,Site.Y*100.,85.),true);
    FundNotice->Play();
    FundNotice->StopDelayed(float(Pcm.size())/48000.f+.08f);
}

void APosadkaMode::SuiteSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaSuite::Dialogue::Play(Motel.Suite);
    if (Track.empty()) {StopSuiteSound();return;}
    PlayChapterSignal(this,SuiteNotice,Track,0.,true,true);
}

void APosadkaMode::StopSuiteSound()
{
    VoiceTail={};
    if (SuiteNotice.IsValid()) SuiteNotice->Stop();
    SuiteNotice=nullptr;
}

void APosadkaMode::LineSound(PosadkaLine::Beat Part,int Pick)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaLine::Dialogue::Play(Part,Chapters.Book,Pick);
    // Смена фазы или конец фразы могут прийти между двумя ударами
    // в ворота. Короткая очередь LineTap живёт до явного выхода.
    if (Track.empty())
    {
        if (LineNotice.IsValid()) LineNotice->Stop();
        LineNotice=nullptr;
        VoiceTail={};
        return;
    }
    PlayChapterSignal(this,LineNotice,Track,0.,true,true);
}

// Отдельный отклик ворот не расходует запас времени звонка.
void APosadkaMode::LineSignal(int Kind)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Signal=PosadkaLine::Foley::Signal(Kind);
    if (Signal.empty()) return;
    const auto Tail=VoiceTail;
    PlayChapterSignal(this,LineTap,Signal,0.,true);
    VoiceTail=Tail;
}

void APosadkaMode::StopLineSound()
{
    VoiceTail={};
    if (LineNotice.IsValid()) LineNotice->Stop();
    if (LineTap.IsValid()) LineTap->Stop();
    LineNotice=nullptr;
    LineTap=nullptr;
}

void APosadkaMode::GraceSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Grace;
    const auto Track=PosadkaGrace::Dialogue::Play(V);
    if (Track.empty()) {StopGraceSound();return;}
    if (GraceEcho.IsValid()) GraceEcho->Stop();
    GraceEcho=nullptr;
    PlayChapterSignal(this,GraceNotice,Track,0.,true,V.Parts()>0);
    if (V.Now==PosadkaGrace::Phase::Listen)
        PlayChapterSignal(this,GraceEcho,PosadkaGrace::Foley::Reels(V.Pick),0.,true);
}

// Остановить двигатель, не прерывая фон комнаты.
void APosadkaMode::GraceClick()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Tail=VoiceTail;
    PlayChapterSignal(this,GraceEcho,PosadkaGrace::Foley::Click(),0.,true);
    VoiceTail=Tail;
}

void APosadkaMode::StopGraceSound()
{
    VoiceTail={};
    if (GraceNotice.IsValid()) GraceNotice->Stop();
    if (GraceEcho.IsValid()) GraceEcho->Stop();
    GraceNotice=nullptr;
    GraceEcho=nullptr;
}

void APosadkaMode::RoofSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Roof;
    const auto Track=PosadkaRoof::Dialogue::Play(V);
    if (Track.empty()) {StopRoofSound();return;}
    if (RoofEcho.IsValid()) RoofEcho->Stop();
    RoofEcho=nullptr;
    PlayChapterSignal(this,RoofNotice,Track,0.,true,V.Parts()>0);
    if (V.Now==PosadkaRoof::Phase::Listen)
        PlayChapterSignal(this,RoofEcho,PosadkaRoof::Foley::Latch(),0.,true);
}

// Прижать замок до удара створки, не прерывая шум ветра на крыше.
void APosadkaMode::RoofClick()
{
    if (!Motel.Roof.Matched || Motel.Roof.Now!=PosadkaRoof::Phase::Listen ||
        GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Tail=VoiceTail;
    PlayChapterSignal(this,RoofEcho,PosadkaRoof::Foley::Click(),0.,true);
    VoiceTail=Tail;
}

void APosadkaMode::StopRoofSound()
{
    VoiceTail={};
    if (RoofNotice.IsValid()) RoofNotice->Stop();
    if (RoofEcho.IsValid()) RoofEcho->Stop();
    RoofNotice=nullptr;
    RoofEcho=nullptr;
}

void APosadkaMode::RoccoSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Rocco;
    const auto Track=PosadkaRocco::Dialogue::Play(V);
    if (Track.empty()) {StopRoccoSound();return;}
    if (RoccoEcho.IsValid()) RoccoEcho->Stop();
    RoccoEcho=nullptr;
    PlayChapterSignal(this,RoccoNotice,Track,0.,true,V.Parts()>0);
}

// Выстрелы салюта не прерываются, даже если Утюг уже свистнул дважды.
void APosadkaMode::RoccoCue(int N)
{
    const auto& V=Motel.Rocco;
    if (V.Now!=PosadkaRocco::Phase::Listen || (N==1 ? V.Hit:V.Second)<0. ||
        GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Effect=PosadkaRocco::Foley::Response(V.Pick,N);
    if (Effect.empty()) return;
    const auto Tail=VoiceTail;
    PlayChapterSignal(this,RoccoEcho,Effect,0.,true);
    VoiceTail=Tail;
}

void APosadkaMode::StopRoccoSound()
{
    VoiceTail={};
    if (RoccoNotice.IsValid()) RoccoNotice->Stop();
    if (RoccoEcho.IsValid()) RoccoEcho->Stop();
    RoccoNotice=nullptr;
    RoccoEcho=nullptr;
}

void APosadkaMode::SummitSound()
{
    StopSummitSound();
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Mix=PosadkaSummit::Dialogue::Play(Motel.Summit);
    if (!Mix.empty()) PlayChapterSignal(this,SummitTrack,Mix,0.,true,!Motel.Summit.Loop());
}

void APosadkaMode::StopSummitSound()
{
    if (SummitTrack.IsValid()) SummitTrack->Stop();
    SummitTrack=nullptr;
    VoiceTail={};
}

// Новый дубль после побега использует свободный канал дороги.
void APosadkaMode::TermsSound()
{
    StopBendSound();
    VoiceTail={};
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Mix=PosadkaTerms::Dialogue::Play(Motel.Terms);
    if (!Mix.empty()) PlayChapterSignal(this,ClashRoad,Mix,0.,true,true);
}

// Щелчок скобы не обрывает звук удара в борт.
void APosadkaMode::BendSound(int Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    if (Cue>=7 && Cue<=9)
    {
        // Длинный фон готовим при создании декораций, затем используем повторно.
        if (Cue==7)
        {
            static const auto Run=PosadkaClash::Foley::Sound(7);
            PlayChapterSignal(this,ClashRoad,Run,0.,true);
        }
        else PlayChapterSignal(this,ClashRoad,PosadkaClash::Foley::Sound(Cue),0.,true);
        return;
    }
    const auto Track=PosadkaBend::Foley::Sound(Cue);
    if (!Track.empty()) PlayChapterSignal(this,(Cue==3 || Cue==5) ? BendLatch:BendTruck,Track,0.,true);
}

void APosadkaMode::StopBendSound()
{
    if (BendLatch.IsValid()) BendLatch->Stop();
    if (BendTruck.IsValid()) BendTruck->Stop();
    BendLatch=nullptr;
    if (ClashRoad.IsValid()) ClashRoad->Stop();
    ClashRoad=nullptr;
    BendTruck=nullptr;
}

void APosadkaMode::DeskSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Desk;
    if (V.Now==PosadkaDesk::Phase::Copy)
    {
        PosadkaPardon::Take Call;
        Call.Rescue=1;Call.Cut(PosadkaPardon::Phase::Call);
        PlayChapterSignal(this,DeskNotice,PosadkaPardon::Dialogue::Play(Call),PosadkaPardon::OfferStart,true,true);
        return;
    }
    const auto Track=PosadkaDesk::Dialogue::Play(V);
    if (Track.empty()) {StopDeskSound();return;}
    PlayChapterSignal(this,DeskNotice,Track,0.,true,V.Parts()>0);
}

void APosadkaMode::StopDeskSound()
{
    VoiceTail={};
    if (DeskNotice.IsValid()) DeskNotice->Stop();
    DeskNotice=nullptr;
}

void APosadkaMode::PardonSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    auto& V=Motel.Pardon;
    const auto Track=PosadkaPardon::Dialogue::Play(V);
    if (Track.empty()) {StopPardonSound();return;}
    V.Analyse(Track);
    PlayChapterSignal(this,PardonNotice,Track,0.,true,V.Parts()>0);
}

// Допрос. Та же запись с площади с исходными паузами и ударами часов.
// Начало очереди совпадает с первым отсчётом «Диск в обмен на помилование».
void APosadkaMode::OfferPlayback()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    PosadkaPardon::Take Call;
    Call.Rescue=1; // Первая реплика зависит от спасения и остаётся до начала фрагмента.
    Call.Cut(PosadkaPardon::Phase::Call);
    PlayChapterSignal(this,PardonNotice,PosadkaPardon::Dialogue::Play(Call),PosadkaPardon::OfferStart,true);
}

void APosadkaMode::StopPardonSound()
{
    VoiceTail={};
    if (PardonNotice.IsValid()) PardonNotice->Stop();
    PardonNotice=nullptr;
}

void APosadkaMode::LandingSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Landing;
    const auto Track=PosadkaLanding::Dialogue::Play(V);
    if (Track.empty()) {StopLandingSound();return;}
    PlayChapterSignal(this,LandingNotice,Track,0.,true,V.Parts()>0);
}

void APosadkaMode::StopLandingSound()
{
    VoiceTail={};
    if (LandingNotice.IsValid()) LandingNotice->Stop();
    LandingNotice=nullptr;
}

void APosadkaMode::RotorSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Rotor;
    const auto Track=PosadkaRotor::Dialogue::Play(V);
    if (Track.empty()) {StopRotorSound();return;}
    if (RotorEcho.IsValid()) RotorEcho->Stop();
    RotorEcho=nullptr;
    PlayChapterSignal(this,RotorNotice,Track,0.,true,V.Parts()>0);
}

// Тангента срабатывает поверх речи Ромы, не снимая защиту её хвоста.
void APosadkaMode::RotorCue()
{
    const auto& V=Motel.Rotor;
    if (V.Now!=PosadkaRotor::Phase::Call || GetNetMode()==NM_DedicatedServer ||
        UGameplayStatics::IsGamePaused(this)) return;
    const auto Tail=VoiceTail;
    PlayChapterSignal(this,RotorEcho,PosadkaRotor::Foley::Response(V.Smooth),0.,true);
    VoiceTail=Tail;
}

void APosadkaMode::StopRotorSound()
{
    VoiceTail={};
    if (RotorNotice.IsValid()) RotorNotice->Stop();
    if (RotorEcho.IsValid()) RotorEcho->Stop();
    RotorNotice=nullptr;
    RotorEcho=nullptr;
}

void APosadkaMode::PriceSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Price;
    const auto Track=PosadkaPrice::Dialogue::Play(V);
    if (Track.empty()) {StopPriceSound();return;}
    PlayChapterSignal(this,PriceNotice,Track,0.,true,V.Parts()>0);
}

// Кнопка селектора замыкает линию поверх повторного вызова.
void APosadkaMode::PriceClick()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Tail=VoiceTail;
    PlayChapterSignal(this,PriceEcho,PosadkaPrice::Foley::Click(),0.,true);
    VoiceTail=Tail;
}

void APosadkaMode::StopPriceSound()
{
    VoiceTail={};
    if (PriceNotice.IsValid()) PriceNotice->Stop();
    if (PriceEcho.IsValid()) PriceEcho->Stop();
    PriceNotice=nullptr;
    PriceEcho=nullptr;
}

void APosadkaMode::WharfSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Wharf;
    const auto Track=PosadkaWharf::Dialogue::Play(V);
    if (Track.empty()) {StopWharfSound();return;}
    PlayChapterSignal(this,WharfNotice,Track,0.,true,V.Parts()>0);
}

// Шорох диска на сукне не прерывает звук открывающейся двери и шагов.
void APosadkaMode::WharfClick()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Tail=VoiceTail;
    PlayChapterSignal(this,WharfEcho,PosadkaWharf::Foley::Click(),0.,true);
    VoiceTail=Tail;
}

void APosadkaMode::StopWharfSound()
{
    VoiceTail={};
    if (WharfNotice.IsValid()) WharfNotice->Stop();
    if (WharfEcho.IsValid()) WharfEcho->Stop();
    WharfNotice=nullptr;
    WharfEcho=nullptr;
}

void APosadkaMode::GiftSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Gift;
    const auto Track=PosadkaGift::Dialogue::Play(V);
    if (Track.empty()) {StopGiftSound();return;}
    PlayChapterSignal(this,GiftNotice,Track,0.,true,V.Parts()>0);
}

// Клавиша телефона не заглушает вторую петлю и отскок ключа.
void APosadkaMode::GiftClick()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Tail=VoiceTail;
    PlayChapterSignal(this,GiftEcho,PosadkaGift::Foley::Click(),0.,true);
    VoiceTail=Tail;
}

void APosadkaMode::StopGiftSound()
{
    VoiceTail={};
    if (GiftNotice.IsValid()) GiftNotice->Stop();
    if (GiftEcho.IsValid()) GiftEcho->Stop();
    GiftNotice=nullptr;
    GiftEcho=nullptr;
}

void APosadkaMode::ReelSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Reel;
    const auto Track=PosadkaReel::Dialogue::Play(V);
    if (Track.empty()) {StopReelSound();return;}
    PlayChapterSignal(this,ReelNotice,Track,0.,true,V.Parts()>0);
}

// Снимок по нажатию не перезапускает проектор и не сдвигает окно сводки.
void APosadkaMode::ReelClick()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    PlayChapterSignal(this,ReelSnap,PosadkaReel::Foley::Click(),0.,true);
}

void APosadkaMode::StopReelSound()
{
    VoiceTail={};
    if (ReelNotice.IsValid()) ReelNotice->Stop();
    if (ReelSnap.IsValid()) ReelSnap->Stop();
    ReelNotice=nullptr;
    ReelSnap=nullptr;
}

void APosadkaMode::HaltSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Halt;
    if (V.Speaker.Active())
    {
        PlayChapterSignal(this,HaltNotice,PosadkaHalt::SpeakerCall::Signal(),0.,true);
        return;
    }
    auto Track=PosadkaHalt::Dialogue::Play(V);
    if (Track.empty()) {StopHaltSound();return;}
    if (V.WalkQueue())
    {
        // За последним словом Утюга сразу идут 6,5 с шагов без речи.
        // Внутри очереди не надо останавливать дверь ради запаса на Stop.
        auto Next=V;
        Next.Cut(PosadkaHalt::Phase::Listen);
        const auto Steps=PosadkaHalt::Foley::Sound(Next);
        Track.insert(Track.end(),Steps.begin(),Steps.end());
    }
    PlayChapterSignal(this,HaltNotice,Track,0.,true,V.Parts()>0 && !V.WalkQueue());
}

void APosadkaMode::SpoolSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Spool;
    const auto Track=PosadkaSpool::Dialogue::Play(V);
    if (Track.empty()) {StopSpoolSound();return;}
    // Шум между составами не должен задерживать нажатие в просвете.
    PlayChapterSignal(this,SpoolNotice,Track,0.,true,V.Parts()>0);
}

void APosadkaMode::SpoolKnockSound(int Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaSpool::Foley::Knock(Cue);
    if (!Track.empty()) PlayChapterSignal(this,SpoolNotice,Track,0.,true);
}

void APosadkaMode::StopHaltSound()
{
    Motel.Halt.Speaker={};
    VoiceTail={};
    if (HaltNotice.IsValid()) HaltNotice->Stop();
    HaltNotice=nullptr;
}

void APosadkaMode::StopSpoolSound()
{
    VoiceTail={};
    if (SpoolNotice.IsValid()) SpoolNotice->Stop();
    SpoolNotice=nullptr;
}

void APosadkaMode::LotSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Lot;
    const auto Track=PosadkaLot::Dialogue::Play(V);
    if (Track.empty()) {StopLotSound();return;}
    // Вибрация прерывается по кнопке. Только речь требует паузы на стыке.
    PlayChapterSignal(this,LotNotice,Track,0.,true,V.Parts()>0 && V.Now!=PosadkaLot::Phase::Buzz);
    LotGain(1.f);
}

void APosadkaMode::LotCompareSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    PlayChapterSignal(this,LotNotice,PosadkaLot::Dialogue::Compare(),0.,true);
    LotGain(1.f);
}

void APosadkaMode::LotGain(float Gain)
{
    if (LotNotice.IsValid()) LotNotice->SetVolumeMultiplier(Gain);
}

void APosadkaMode::StopLotSound()
{
    VoiceTail={};
    if (LotNotice.IsValid()) LotNotice->Stop();
    LotNotice=nullptr;
}

void APosadkaMode::SilenceSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Silence;
    const auto Track=PosadkaSilence::Dialogue::Play(V);
    if (Track.empty()) {StopSilenceSound();return;}
    // В начале Quiet слышны только ключи. Защитить также конец второй фразы.
    PlayChapterSignal(this,SilenceNotice,Track,0.,true,V.Parts()>0);
}

void APosadkaMode::SilenceReject()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    PlayChapterSignal(this,SilenceClick,PosadkaSilence::Foley::Reject(),0.,true);
}

void APosadkaMode::SilenceGain(float Gain)
{
    if (SilenceNotice.IsValid()) SilenceNotice->SetVolumeMultiplier(Gain);
}

void APosadkaMode::StopSilenceSound()
{
    VoiceTail={};
    if (SilenceNotice.IsValid()) SilenceNotice->Stop();
    if (SilenceClick.IsValid()) SilenceClick->Stop();
    SilenceNotice=nullptr;SilenceClick=nullptr;
}

void APosadkaMode::PierSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Pier;
    const auto Track=PosadkaPier::Dialogue::Play(V);
    if (Track.empty()) {StopPierSound();return;}
    PlayChapterSignal(this,PierNotice,Track,0.,true,V.Audible());
}

// Всплеск остаётся слышен под первой репликой Утюга.
void APosadkaMode::PierWater(bool Landing)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    namespace Fx=PosadkaPier::Foley;
    PlayChapterSignal(this,PierClick,Landing ? Fx::Splash():Fx::Throw(),0.,true);
}

void APosadkaMode::StopPierSound()
{
    VoiceTail={};
    if (PierNotice.IsValid()) PierNotice->Stop();
    if (PierClick.IsValid()) PierClick->Stop();
    PierNotice=nullptr;
    PierClick=nullptr;
}

void APosadkaMode::BackwaterSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Backwater;
    const auto Track=PosadkaBackwater::Dialogue::Play(V);
    if (Track.empty()) {StopBackwaterSound();return;}
    PlayChapterSignal(this,BackwaterNotice,Track,0.,true,V.Audible());
}

// Замок срабатывает по нажатию. При позднем нажатии отзвук
// остаётся в кабине, даже когда начался удар о настил.
void APosadkaMode::BackwaterBelt()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    PlayChapterSignal(this,BackwaterClick,PosadkaBackwater::Foley::Belt(),0.,true);
}

void APosadkaMode::StopBackwaterSound()
{
    VoiceTail={};
    if (BackwaterNotice.IsValid()) BackwaterNotice->Stop();
    if (BackwaterClick.IsValid()) BackwaterClick->Stop();
    BackwaterNotice=nullptr;
    BackwaterClick=nullptr;
}

void APosadkaMode::ApronSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Apron;
    const bool Signal=V.Now==PosadkaApron::Phase::Signal;
    if (Signal) LoadStoryMaster();
    // На пути от лампы к клавише доигрываем уже загруженную запись.
    // При восстановлении из журнала мастер не запрашиваем и не запускаем.
    const auto* Source=Signal || PosadkaApron::Foley::Runout(V) ? &StoryMaster:nullptr;
    const auto Track=PosadkaApron::Dialogue::Play(V,Source);
    if (Track.empty()) {StopApronSound();return;}
    if (V.Now==PosadkaApron::Phase::Cut) StopApronSound();
    PlayChapterSignal(this,ApronNotice,Track,0.,true);
}

void APosadkaMode::StopApronSound()
{
    if (ApronNotice.IsValid()) ApronNotice->Stop();
    ApronNotice=nullptr;
}

void APosadkaMode::CargoSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaCargo::Dialogue::Play(Motel.Cargo);
    if (Track.empty()) {StopCargoSound();return;}
    PlayChapterSignal(this,CargoNotice,Track,0.,true);
}

void APosadkaMode::StopCargoSound()
{
    if (CargoNotice.IsValid()) CargoNotice->Stop();
    CargoNotice=nullptr;
}

void APosadkaMode::RelaySound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaRelay::Dialogue::Play(Motel.Relay);
    if (Track.empty()) {StopRelaySound();return;}
    PlayChapterSignal(this,RelayNotice,Track,0.,true);
}

void APosadkaMode::StopRelaySound()
{
    if (RelayNotice.IsValid()) RelayNotice->Stop();
    RelayNotice=nullptr;
}

void APosadkaMode::MidnightSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaMidnight::Dialogue::Play(Motel.Midnight);
    if (Track.empty()) {StopMidnightSound();return;}
    PlayChapterSignal(this,MidnightNotice,Track,0.,true);
}

void APosadkaMode::StopMidnightSound()
{
    if (MidnightNotice.IsValid()) MidnightNotice->Stop();
    MidnightNotice=nullptr;
}

void APosadkaMode::AirliftSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaAirlift::Dialogue::Play(Motel.Airlift);
    if (Track.empty()) {StopAirliftSound();return;}
    PlayChapterSignal(this,AirliftNotice,Track,0.,true);
}

void APosadkaMode::StopAirliftSound()
{
    if (AirliftNotice.IsValid()) AirliftNotice->Stop();
    AirliftNotice=nullptr;
}

void APosadkaMode::LeftSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Left;
    if (PosadkaLeft::Foley::Music(V)) LoadStoryMaster();
    const auto Track=PosadkaLeft::Dialogue::Play(V,&StoryMaster);
    if (Track.empty()) {StopLeftSound();return;}
    PlayChapterSignal(this,LeftNotice,Track,0.,true);
}

void APosadkaMode::StopLeftSound()
{
    if (LeftNotice.IsValid()) LeftNotice->Stop();
    LeftNotice=nullptr;
}

void APosadkaMode::MeetSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaMeet::Dialogue::Play(Motel.Meet);
    if (Track.empty()) {StopMeetSound();return;}
    PlayChapterSignal(this,MeetNotice,Track,0.,true);
}

void APosadkaMode::StopMeetSound()
{
    if (MeetNotice.IsValid()) MeetNotice->Stop();
    MeetNotice=nullptr;
}

void APosadkaMode::ScoreSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    auto Track=PosadkaScore::Dialogue::Play(Motel.Score);
    PosadkaScore::Foley::Resume(Track,Motel.Score);
    if (Track.empty()) {StopScoreSound();return;}
    PlayChapterSignal(this,ScoreNotice,Track,0.,true);
}

void APosadkaMode::StopScoreSound()
{
    if (ScoreNotice.IsValid()) ScoreNotice->Stop();
    ScoreNotice=nullptr;
}

void APosadkaMode::HeirSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    auto Track=PosadkaHeir::Dialogue::Play(Motel.Heir);
    PosadkaHeir::Foley::Resume(Track,Motel.Heir);
    if (Track.empty()) {StopHeirSound();return;}
    PlayChapterSignal(this,HeirNotice,Track,0.,true);
}

void APosadkaMode::StopHeirSound()
{
    if (HeirNotice.IsValid()) HeirNotice->Stop();
    HeirNotice=nullptr;
}

void APosadkaMode::CinemaSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Cinema;
    if (!V.Hit && PosadkaCinema::Foley::Music(V)) LoadStoryMaster();
    auto Track=PosadkaCinema::Dialogue::Play(V,&StoryMaster);
    PosadkaCinema::Foley::Resume(Track,V);
    if (Track.empty()) {StopCinemaSound();return;}
    PlayChapterSignal(this,CinemaNotice,Track,0.,true);
}

void APosadkaMode::StopCinemaSound()
{
    if (CinemaNotice.IsValid()) CinemaNotice->Stop();
    CinemaNotice=nullptr;
}

void APosadkaMode::SoloSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Solo;
    if (V.Now==PosadkaSolo::Phase::Live) LoadStoryMaster();
    const auto Track=PosadkaSolo::Dialogue::Play(V,&StoryMaster);
    if (Track.empty()) {StopSoloSound();return;}
    PlayChapterSignal(this,SoloNotice,Track,0.,true,
        V.Audible());
}

void APosadkaMode::StopSoloSound()
{
    VoiceTail={};
    if (SoloNotice.IsValid()) SoloNotice->Stop();
    SoloNotice=nullptr;
}

void APosadkaMode::TourSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaTour::Dialogue::Play(Motel.Tour);
    if (Track.empty()) {StopTourSound();return;}
    PlayChapterSignal(this,TourNotice,Track,0.,true,
        Motel.Tour.Audible());
}

void APosadkaMode::StopTourSound()
{
    VoiceTail={};
    if (TourNotice.IsValid()) TourNotice->Stop();
    TourNotice=nullptr;
}

void APosadkaMode::FundSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaFund::Dialogue::Play(Motel.Pool);
    if (Track.empty()) {StopFundSound();return;}
    PlayChapterSignal(this,FundNotice,Track,0.,true,true);
}

void APosadkaMode::StopFundSound()
{
    VoiceTail={};
    if (FundNotice.IsValid()) FundNotice->Stop();
    FundNotice=nullptr;
}

void APosadkaMode::CylinderSound(PosadkaCylinder::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaCylinder::Dialogue::Play(Cue);
    if (Track.empty()) {StopCylinderSound();return;}
    PlayChapterSignal(this,CylinderNotice,Track,0.,true,
        PosadkaCylinder::Part(Cue).Role!=PosadkaCylinder::Voice::None);
}

void APosadkaMode::StopCylinderSound()
{
    VoiceTail={};
    if (CylinderNotice.IsValid()) CylinderNotice->Stop();
    CylinderNotice=nullptr;
}

void APosadkaMode::EscapeSound(PosadkaEscape::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaEscape::Dialogue::Play(Cue,Story.Lead==PosadkaStory::Hero::Utyug);
    if (Track.empty()) {StopEscapeSound();return;}
    PlayChapterSignal(this,EscapeNotice,Track,0.,true,true);
}

void APosadkaMode::StopEscapeSound()
{
    VoiceTail={};
    if (EscapeNotice.IsValid()) EscapeNotice->Stop();
    EscapeNotice=nullptr;
}

void APosadkaMode::BankYardSound(PosadkaBankYard::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaBankYard::Dialogue::Play(Cue);
    if (Track.empty()) {StopBankYardSound();return;}
    PlayChapterSignal(this,BankYardNotice,Track,0.,true,true);
}

void APosadkaMode::StopBankYardSound()
{
    VoiceTail={};
    if (BankYardNotice.IsValid()) BankYardNotice->Stop();
    BankYardNotice=nullptr;
}

// №57. Смена четвёрки или плана не обрывает последнее касание.
void APosadkaMode::EightSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaEight::Dialogue::Play(Motel.Eight);
    if (Track.empty())
    {
        if (EightNotice.IsValid()) EightNotice->Stop();
        EightNotice=nullptr;
        VoiceTail={};
        return;
    }
    // Оставляем резерв для речи, сохраняя ровный темп двух четвёрок.
    PlayChapterSignal(this,EightNotice,Track,0.,true,Motel.Eight.Now!=PosadkaEight::Phase::Count);
}

void APosadkaMode::EightTap(int I,bool Hit)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Tap=PosadkaEight::Foley::Tap(I,Hit);
    if (!Tap.empty()) PlayChapterSignal(this,EightEcho,Tap,0.,true);
}

void APosadkaMode::StopEightSound()
{
    if (EightNotice.IsValid()) EightNotice->Stop();
    if (EightEcho.IsValid()) EightEcho->Stop();
    EightNotice=nullptr;
    EightEcho=nullptr;
    VoiceTail={};
}

void APosadkaMode::BraceSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaBrace::Dialogue::Play(Motel.Brace);
    if (Track.empty()) {StopBraceSound();return;}
    PlayChapterSignal(this,BraceNotice,Track,0.,true,
        Motel.Brace.Now!=PosadkaBrace::Phase::Fall);
}

void APosadkaMode::BraceRatchet(int Quarter)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    PlayChapterSignal(this,BraceNotice,PosadkaBrace::Foley::Ratchet(Quarter),0.,true);
}

void APosadkaMode::StopBraceSound()
{
    VoiceTail={};
    if (BraceNotice.IsValid()) BraceNotice->Stop();
    BraceNotice=nullptr;
}

void APosadkaMode::CourtesySound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaCourtesy::Dialogue::Play(Motel.Courtesy);
    if (Track.empty()) {StopCourtesySound();return;}
    PlayChapterSignal(this,CourtesyNotice,Track,0.,true,
        Motel.Courtesy.Now!=PosadkaCourtesy::Phase::Grip);
}

void APosadkaMode::StopCourtesySound()
{
    VoiceTail={};
    if (CourtesyNotice.IsValid()) CourtesyNotice->Stop();
    CourtesyNotice=nullptr;
}

void APosadkaMode::BusStopSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaBusStop::Dialogue::Play(Motel.BusStop);
    if (Track.empty()) {StopBusStopSound();return;}
    PlayChapterSignal(this,BusStopNotice,Track,0.,true,true);
}

void APosadkaMode::StopBusStopSound()
{
    VoiceTail={};
    if (BusStopNotice.IsValid()) BusStopNotice->Stop();
    BusStopNotice=nullptr;
}

void APosadkaMode::AdvanceSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Fund;
    if (V.Now==PosadkaAdvance::Phase::Live || V.Now==PosadkaAdvance::Phase::Trial ||
        (V.Now==PosadkaAdvance::Phase::Inspect && V.Item==1))
        LoadStoryMaster();
    const auto Track=PosadkaAdvance::Dialogue::Play(V,&StoryMaster);
    if (Track.empty()) {StopAdvanceSound();return;}
    PlayChapterSignal(this,AdvanceNotice,Track,0.,true,true);
}

void APosadkaMode::StopAdvanceSound()
{
    VoiceTail={};
    if (AdvanceNotice.IsValid()) AdvanceNotice->Stop();
    AdvanceNotice=nullptr;
}

void APosadkaMode::StudioSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& V=Motel.Studio;
    if (V.Handling())
    {
        // Время отсчитывается от Tab. Предмет не удерживает часы реплики.
        PlayChapterSignal(this,StudioNotice,PosadkaStudio::Foley::Transfer(V.TransferFrom),
                          V.Clock-V.TransferStart,true,false);
        return;
    }
    if (V.Now==PosadkaStudio::Phase::Mix || (V.Now==PosadkaStudio::Phase::Listen && !V.Friend))
        LoadStoryMaster();
    const auto Track=PosadkaStudio::Dialogue::Play(V,&StoryMaster);
    if (Track.empty()) {StopStudioSound();return;}
    PlayChapterSignal(this,StudioNotice,Track,0.,true,
        V.Now!=PosadkaStudio::Phase::Cue);
}

void APosadkaMode::StopStudioSound()
{
    VoiceTail={};
    if (StudioNotice.IsValid()) StudioNotice->Stop();
    StudioNotice=nullptr;
}

void APosadkaMode::WindowSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaWindow::Dialogue::Play(Motel.Window);
    if (Track.empty()) {StopWindowSound();return;}
    PlayChapterSignal(this,WindowNotice,Track,0.,true,
        Motel.Window.Audible());
}

void APosadkaMode::StopWindowSound()
{
    VoiceTail={};
    if (WindowNotice.IsValid()) WindowNotice->Stop();
    WindowNotice=nullptr;
}

void APosadkaMode::ContractSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaContract::Dialogue::Play(Motel.Contract);
    if (Track.empty()) {StopContractSound();return;}
    PlayChapterSignal(this,ContractNotice,Track,0.,true,
        Motel.Contract.Now!=PosadkaContract::Phase::Stamp);
}

void APosadkaMode::StopContractSound()
{
    VoiceTail={};
    if (ContractNotice.IsValid()) ContractNotice->Stop();
    ContractNotice=nullptr;
}

void APosadkaMode::OpenAirSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto& Take=Motel.Concert;
    if (Take.Now==PosadkaOpenAir::Phase::Check) LoadStoryMaster();
    const auto Track=PosadkaOpenAir::Dialogue::Play(Take,&StoryMaster);
    if (Track.empty()) {StopOpenAirSound();return;}
    PlayChapterSignal(this,ConcertNotice,Track,0.,true);
}

void APosadkaMode::StopOpenAirSound()
{
    if (ConcertNotice.IsValid()) ConcertNotice->Stop();
    ConcertNotice=nullptr;
}

void APosadkaMode::StopConvoySound()
{
    if (ConvoyNotice.IsValid()) ConvoyNotice->Stop();
    ConvoyNotice=nullptr;
}

void APosadkaMode::SidingSound(PosadkaSiding::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaChapterSpeech::Play(PosadkaSiding::Foley::Sound(Cue),Siding);
    PlayChapterSignal(this,SidingNotice,Track,0.,true);
}

void APosadkaMode::StopSidingSound()
{
    if (SidingNotice.IsValid()) SidingNotice->Stop();
    SidingNotice=nullptr;
}

void APosadkaMode::SpareSound(PosadkaSpare::Foley::Event Cue,bool Jammed)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaChapterSpeech::Play(PosadkaSpare::Foley::Sound(Cue,Jammed),Motel.Change);
    PlayChapterSignal(this,SpareNotice,Track,0.,true);
}

void APosadkaMode::StopSpareSound()
{
    if (SpareNotice.IsValid()) SpareNotice->Stop();
    SpareNotice=nullptr;
}

void APosadkaMode::LatchSound(PosadkaLatch::Foley::Event Cue,bool Neighbour)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaChapterSpeech::Play(PosadkaLatch::Foley::Sound(Cue,Neighbour),Motel.Knock);
    PlayChapterSignal(this,LatchNotice,Track,0.,true);
}

void APosadkaMode::StopLatchSound()
{
    if (LatchNotice.IsValid()) LatchNotice->Stop();
    LatchNotice=nullptr;
}

void APosadkaMode::WallSound(PosadkaWall::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaChapterSpeech::Wall(PosadkaWall::Foley::Sound(Cue),Motel.Dub,Cue);
    PlayChapterSignal(this,WallNotice,Track,0.,true);
}

void APosadkaMode::StopWallSound()
{
    if (WallNotice.IsValid()) WallNotice->Stop();
    WallNotice=nullptr;
}

void APosadkaMode::LetterSound(PosadkaMothersYard::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Track=PosadkaChapterSpeech::Play(PosadkaMothersYard::Foley::Sound(Cue),Motel.Visit);
    PlayChapterSignal(this,LetterNotice,Track,0.,true);
}
void APosadkaMode::StopLetterSound()
{
    if (LetterNotice.IsValid()) LetterNotice->Stop();
    LetterNotice=nullptr;
}

void APosadkaMode::DuetSound(PosadkaDuet::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    if (Cue==PosadkaDuet::Event::Remix || Cue==PosadkaDuet::Event::Read) LoadStoryMaster();
    const auto Track=PosadkaChapterSpeech::Play(PosadkaDuet::Foley::Sound(Cue,&StoryMaster),Motel.Showcase);
    PlayChapterSignal(this,DuetNotice,Track,0.,true);
}

void APosadkaMode::StopDuetSound()
{
    if (DuetNotice.IsValid()) DuetNotice->Stop();
    DuetNotice=nullptr;
}

void APosadkaMode::ProofSound(PosadkaProof::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    PlayChapterSignal(this,ProofNotice,PosadkaProof::Foley::Sound(Cue),0.,true);
}

void APosadkaMode::StopProofSound()
{
    if (ProofNotice.IsValid()) ProofNotice->Stop();
    ProofNotice=nullptr;
}

void APosadkaMode::AppraisalSound(PosadkaAppraisal::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    PlayChapterSignal(this,AppraisalNotice,PosadkaAppraisal::Foley::Sound(Cue),0.,true);
}

void APosadkaMode::StopAppraisalSound()
{
    if (AppraisalNotice.IsValid()) AppraisalNotice->Stop();
    AppraisalNotice=nullptr;
}

void APosadkaMode::MarketSound(PosadkaMarket::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    if (Cue==PosadkaMarket::Event::Ident) LoadStoryMaster();
    PlayChapterSignal(this,MarketNotice,PosadkaMarket::Foley::Sound(Cue,&StoryMaster),0.,true);
}

void APosadkaMode::StopMarketSound()
{
    if (MarketNotice.IsValid()) MarketNotice->Stop();
    MarketNotice=nullptr;
}

void APosadkaMode::WarmSound(PosadkaWarm::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    if (Cue==PosadkaWarm::Event::Beat) LoadStoryMaster();
    const auto Track=PosadkaWarm::Dialogue::Play(Motel.Warm,Cue,&StoryMaster);
    if (!Track.empty()) PlayChapterSignal(this,WarmNotice,Track,0.,true);
}

void APosadkaMode::StopWarmSound()
{
    if (WarmNotice.IsValid()) WarmNotice->Stop();
    WarmNotice=nullptr;
}

void APosadkaMode::SpotSound(PosadkaSpot::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    if (Cue==PosadkaSpot::Foley::Event::Run) LoadStoryMaster();
    PlayChapterSignal(this,SpotNotice,PosadkaSpot::Foley::Sound(Cue,&StoryMaster),0.,true);
}

void APosadkaMode::StopSpotSound()
{
    if (SpotNotice.IsValid()) SpotNotice->Stop();
    SpotNotice=nullptr;
}

void APosadkaMode::DeliverySound(PosadkaDelivery::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    PlayChapterSignal(this,DeliveryNotice,PosadkaDelivery::Foley::Sound(Cue),0.,true);
}

void APosadkaMode::StopDeliverySound()
{
    if (DeliveryNotice.IsValid()) DeliveryNotice->Stop();
    DeliveryNotice=nullptr;
}

void APosadkaMode::HomeSound(PosadkaHome::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    if (Cue==PosadkaHome::Foley::Event::Demo) LoadStoryMaster();
    PlayChapterSignal(this,HomeNotice,PosadkaHome::Foley::Sound(Cue,&StoryMaster,Motel.Home.Pair),0.,true);
}

void APosadkaMode::StopHomeSound()
{
    if (HomeNotice.IsValid()) HomeNotice->Stop();
    HomeNotice=nullptr;
}

void APosadkaMode::CheckoutSound(PosadkaCheckout::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Clip=PosadkaCheckout::Foley::Sound(Cue);
    // Команда в центре окна не должна заглушать сам удар замка или гудок.
    auto& Layer=PosadkaCheckout::Foley::CueMs(Cue) ? CheckoutSignal:CheckoutNotice;
    if (!Clip.empty()) PlayChapterSignal(this,Layer,Clip,0.,true);
}

void APosadkaMode::StopCheckoutSound()
{
    if (CheckoutNotice.IsValid()) CheckoutNotice->Stop();
    if (CheckoutSignal.IsValid()) CheckoutSignal->Stop();
    CheckoutNotice=nullptr;CheckoutSignal=nullptr;
}

void APosadkaMode::FamiliarSound()
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    if (Familiar.Now==PosadkaFamiliar::Phase::Listen) LoadStoryMaster();
    PlayChapterSignal(this,FamiliarNotice,PosadkaFamiliar::Signal(Familiar,Chapters.Book,&StoryMaster),0.,true);
}

void APosadkaMode::StopFamiliarSound()
{
    if (FamiliarNotice.IsValid()) FamiliarNotice->Stop();
    FamiliarNotice=nullptr;
}

void APosadkaMode::FairSound(PosadkaFair::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    using E=PosadkaFair::Foley::Event;
    const auto Clip=Fair.Now==PosadkaFair::Phase::Call && (Cue==E::Stretcher || Cue==E::Bag) ?
        PosadkaFair::Foley::Handoff(Fair.Patient(),Fair.Pilot,Fair.Cue()):PosadkaFair::Foley::Sound(Cue);
    if (!Clip.empty()) PlayChapterSignal(this,FairNotice,Clip,0.,true);
}

void APosadkaMode::StopFairSound()
{
    if (FairNotice.IsValid()) FairNotice->Stop();
    FairNotice=nullptr;
}

void APosadkaMode::DelightsSound(PosadkaDelights::Foley::Event Cue,unsigned Late)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    using E=PosadkaDelights::Foley::Event;
    if (Cue==E::Count || Cue==E::Clean || Cue==E::Duet) LoadStoryMaster();
    const auto Clip=PosadkaDelights::Foley::Sound(Cue,&StoryMaster,Late);
    if (!Clip.empty()) PlayChapterSignal(this,DelightsNotice,Clip,0.,true);
}

void APosadkaMode::StopDelightsSound()
{
    if (DelightsNotice.IsValid()) DelightsNotice->Stop();
    DelightsNotice=nullptr;
}

void APosadkaMode::StepsSound(PosadkaSteps::Foley::Event Cue,unsigned Late)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    using E=PosadkaSteps::Foley::Event;
    if (Cue==E::Voice || Cue==E::Clean || Cue==E::Duet) LoadStoryMaster();
    const auto Clip=PosadkaSteps::Foley::Sound(Cue,&StoryMaster,Late);
    if (!Clip.empty()) PlayChapterSignal(this,StepsNotice,Clip,0.,true);
}

void APosadkaMode::StopStepsSound()
{
    if (StepsNotice.IsValid()) StepsNotice->Stop();
    StepsNotice=nullptr;
}

void APosadkaMode::DawnSound(PosadkaDawn::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Clip=PosadkaDawn::Foley::Sound(Cue);
    if (!Clip.empty()) PlayChapterSignal(this,DawnNotice,Clip,0.,true);
}

void APosadkaMode::StopDawnSound()
{
    if (DawnNotice.IsValid()) DawnNotice->Stop();
    DawnNotice=nullptr;
}

void APosadkaMode::BillSound(PosadkaBill::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Clip=PosadkaBill::Foley::Sound(Cue);
    if (!Clip.empty()) PlayChapterSignal(this,BillNotice,Clip,0.,true);
}

void APosadkaMode::StopBillSound()
{
    if (BillNotice.IsValid()) BillNotice->Stop();
    BillNotice=nullptr;
}

void APosadkaMode::ShiftSound(PosadkaShift::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Clip=PosadkaShift::Foley::Sound(Cue);
    if (!Clip.empty()) PlayChapterSignal(this,ShiftNotice,Clip,0.,true);
}

void APosadkaMode::StopShiftSound()
{
    if (ShiftNotice.IsValid()) ShiftNotice->Stop();
    ShiftNotice=nullptr;
}

void APosadkaMode::BulletinSound(PosadkaBulletin::Foley::Event Cue,int Offset)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Clip=PosadkaBulletin::Foley::Sound(Cue,Offset);
    if (!Clip.empty()) PlayChapterSignal(this,BulletinNotice,Clip,0.,true);
}

void APosadkaMode::StopBulletinSound()
{
    if (BulletinNotice.IsValid()) BulletinNotice->Stop();
    BulletinNotice=nullptr;
}

void APosadkaMode::StarletSound(PosadkaStarlet::Foley::Event Cue)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    const auto Clip=PosadkaStarlet::Foley::Sound(Cue);
    if (!Clip.empty()) PlayChapterSignal(this,StarletNotice,Clip,0.,true);
}

void APosadkaMode::StopStarletSound()
{
    if (StarletNotice.IsValid()) StarletNotice->Stop();
    StarletNotice=nullptr;
}

void APosadkaMode::LoadWestSound()
{
    StopWestSound();
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    PlayChapterSignal(this,WestNotice,PosadkaWest::Loading(),0.,true);
}

void APosadkaMode::WestAnswer(int Pick)
{
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this) || Pick<1 || Pick>3) return;
    PlayChapterSignal(this,WestNotice,PosadkaWest::Answer(Pick),0.,true);
}

void APosadkaMode::StopWestSound()
{
    if (WestNotice.IsValid()) WestNotice->Stop();
    WestNotice=nullptr;
    if (IsValid(WestEngine))
    {
        WestEngine->Stop();
        WestEngine->SetSound(nullptr);
        WestEngine->DestroyComponent();
    }
    WestEngine=nullptr;
    WestLoop=nullptr;
    WestAudio={};
}

void APosadkaMode::WestMotor(double SpeedMs,bool Siren)
{
    if (GetNetMode()==NM_DedicatedServer || !std::isfinite(SpeedMs))
    {
        StopWestSound();
        return;
    }
    if (UGameplayStatics::IsGamePaused(this)) return;
    if (!IsValid(WestEngine) || !IsValid(WestLoop))
    {
        if (WestEngine || WestLoop) StopWestSound();
        WestLoop=NewObject<USoundWaveProcedural>(this);
        WestLoop->SetSampleRate(48000,false);
        WestLoop->NumChannels=2;
        WestLoop->Duration=INDEFINITELY_LOOPING_DURATION;
        WestEngine=NewObject<UAudioComponent>(this);
        WestEngine->bAutoActivate=false;
        WestEngine->bAutoDestroy=false;
        WestEngine->bIsUISound=false;
        WestEngine->bAllowSpatialization=false;
        WestEngine->SetSound(WestLoop);
        WestEngine->RegisterComponent();
    }
    // Запас 80–120 мс. Ввод сирены и обороты меняются без рестарта компонента.
    PosadkaWest::Cabin::Block Samples;
    constexpr int32 Size=sizeof(Samples);
    const int32 Ready=std::max(0,WestLoop->GetAvailableAudioByteCount());
    for (int32 Bytes=Ready;Bytes<4*Size;Bytes+=2*Size)
    {
        for (int I=0;I<2;++I)
        {
            WestAudio.Render(Samples,SpeedMs,Siren);
            WestLoop->QueueAudio(reinterpret_cast<const uint8*>(Samples.data()),Size);
        }
    }
    if (!WestEngine->IsPlaying()) WestEngine->Play();
}

void APosadkaMode::WardSound(bool Start,bool Caught)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    // Один компонент на всю сцену. До пятой секунды дорожки идентичны.
    if (Start)
    {
        StopRowSound();
        if (UGameplayStatics::IsGamePaused(this)) return;
        auto* Wave=NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(48000,false);
        Wave->NumChannels=2;
        Wave->Duration=INDEFINITELY_LOOPING_DURATION;
        const auto& First=PosadkaWard::Corridor::Reel().Lead;
        Wave->QueueAudio(reinterpret_cast<const uint8*>(First.data()),int32(First.size()*sizeof(int16)));
        if (auto* Sound=UGameplayStatics::CreateSound2D(this,Wave))
        {
            ChapterSignal=Sound;
            WardReel=Wave;
            Sound->bIsUISound=false;
            Sound->Play();
            Sound->StopDelayed(7.08f);
        }
        return;
    }
    // На 4,8 с исход известен. Отмена или повторный вызов не продлевают звук.
    auto* Wave=WardReel;
    WardReel=nullptr;
    if (!IsValid(Wave) || !ChapterSignal.IsValid() || !ChapterSignal->IsPlaying()) return;
    const auto& Tail=PosadkaWard::Corridor::Reel().Ends[Caught];
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Tail.data()),int32(Tail.size()*sizeof(int16)));
}

void APosadkaMode::SmokeSound(PosadkaSmoke::Cue Event)
{
    using PosadkaSmoke::Cue;
    if (GetNetMode()==NM_DedicatedServer || UGameplayStatics::IsGamePaused(this)) return;
    if (Event==Cue::Fire) return; // бесшовной петлёй управляет только SmokeAmbience
    if (Event!=Cue::Cough && Event!=Cue::Signal)
    {
        PlayChapterSignal(this,ChapterSignal,PosadkaSmoke::Sound(Event),0.,true);
        return;
    }
    if (!IsValid(SmokeFire) || !IsValid(SmokeLoop)) return;
    if (SmokeAlert.IsValid()) SmokeAlert->Stop();
    const auto Pcm=SmokeMono(Event);
    auto* Wave=SmokeWave(this);
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.data()),int32(Pcm.size()*sizeof(int16)));
    SmokeAlert=SmokeEmitter(this,Wave,SmokeSource,true);
    SmokeAlert->Play();
    SmokeAlert->StopDelayed(float(Pcm.size())/48000.f+.08f);
}

void APosadkaMode::SmokeAmbience(bool Enabled,float X,float Y)
{
    const bool Active=Enabled && GetNetMode()!=NM_DedicatedServer && std::isfinite(X) &&
        std::isfinite(Y) && !UGameplayStatics::IsGamePaused(this);
    if (!Active || !IsValid(SmokeFire) || !IsValid(SmokeLoop))
    {
        if (SmokeAlert.IsValid()) SmokeAlert->Stop();
        SmokeAlert=nullptr;
        if (IsValid(SmokeFire))
        {
            SmokeFire->Stop();
            SmokeFire->SetSound(nullptr);
            SmokeFire->DestroyComponent();
        }
        SmokeFire=nullptr;
        SmokeLoop=nullptr;
        if (!Active) return;
        SmokeLoop=SmokeWave(this);
        SmokeFire=SmokeEmitter(this,SmokeLoop,FVector(21428.1261,54670.3725,205.),false);
    }
    SmokeSource=FVector(100.*X,100.*Y,130.);
    if (SmokeAlert.IsValid()) SmokeAlert->SetWorldLocation(SmokeSource);
    // В очереди максимум один четырёхсекундный цикл и 250 мс предыдущего.
    // Новые данные добавляет только игровой поток, без обрыва на границе.
    if (SmokeLoop->GetAvailableAudioByteCount()<=48000*int32(sizeof(int16))/4)
    {
        static const auto Noise=SmokeMono(PosadkaSmoke::Cue::Fire);
        SmokeLoop->QueueAudio(reinterpret_cast<const uint8*>(Noise.data()),int32(Noise.size()*sizeof(int16)));
    }
    if (!SmokeFire->IsPlaying()) SmokeFire->Play();
}
