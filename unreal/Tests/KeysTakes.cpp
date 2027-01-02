// Из unreal/ через Tests/KeysTakes.sh. Без UE подменены файловая система, окно и звуковое устройство.
#include "PosadkaKeysLines.h"
#include "TakesFiles.h"
#include <cassert>
#include <cstring>
#include <functional>
#include <memory>
using int16=int16_t;
using int32=int32_t;
using uint8=uint8_t;
constexpr float INDEFINITELY_LOOPING_DURATION=10000.f;
constexpr int NM_DedicatedServer=1;
struct APosadkaMode;
struct FPosadkaKeysPlayer;
struct FDelegateHandle { bool Bound=false; bool IsValid() const {return Bound;} };
struct FSlateApplication
{
    static inline bool Active=true;
    std::function<void(bool)> Focus;
    static FSlateApplication& Get() {static FSlateApplication App;return App;}
    static bool IsInitialized(){return true;}
    bool IsActive() const {return Active;}
    auto& OnApplicationActivationStateChanged(){return *this;}
    FDelegateHandle AddWeakLambda(APosadkaMode*,std::function<void(bool)> F)
    {
        assert(!Focus);Focus=F;return {true};
    }
    void Remove(FDelegateHandle H){assert(H.Bound && Focus);Focus={};}
};
struct USoundWaveProcedural
{
    int NumChannels=0,Bytes=0;
    float Duration=0;
    void SetSampleRate(int R,bool){assert(R==48000);}
    void QueueAudio(const uint8* P,int32 Size)
    {
        assert(P && NumChannels==2 && Size>0 && Size%4==0 && Duration==INDEFINITELY_LOOPING_DURATION);
        Bytes=Size;
    }
};
struct UAudioComponent
{
    bool bIsUISound=true,Playing=false;
    int Starts=0,Bytes=0;
    float Volume=1.f;
    bool IsPlaying() const {return Playing;}
    void SetVolumeMultiplier(float Value){assert(Value>=.25f && Value<=1.f);Volume=Value;}
    void Play(){assert(!Playing && !bIsUISound);Playing=true;++Starts;}
    void Stop(){Playing=false;}
    void StopDelayed(float T){assert(Playing && std::abs(T-.08f-Bytes/192000.f)<1.e-5f);}
} Device;
bool IsValid(const UAudioComponent* Player){return Player!=nullptr;}
struct UGameplayStatics
{
    static inline bool Paused=false;
    static bool IsGamePaused(APosadkaMode*){return Paused;}
    static auto* CreateSound2D(APosadkaMode*,USoundWaveProcedural* W)
    {
        Device.bIsUISound=true;Device.Bytes=W->Bytes;return &Device;
    }
};
template<class T> T* NewObject(APosadkaMode*){static T Value;Value={};return &Value;}
template<class T> struct TWeakObjectPtr
{
    T* P=nullptr;
    bool IsValid() const {return P;}
    void Reset(){P=nullptr;}
    void operator=(T* Q){P=Q;}
    T* operator->(){assert(P);return P;}
};
template<class T> struct TSharedPtr:std::shared_ptr<T>{void Reset(){this->reset();}};
template<class T> auto MakeShared(){return TSharedPtr<T>{std::make_shared<T>()};}
struct APosadkaMode
{
    TSharedPtr<FPosadkaKeysPlayer> KeysPlayer;
    UAudioComponent* RoomAudio=nullptr;
    PosadkaStory::Campaign Story;
    PosadkaStory::FirstTake Debut;
    PosadkaStory::Encore Remix;
    PosadkaStory::Rescue::Signal MixerSignal;
    struct {bool Copied=false;} Order;
    struct {bool Solved=false;} Reel;
    struct {bool IsEmpty() const{return true;}} Error;
    bool bStory=true;
    int GetNetMode() const {return 0;}
    void StopKeysAudio();
    void UpdateKeysAudio();
};
#include "KeysLoader.inl"

