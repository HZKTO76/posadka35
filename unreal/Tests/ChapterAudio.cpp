// Жизненный цикл звука в настоящих методах главы. AudioComponent и очередь заменены.
#include "PosadkaCafe.h"
#include "PosadkaDebt.h"
#include "PosadkaCafeFoley.h"
#include "PosadkaCafeStart.h"
#include "PosadkaDebtSound.h"
#include "PosadkaVerse.h"
#include "PosadkaVerseSound.h"
#include "PosadkaDitchSound.h"
#include "PosadkaGate.h"
#include "PosadkaSoundcheck.h"
#include "PosadkaRow.h"
#include "PosadkaRowSound.h"
#include "PosadkaRiverSound.h"
#include "PosadkaBeatDrive.h"
#include "PosadkaBeatSound.h"
#include "PosadkaBoxRide.h"
#include "PosadkaGateSound.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using int16=int16_t;
using int32=int32_t;
using uint8=uint8_t;
constexpr int NM_DedicatedServer=1;
constexpr float INDEFINITELY_LOOPING_DURATION=10000.f;
struct USoundWaveProcedural
{
    int NumChannels=0;
    float Duration=0;
    std::vector<int16> Queued;
    void SetSampleRate(int Hz,bool) {assert(Hz==48000);}
    void QueueAudio(const uint8* Bytes,int32 Count)
    {
        assert(Count>0 && Count%4==0 && NumChannels==2 && Duration==INDEFINITELY_LOOPING_DURATION);
        Queued.resize(Count/2);
        std::memcpy(Queued.data(),Bytes,Count);
    }
} Stream;

struct UAudioComponent
{
    void Stop() {Playing=false;}
    bool Playing=false;
    int Starts=0,Stops=0,Fades=0;
    float Duration=0.;
    void Play() {++Starts;}
    void StopDelayed(float Seconds) {Duration=Seconds; ++Stops;}
    void FadeOut(float Seconds,float Final) {assert(Seconds>0 && Seconds<.02f && Final==0); ++Fades;}
} Device;

struct APosadkaMode;
template<typename T> struct TWeakObjectPtr
{
    T* P=nullptr;
    bool IsValid() const {return P!=nullptr;}
    void operator=(T* Value) {P=Value;}
    T* operator->() {return P;}
};
template<typename T> T* NewObject(APosadkaMode*) {Stream={};return &Stream;}
struct UGameplayStatics
{
    static inline bool Muted=false;
    static UAudioComponent* CreateSound2D(APosadkaMode*,USoundWaveProcedural* Wave)
    {
        assert(Wave==&Stream);
        return Muted ? nullptr:&Device;
    }
};
struct APosadkaMode
{
    PosadkaBeat::Drive BeatRide;
    PosadkaDebt::Session Debt;
    PosadkaCafe::Take Cafe;
    PosadkaCafe::Ignition Starter;
    TWeakObjectPtr<UAudioComponent> ChapterSignal;
    int Mode=0;
    int GetNetMode() const {return Mode;}
    void ChapterReply(bool);
    void CafeSound();
    void StarterSound(PosadkaCafe::Ignition::Event);
    PosadkaSound::Master StoryMaster;
    PosadkaVerse::Recording Verse;
    void LoadStoryMaster() {}
    void BeginPull();
    void StopPull();
    PosadkaBox::Run BoxRun;
    bool bBoxMenu=false;
    PosadkaSoundcheck::Set CheckSet;
    PosadkaGate::Visit Gate;
    void GateSound();
    void BoxContact(double Side,double Kmh);
    void PlayCheck(int32 I);
    PosadkaRow::Visit RowScene;
    void RiverSound(PosadkaRiver::Cue);
    struct {PosadkaChapters::Reading Book;} Chapters;
    void BeatSound(bool);
    void RowSound(bool);
    void StopRowSound();
    void StopCheck();
    void GateReply();
    TWeakObjectPtr<UAudioComponent> GateEcho;
    void StopBeacon() {}
    void PlayVerse();
    void StopVerseSound();
    void PlayDebt();
    void PlayIdent(int);
    void CloseDebt();
};
#include "ChapterAudio.inl"

