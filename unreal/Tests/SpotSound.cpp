// №36. Из unreal/ без аргументов — CSV, с именем события — PCM16 LR 48 кГц.
#include "../Source/Posadka35/PosadkaSpotSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string_view>

namespace
{
using namespace PosadkaSpot::Foley;
using Pcm=std::vector<int16_t>;

void Load(PosadkaSound::Master& Song)
{
    std::ifstream In("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
    if (!In) return;
    std::vector<uint8_t> Bytes(Song.Bytes);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Song.Bytes) && In.peek()==EOF);
    assert(Song.Load(Bytes.data(),Song.Bytes) && Song.Ready());
}

double Rms(const Pcm& Clip,int Ch,int A,int B)
{
    double Sum=0.;
    for (int I=A*48;I<B*48;++I)
    {
        const int X=Clip.at(2*I+Ch);
        Sum+=double(X)*X;
    }
    return std::sqrt(Sum/(48.*(B-A)));
}

void Signals(const Pcm& Clip)
{
    for (int I=0;I<3;++I)
    {
        const int At=CueMs(I);
        assert(At==1000+1500*I);
        const auto Level=[&](int Ch){return Rms(Clip,Ch,At,At+17);};
        if (I==0) assert(Level(0)>1.25*Level(1));
        if (I==1) assert(Level(1)>1.25*Level(0));
        if (I==2) assert(Level(1)==Level(0));
        for (int Ch:{0,1})
        {
            assert(!Rms(Clip,Ch,At-50,At) && Level(Ch)>1650.);
            for (int Hz:{30,60,120})
            {
                const int Frame=At*Hz/1000;
                const int Start=Frame*(48000/Hz);
                assert(Start==48*At);
                int Peak=0;
                for (int N=Start;N<Start+48000/Hz;++N)
                    Peak=std::max(Peak,std::abs(int(Clip.at(2*N+Ch))));
                assert(Peak>4100);
            }
        }
    }
}

void Source(const PosadkaSound::Master& Song,const Pcm& Run)
{
    const Pcm Empty=Sound(Event::Run);
    const PosadkaSound::Master Missing;
    assert(Empty==Sound(Event::Run,&Missing));
    Signals(Empty);
    Signals(Run);
    if (!Song.Ready()) {assert(Run==Empty);return;}
    assert(Empty!=Run);
    Pcm Window(6*48000*2);
    Song.OnTheBet(Window.data(),6*48000,10.);
    // По чистому отрезку с обеих сторон каждого удара. Не теряем
    // ни одного отсчёта при приглушении и восстановлении уровня.
    for (int From:{240,1700,3200,4700})
        for (int I=96*From;I<96*(From+480);++I)
            assert(Empty[I]==0 && Run[I]==PosadkaFirst::FoleyDetail::Add(0,.79*Window[I]));
}

void Check(const Pcm& Clip,Event Cue,int Span)
{
    assert(Clip.size()==size_t(Span)*96);
    if (Cue==Event::Guest) assert(Rms(Clip,1,2046,2073)>Rms(Clip,0,2046,2073));
    if (Cue==Event::Owner) assert(Rms(Clip,0,2844,2876)>Rms(Clip,1,2844,2876));
    for (int Ch:{0,1})
    {
        const auto Level=[&](int A,int B){return Rms(Clip,Ch,A,B);};
        assert(!Level(0,5) && !Level(Span-10,Span));
        switch (Cue)
        {
        case Event::Arrival:assert(Level(1475,1910)>Level(330,553));break;
        case Event::Miss:assert(Level(115,275)>2.*Level(720,985));break;
        case Event::Guest:assert(Level(2530,2710)>100. && Level(2046,2073)>550.);break;
        case Event::Owner:assert(!Level(2760,2844) && Level(2844,2876)>550.);break;
        case Event::Run:break;
        }
    }
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Arrival","Run","Miss","Guest","Owner"};
    constexpr int Span[]={2800,5500,1600,3400,3400};
    constexpr int Count=int(Event::Owner)+1;
    static_assert(std::size(Names)==Count && std::size(Span)==Count);
    static_assert(CueMs(-1)==-1 && CueMs(3)==-1 && CueMs(99999)==-1);
    PosadkaSound::Master Song;
    Load(Song);
    if (argc!=1)
    {
        if (argc!=2) return 2;
        for (int I=0;I<Count;++I)
            if (std::string_view(argv[1])==Names[I])
            {
                const auto Clip=Sound(Event(I),&Song);
                return std::fwrite(Clip.data(),sizeof(int16_t),Clip.size(),stdout)==Clip.size() ? 0:1;
            }
        return 2;
    }
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,cue1_ms,cue2_ms,cue3_ms,r02");
    for (int I=0;I<Count;++I)
    {
        const Event Cue=Event(I);
        const bool Run=Cue==Event::Run;
        const auto Clip=Sound(Cue,&Song);
        assert(Clip==Sound(Cue,&Song));
        if (Run) Source(Song,Clip);
        else assert(Clip==Sound(Cue));
        int Peak=0;
        size_t Different=0;
        for (size_t N=0;N<Clip.size();N+=2)
        {
            Peak=std::max({Peak,std::abs(int(Clip[N])),std::abs(int(Clip[N+1]))});
            if (Clip[N]!=Clip[N+1]) ++Different;
        }
        const double L=Rms(Clip,0,0,Span[I]),R=Rms(Clip,1,0,Span[I]);
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f,%d,%d,%d,%d\n",I,Names[I],Span[I],
            Clip.size()/2,Peak,L,R,Run ? CueMs(0):-1,Run ? CueMs(1):-1,Run ? CueMs(2):-1,
            int(Run && Song.Ready()));
        assert(Peak>2400 && Peak<30000 && L>160. && R>160. && Different>Clip.size()/16);
        Check(Clip,Cue,Span[I]);
    }
    std::fprintf(stderr,"SpotSound: 5 stereo clips, cues at 30/60/120 Hz; %s\n",
        Song.Ready() ? "r02 and fallback checked":"fallback checked, no r02");
}
