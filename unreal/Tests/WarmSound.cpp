// №37. Из unreal/ без аргументов — CSV, с именем события — PCM16 LR 48 кГц.
#include "../Source/Posadka35/PosadkaWarmSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string_view>

namespace
{
using namespace PosadkaWarm::Foley;
using PosadkaWarm::Event;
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

void Signals(const Pcm& Clip,Event Cue)
{
    for (int I:{0,1})
    {
        const int At=CueMs(Cue,I);
        assert(At==(Cue==Event::Beat ? 1000+1500*I:800+800*I));
        for (int Ch:{0,1})
        {
            assert(!Rms(Clip,Ch,At-35,At));
            assert(Rms(Clip,Ch,At,At+17)>880.);
            for (int Hz:{30,60,120})
            {
                const int Frame=At*Hz/1000;
                const int Start=Frame*(48000/Hz);
                assert(Start==48*At);
                int Peak=0;
                for (int N=Start;N<Start+48000/Hz;++N)
                    Peak=std::max(Peak,std::abs(int(Clip.at(2*N+Ch))));
                assert(Peak>2400);
            }
        }
    }
}

void Source(const PosadkaSound::Master& Song,const Pcm& Run)
{
    const Pcm Empty=Sound(Event::Beat);
    const PosadkaSound::Master Missing;
    assert(Empty==Sound(Event::Beat,&Missing));
    Signals(Empty,Event::Beat);
    Signals(Run,Event::Beat);
    if (!Song.Ready()) {assert(Run==Empty);return;}
    assert(Empty!=Run);
    Pcm Window(2750*96);
    Song.OnTheBet(Window.data(),2750*48,10.);
    for (int From:{210,1450})
        for (int I=96*From;I<96*(From+500);++I)
            assert(Empty[I]==0 && Run[I]==PosadkaFirst::FoleyDetail::Add(0,.85*Window[I]));
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Train","Tea","Cancel","Beat","Miss","Paper","Pen","Reveal"};
    constexpr int Span[]={3200,3600,1800,2750,940,3200,3200,3000};
    constexpr int Count=int(Event::Reveal)+1;
    static_assert(std::size(Names)==Count && std::size(Span)==Count);
    static_assert(CueMs(Event::Beat,-1)==-1 && CueMs(Event::Cancel,2)==-1);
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
    assert(Sound(Event(-1)).empty() && Sound(Event(int(Event::Watch)+1)).empty());
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,cue1_ms,cue2_ms,r02");
    for (int I=0;I<Count;++I)
    {
        const Event Cue=Event(I);
        const bool Run=Cue==Event::Beat;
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
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f,%d,%d,%d\n",I,Names[I],Span[I],
            Clip.size()/2,Peak,L,R,CueMs(Cue,0),CueMs(Cue,1),
            int(Run && Song.Ready()));
        assert(Peak>2400 && Peak<30000 && L>160. && R>160. && Different>Clip.size()/16);
        assert(Clip.size()==size_t(Span[I])*96);
        if (Cue==Event::Cancel) Signals(Clip,Cue);
        for (int Ch:{0,1})
        {
            assert(!Rms(Clip,Ch,0,4) && !Rms(Clip,Ch,Span[I]-8,Span[I]));
            if (Cue==Event::Tea) assert(!Rms(Clip,Ch,1800,3600));
        }
    }
    std::fprintf(stderr,"WarmSound: 8 stereo clips, cues at 30/60/120 Hz; %s\n",
        Song.Ready() ? "r02 and fallback checked":"fallback checked, no r02");
}