int main()
{
    APosadkaMode M;
    using Turn=PosadkaCafe::Ignition::Event;
    M.Mode=NM_DedicatedServer;
    M.PlayDebt();
    M.PlayIdent(5);
    M.StarterSound(Turn::Crank);
    M.CafeSound();
    M.ChapterReply(false);
    assert(Device.Starts==0 && Stream.Queued.empty());
    M.Mode=0;
    UGameplayStatics::Muted=true;
    M.Debt.Replay();
    M.PlayDebt();
    assert(!Device.Starts && *std::max_element(M.Debt.Peaks.begin(),M.Debt.Peaks.end())==1.f);
    M.CloseDebt();
    UGameplayStatics::Muted=false;
    for (bool Kiosk:{false,true})
    {
        M.Debt.Kiosk=Kiosk;
        M.Debt.Replay();
        M.PlayDebt();
        assert(Stream.Queued==(Kiosk ? PosadkaDebt::Station():PosadkaDebt::Garage()));
        assert(std::abs(Device.Duration-6.08f)<.0001f);
        int Before=Device.Fades;
        M.PlayDebt();
        M.CloseDebt();
        assert(!M.Debt.Active() && Device.Fades==Before+2);
    }
    for (int Mask:{3,5,6,7})
    {
        M.PlayIdent(Mask);
        assert(Stream.Queued==PosadkaDebt::Ident(Mask));
    }
    M.Cafe={true,false,false,false,1,3.625};
    M.CafeSound();
    const auto Voice=PosadkaCafe::Foley(false,2,false);
    assert(Stream.Queued.size()==Voice.size()-348000);
    assert(std::equal(Stream.Queued.begin(),Stream.Queued.end(),Voice.begin()+348000));
    for (bool Warm:{false,true})
    {
        M.Starter.Paid=Warm;
        M.StarterSound(Turn::Crank);
        assert(Stream.Queued==PosadkaCafe::Crank(Warm));
        int Before=Device.Fades;
        M.StarterSound(Turn::Release);
        assert(Device.Fades==Before+1);
        M.StarterSound(Turn::Started);
        assert(Stream.Queued==PosadkaCafe::Running());
    }
    M.ChapterReply(true);
    assert(Stream.Queued==PosadkaChapters::RoofReply(true));
    M.Verse.Start(true,false,true);
    M.PlayVerse();
    assert(Stream.Queued==PosadkaVerse::TakeAudio(nullptr,true,false));
    assert(std::abs(Device.Duration-8.08f)<.0001f);
    const int Fades=Device.Fades;
    M.StopVerseSound();
    assert(Device.Fades==Fades+1);
    M.BeginPull();
    assert(Stream.Queued==PosadkaDitch::RescueAudio() && std::abs(Device.Duration-4.08f)<.0001f);
    M.StopPull();
    M.GateSound();
    assert(Stream.Queued==PosadkaGate::Ambience());
    M.Gate.Scene.T=3.25;
    M.GateReply();
    assert(Stream.Queued.size()==2*84000);
    assert(std::equal(Stream.Queued.begin(),Stream.Queued.end(),PosadkaGate::Reply().begin()+312000));
    M.GateSound();
    assert(Device.Starts==Device.Stops && Device.Starts==19);
    for (bool Tape:{false,true})
    {
        M.bBoxMenu=true;
        M.CheckSet.Start(Tape);
        M.PlayCheck(-1);
        assert(Stream.Queued==PosadkaSoundcheck::Bed(nullptr,Tape));
        for (int I=0;I<3;++I)
        {
            M.CheckSet.T=M.CheckSet.At(I)+.71;
            M.CheckSet.Hits=I==1 ? 1:7;
            M.PlayCheck(I);
            const auto Answer=PosadkaSoundcheck::Answer(nullptr,M.CheckSet,I);
            const size_t Begin=2*size_t(M.CheckSet.T*48000.);
            assert(Answer.size()==Stream.Queued.size()+Begin &&
                   std::equal(Stream.Queued.begin(),Stream.Queued.end(),Answer.begin()+Begin));
        }
        const int Last=Device.Fades;
        M.StopCheck();
        assert(Device.Fades==Last+2 && !M.bBoxMenu && !M.CheckSet.Active);
    }
    assert(Device.Starts==Device.Stops && Device.Stops==27);
    const auto Energy=[&](double B,double Speed)
    {
        M.BoxContact(B,Speed);
        assert(Stream.Queued.size()==530*48*2);
        double L=0.,R=0.;
        for (size_t N=0;N<Stream.Queued.size();N+=2)
        {
            const int Left=Stream.Queued[N],Right=Stream.Queued[N+1];
            assert(std::abs(Left)<32767 && std::abs(Right)<32767);
            L+=Left*Left;
            R+=Right*Right;
        }
        assert((B>0. && R>2.*L) || (B<0. && L>2.*R) || (B==0. && R==L));
        return L+R;
    };
    const double RightHit=Energy(.69,8.);
    assert(RightHit==Energy(-.69,8.) && RightHit>2.*Energy(.69,2.));
    assert(Energy(0.,12.)>RightHit && Device.Starts==Device.Stops && Device.Stops==31);
    for (auto C:{PosadkaRiver::Cue::Start,PosadkaRiver::Cue::Warning,PosadkaRiver::Cue::Tap,PosadkaRiver::Cue::Ambush})
    {
        M.RiverSound(C);
        assert(Stream.Queued==PosadkaRiver::Sound(C));
    }
    M.BeatRide.Line=1;
    M.Chapters.Book.Choice[13]=1;
    M.BeatSound(false);
    assert(Stream.Queued==PosadkaBeat::Phrase(nullptr,1,1));
    for (bool Hit:{false,true})
    {
        M.BeatRide.Hit=Hit;
        M.BeatRide.T=Hit ? 3.:4.22;
        M.BeatSound(true);
        const double At=Hit ? 3.:4.2;
        const auto Audio=PosadkaBeat::Echo(nullptr,1,1,Hit,At);
        assert(std::equal(Stream.Queued.begin(),Stream.Queued.end(),Audio.begin()+2*size_t(At*48000.),Audio.end()));
    }
    M.RowScene.Start(false,1,false,false);
    M.RowSound(false);
    assert(Stream.Queued==PosadkaRow::Front(nullptr,1,false));
    M.RowScene.Scene.T=7.10;
    M.RowSound(true);
    const auto Reply=PosadkaRow::Handoff(1);
    assert(std::equal(Stream.Queued.begin(),Stream.Queued.end(),Reply.begin()+2*size_t(7.10*48000.),Reply.end()));
    M.RowScene.Start(true,3,false,false);
    M.RowSound(false);
    assert(Stream.Queued==PosadkaRow::Call(3));
    M.RowScene.Scene.T=6.70;
    M.RowSound(true);
    const auto Recording=PosadkaRow::Capture();
    assert(std::equal(Stream.Queued.begin(),Stream.Queued.end(),Recording.begin()+2*size_t(6.70*48000.),Recording.end()));
    M.StopRowSound();
    assert(Device.Starts==Device.Stops && Device.Stops==43);
    std::printf("Chapter audio mock OK, %d scheduled stops, silent HUD and alternate takes\n",Device.Stops);
}
