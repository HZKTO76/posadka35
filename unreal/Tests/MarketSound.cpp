// №38. Без аргументов — CSV. Имя события — PCM16 LR 48 кГц в stdout.
#include "../Source/Posadka35/PosadkaMarketSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string_view>

namespace
{
using PosadkaMarket::Event;
using PosadkaMarket::Foley::Sound;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& Clip,int Ch,int Begin,int End)
{
    double Sum=0.;
    for (int N=Begin*48;N<End*48;++N)
    {
        const int X=Clip.at(2*N+Ch);
        Sum+=double(X)*X;
    }
    return std::sqrt(Sum/(48.*(End-Begin)));
}

void Signal(const Pcm& Clip,int Ch)
{
    constexpr int Start=2100*48;
    assert(Rms(Clip,Ch,110,610)>720.);
    assert(Rms(Clip,Ch,610,1780)>150.);
    assert(Rms(Clip,Ch,1960,2100)==0.);
    assert(Rms(Clip,Ch,2100,2170)>2.*Rms(Clip,Ch,110,610));
    int Before=0;
    for (int N=0;N<Start;++N) Before=std::max(Before,std::abs(int(Clip.at(2*N+Ch))));
    for (int Hz:{30,60,120})
    {
        const int Frame=2100*Hz/1000;
        assert(Frame*(48000/Hz)==Start);
        PosadkaMarket::Take V;
        V.Cut(PosadkaMarket::Phase::Buzzer);
        for (int F=0;F<=35*Hz/10;++F)
        {
            assert(V.Window()==(F>=Frame && F<35*Hz/10));
            V.Advance(1./Hz,0,false);
        }
        int Peak=0;
        for (int N=Start;N<Start+48000/Hz;++N)
            Peak=std::max(Peak,std::abs(int(Clip.at(2*N+Ch))));
        assert(Peak>6700 && Peak>Before*1.5);
    }
}

void Loop(const Pcm& Clip,int Ch)
{
    // Фон не замирает между повторами, перепад на стыке в пределах
    // соседних отсчётов. Движение полотна слышно в середине петли.
    const int Seam=std::abs(int(Clip.at(Ch))-Clip.at(Clip.size()-2+Ch));
    assert(Seam<800 && Rms(Clip,Ch,0,100)>330. && Rms(Clip,Ch,3300,3400)>330.);
    assert(Rms(Clip,Ch,1300,1900)>1.12*Rms(Clip,Ch,0,100));
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Market","Thermos","Till","Bus","Fish","Bird","Anchor","Wrong","Buzzer","Knock","Line","Stamp","Ident","Promise"};
    constexpr int Span[]={3200,2700,2700,2700,1800,1800,1800,1800,3500,1200,3400,2800,2800,2800};
    constexpr int Count=int(Event::Promise)+1;
    static_assert(std::size(Names)==Count && std::size(Span)==Count);
    if (argc!=1)
    {
        if (argc!=2) return 2;
        for (int I=0;I<Count;++I)
            if (std::string_view(argv[1])==Names[I])
            {
                const auto Clip=Sound(Event(I));
                return std::fwrite(Clip.data(),sizeof(int16_t),Clip.size(),stdout)==Clip.size() ? 0:1;
            }
        return 2;
    }
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,cue_ms,loop");
    for (int I=0;I<Count;++I)
    {
        const Event Cue=Event(I);
        const auto Clip=Sound(Cue);
        assert(Clip.size()==size_t(Span[I])*96 && Clip==Sound(Cue));
        int Peak=0;
        size_t Different=0;
        for (size_t N=0;N<Clip.size();N+=2)
        {
            Peak=std::max({Peak,std::abs(int(Clip[N])),std::abs(int(Clip[N+1]))});
            if (Clip[N]!=Clip[N+1]) ++Different;
        }
        const double L=Rms(Clip,0,0,Span[I]),R=Rms(Clip,1,0,Span[I]);
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f,%d,%d\n",I,Names[I],Span[I],
            Clip.size()/2,Peak,L,R,Cue==Event::Buzzer ? 2100:-1,int(Cue==Event::Line));
        assert(Peak>2400 && Peak<30000 && L>160. && R>160. && Different>Clip.size()/16);
        if (Cue==Event::Fish) assert(L>1.15*R);
        if (Cue==Event::Bird)
        {
            assert(std::abs(L-R)<.12*L);
            const auto Bus=Sound(Event::Bus);
            assert(Rms(Clip,0,304,362)>1400.);
            assert(std::equal(Clip.begin()+304*96,Clip.begin()+557*96,Bus.begin()+1680*96));
        }
        if (Cue==Event::Ident)
        {
            PosadkaSound::Master Song;
            std::ifstream In("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
            std::vector<uint8_t> Bytes(Song.Bytes);
            assert(In.read(reinterpret_cast<char*>(Bytes.data()),Song.Bytes));
            assert(In.peek()==EOF && Song.Load(Bytes.data(),Song.Bytes));
            const auto Mixed=Sound(Cue,&Song),Bird=Sound(Event::Bird);
            assert(Mixed!=Clip && Mixed.size()==Clip.size());
            assert(std::equal(Bird.begin()+304*96,Bird.begin()+557*96,Mixed.begin()+2051*96));
            for (auto S:Mixed) assert(std::abs(int(S))<32000);
        }
        if (Cue==Event::Anchor) assert(R>1.15*L);
        for (int Ch:{0,1})
        {
            if (Cue==Event::Line) Loop(Clip,Ch);
            else assert(!Rms(Clip,Ch,0,4) && !Rms(Clip,Ch,Span[I]-8,Span[I]));
            if (Cue==Event::Buzzer) Signal(Clip,Ch);
            if (Cue==Event::Knock)
            {
                assert(!Rms(Clip,Ch,400,460));
                assert(Rms(Clip,Ch,460,480)>2100. && Rms(Clip,Ch,640,660)>920.);
            }
        }
    }
    std::fprintf(stderr,"MarketSound: 14 stereo clips, buzzer sample 100800 at 30/60/120 Hz, intercom loop checked\n");
}