namespace
{
using namespace PosadkaStory;
namespace Dub=PosadkaStory::Keys;
std::set<const Dub::Take*> Seen;

Dub::Cue Check(const Campaign& C,const FirstTake& D={},const Encore& R={},
               const Rescue::Signal& S={},bool Solved=false,bool Copied=false)
{
    const auto At=Dub::Select(C,D,R,S,Solved,Copied);
    if (At.Part)
    {
        assert(At.Elapsed>=0 && At.Elapsed<At.Part->LimitMs*.001);
        Seen.insert(At.Part);
    }
    return At;
}

void Gates()
{
    Campaign C;
    assert(!Check(C).Part);
    C.Mode=Phase::Choice;
    assert(!Check(C).Part);
    C.Mode=Phase::Scene;
    for (auto Result:{Job::Kept,Job::Broken})
    {
        Encore R;
        R.Start(Hero::Tsarev,Result,false);
        for (double T:{0.,3.199,3.2,6.399,6.4,9.399,9.4,13.999,14.,15.999})
        {
            R.Time=T;
            const auto At=Check(C,{},R);
            assert(bool(At.Part)==(T<9.4 || T>=14.));
            if (At.Part) assert(At.Part->Speaker==std::string_view(Name(R.Speaker())));
        }
    }
    for (Hero Lead:{Hero::Tsarev,Hero::Utyug}) for (bool Good:{false,true}) for (bool Wait:{false,true})
    {
        C.Lead=Lead;
        FirstTake D;
        D.Start(Lead,false);
        Dub::Cursor Track;
        int Starts=0;
        while (D.Open())
        {
            const auto At=Check(C,D);
            if (Track.Change(At) && At.Part) ++Starts;
            assert(!Track.Change(At));
            const bool Held=(Good && D.Window()) || (Wait && D.Time>=8.1);
            D.Advance(1./60,Held,false,false);
        }
        assert(Starts==4 && D.Good()==Good && D.Hesitated()==Wait);
        D.Close();
        const auto Replay=Check(C,D);
        assert(Replay.Part && std::string_view(Replay.Part->Key).starts_with("keys_playback_"));
    }
    const auto At=Check(C);
    Dub::Cursor Clock;
    assert(Clock.Change(At) && !Clock.Change(At));
    assert(!Clock.Change({At.Part,.03}) && Clock.Change(At));
    assert(Clock.Change({At.Part,.75}) && Clock.Change({}) && Clock.Change(At));
}

void Variants()
{
    Campaign C;
    C.Mode=Phase::Scene;
    for (auto Lead:{Hero::Tsarev,Hero::Utyug}) for (auto Driver:{Hero::Tsarev,Hero::Utyug})
    for (int I=0;I<32;++I)
    {
        C.Lead=Lead;C.StationDriver=Driver;
        C.Film=I&1;C.Together=I&2;C.Caught=I&4;
        C.Receipt=!C.Film && (I&8);
        C.Negative=C.Film && C.Together && C.Caught && (I&16);
        C.Compared=C.Negative;
        C.Live=false;
        for (auto Place:{Stop::Start,Stop::Projector,Stop::Parts,Stop::Shop,Stop::Paint,Stop::Garage,Stop::Square})
        {
            C.Place=Place;
            if (!C.CanStart()) continue;
            for (double T:{0.,4.,8.})
            {
                C.Time=T;
                Check(C,{},{},{},false,false);
                Check(C,{},{},{},true,true);
            }
        }
        C.Place=Stop::End;
        for (Job M:{Job::Missed,Job::Kept,Job::Broken})
        for (Job K:{Job::Missed,Job::Kept,Job::Broken}) for (int Pick:{1,2})
        {
            C.Mix=M;C.Keys=K;C.Live=Pick==2;
            C.Final=C.Resolve(Pick);
            for (double T:{0.,4.,8.,12.,16.,20.,21.4,24.,28.})
            {
                C.Time=T;
                const auto At=Check(C);
                if (At.Part && T==21.4) assert(std::abs(At.Elapsed-1.4)<1.e-6);
            }
            if (Rescue::Mixer(C))
            {
                Rescue::Signal S;
                C.Time=10.;S.Tick(C,true);
                assert(S.Called);
                C.Time=13.659;
                auto A=Check(C,{},{},S);
                C.Time=13.66;
                auto B=Check(C,{},{},S);
                assert(A.Part && A.Part->LimitMs==1660 && B.Part && B.Part->LimitMs==2340 && !B.Elapsed);
            }
        }
    }
}

void Playback(const fs::path& Folder)
{
    Content=Folder.parent_path().parent_path().parent_path();
    APosadkaMode M;
    M.Story.Mode=Phase::Scene;
    M.UpdateKeysAudio();
    const std::string Key="keys_start_tsarev_01";
    const bool Present=fs::is_regular_file(Folder/(Key+".pcm"));
    assert(Device.Playing==Present);
    const int Full=Device.Bytes,N=Requests[Key];
    for (int I=1;I<=24;++I)
    {
        M.Story.Time=I/60.;
        M.UpdateKeysAudio();
    }
    assert(Requests[Key]==N);
    UGameplayStatics::Paused=true;
    M.UpdateKeysAudio();
    assert(!Device.Playing && !M.KeysPlayer);
    UGameplayStatics::Paused=false;
    M.UpdateKeysAudio();
    assert(Requests[Key]==N+1);
    if (Present)
    {
        assert(Device.Playing && Device.Bytes==Full-4*19200);
        FSlateApplication::Active=false;
        auto Deactivate=FSlateApplication::Get().Focus;
        Deactivate(false);
        assert(!M.KeysPlayer && !Device.Playing && !FSlateApplication::Get().Focus);
        M.UpdateKeysAudio();
        assert(!Device.Playing);
        FSlateApplication::Active=true;
        M.UpdateKeysAudio();
        assert(Device.Playing);
    }
    M.Story.Time=0.;
    M.UpdateKeysAudio();
    assert(Device.Bytes==Full);
    M.Story.Mode=Phase::Choice;
    M.UpdateKeysAudio();
    assert(!M.KeysPlayer && !Device.Playing);
    M.bStory=false;
    M.Remix.Start(Hero::Tsarev,Job::Kept,false);
    M.Remix.Time=3.2;
    M.UpdateKeysAudio();
    assert(Device.Playing==fs::is_regular_file(Folder/"keys_bet_utug_01.pcm"));
    M.Remix.Time=9.4;
    M.UpdateKeysAudio();
    assert(!Device.Playing);
    M.StopKeysAudio();
}

// Run the actual player's gain changes on each frame. The test can also be
// run with a subset of the delivery, just like the game's subtitle fallback.
void EncorePlayback(const fs::path& Folder,std::ostream* Telemetry)
{
    Content=Folder.parent_path().parent_path().parent_path();
    for (int Hz:{30,60,120}) for (Job Mix:{Job::Kept,Job::Broken})
    {
        APosadkaMode M;
        UAudioComponent Room;
        M.RoomAudio=&Room;
        M.bStory=false;
        auto& R=M.Remix;
        R.Start(Hero::Tsarev,Mix,false);
        int Frames=0,Verse=0,Starts=Device.Starts,Expected=0,Lowered=0;
        bool Dipped=false;
        const Dub::Take* Last=nullptr;
        do
        {
            const auto At=Dub::Select(M.Story,M.Debut,R,M.MixerSignal,false,false);
            if (Last!=At.Part)
            {
                Lowered+=int(Dipped);
                Dipped=false;
                Last=At.Part;
                if (Last && fs::is_regular_file(Folder/(std::string(Last->Key)+".pcm"))) ++Expected;
            }
            M.UpdateKeysAudio();
            if (Telemetry && Hz==60)
                *Telemetry<<(Mix==Job::Kept ? "duet":"solo")<<','<<std::lround(R.Time*Hz)<<','
                          <<(At.Part ? At.Part->Key:"")<<','<<Device.Playing<<','<<Room.Volume<<'\n';
            if (!At.Part || !Device.Playing) assert(Room.Volume==1.f);
            if (Room.Volume<1.f)
            {
                assert(At.Part && Device.Playing);
                ++Frames;
                Dipped=true;
            }
            if (R.Time>=9.4 && R.Time<14.)
            {
                assert(Room.Volume==1.f && !Device.Playing);
                ++Verse;
            }
        } while (R.Advance(1./Hz,false,false,false));
        M.UpdateKeysAudio();
        Lowered+=int(Dipped);
        assert(!Device.Playing && !M.KeysPlayer && Device.Starts-Starts==Expected);
        assert(Verse==46*Hz/10 && Lowered==Expected);
        std::cerr<<(Mix==Job::Kept ? "duet":"solo")<<" "<<Hz<<" Hz: "<<Lowered
                 <<"/4 voice cues ducked, "<<Frames<<" frames, verse unity "<<Verse<<" frames\n";
        // Losing focus mid-phrase cannot leave the bed at conversational level.
        R.Start(Hero::Tsarev,Mix,false);
        for (int I=0;I<2*Hz && Room.Volume==1.f;++I)
        {
            R.Advance(1./Hz,false,false,false);
            M.UpdateKeysAudio();
        }
        if (Room.Volume<1.f)
        {
            auto Lost=FSlateApplication::Get().Focus;
            Lost(false);
            assert(!Device.Playing && !M.KeysPlayer && Room.Volume==1.f);
            M.UpdateKeysAudio();
            assert(Device.Playing && Room.Volume<1.f);
        }
        M.StopKeysAudio();
        assert(Room.Volume==1.f);
    }
}

void Delivery(const fs::path& Folder)
{
    std::set<std::string> Expected;
    for (const auto& L:Dub::Sheet)
    {
        if (!Seen.contains(&L)) std::cerr<<"unseen "<<L.Key<<"\n";
        assert(Seen.contains(&L));
        assert(Expected.insert(L.Key).second);
        assert(Dub::Match(L.Speaker,L.Text,0.).Part==&L);
        assert(!Dub::Match("?",L.Text,0.).Part);
        assert(!Dub::Match(L.Speaker,L.Text,L.LimitMs*.001).Part);
    }
    for (const auto& F:fs::directory_iterator(Folder))
        assert(F.path().extension()==".pcm" && Expected.contains(F.path().stem().string()));
    Content=Folder.parent_path().parent_path().parent_path();
    std::cout<<"key,role,limit_ms,bytes,stereo_frames,status\n";
    for (const auto& L:Dub::Sheet)
    {
        const auto File=Folder/(std::string(L.Key)+".pcm");
        const bool Present=fs::is_regular_file(File);
        const auto Samples=Dub::Load({&L,0.});
        assert(Requests[L.Key]==1 && Reads[L.Key]==int(Present));
        const auto Bytes=Present ? fs::file_size(File):0;
        if (Present)
        {
            assert(!Samples.empty() && Samples.size()==Bytes*2 && Bytes<=48u*L.LimitMs);
            assert(*std::max_element(Samples.begin(),Samples.end())>0);
            assert(*std::min_element(Samples.begin(),Samples.end())<0);
            const auto Resume=Dub::Load({&L,.25});
            assert(Resume.size()+24000==Samples.size());
            assert(std::equal(Resume.begin()+384,Resume.end(),Samples.begin()+24384));
            ++Played[L.Key];
        }
        else assert(Samples.empty());
        std::cout<<L.Key<<','<<L.Speaker<<','<<L.LimitMs<<','<<Bytes<<','<<Samples.size()/2
                 <<','<<(Present ? "mixed":"missing")<<'\n';
    }
    std::cerr<<Played.size()<<"/"<<Seen.size()<<" mixed\n";
    // Пустой каталог, битая длина, посторонний контейнер и тишина.
    Content=Folder/"absent";
    for (const auto& L:Dub::Sheet) assert(Dub::Load({&L,0.}).empty());
    const auto At=Dub::Cue{&Dub::Sheet[0],0.};
    std::vector<uint8_t> Bad(4800);
    assert(Dub::Render(At,Bad.data(),Bad.size()).empty());
    std::fill(Bad.begin(),Bad.end(),12);
    assert(!Dub::Render(At,Bad.data(),Bad.size()).empty());
    assert(Dub::Render(At,Bad.data(),4799).empty());
    assert(Dub::Render(At,Bad.data(),48*4000).empty());
    std::memcpy(Bad.data(),"RIFF",4);
    assert(Dub::Render(At,Bad.data(),Bad.size()).empty());
}
}

int main(int argc,char** argv)
{
    if (argc!=2 && argc!=3) return 2;
    std::ofstream Trace;
    if (argc==3)
    {
        Trace.open(argv[2]);
        if (!Trace) return 3;
        Trace<<"mix,frame60,requested_voice,started,bed_gain\n";
    }
    Gates();
    Variants();
    Delivery(fs::canonical(argv[1]));
    Playback(fs::canonical(argv[1]));
    EncorePlayback(fs::canonical(argv[1]),argc==3 ? &Trace:nullptr);
    if (argc==3 && !Trace.flush()) return 3;
}
