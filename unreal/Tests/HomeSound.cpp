// №34. Из unreal/ без аргументов — CSV, с именем события — PCM16 LR 48 кГц.
#include "../Source/Posadka35/PosadkaHomeSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <string_view>

namespace
{
using namespace PosadkaHome::Foley;
using Pcm=std::vector<int16_t>;

bool Load(PosadkaSound::Master& Song)
{
    std::ifstream In("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
    if (!In) return false;
    std::vector<uint8_t> Bytes(Song.Bytes);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Song.Bytes) && In.peek()==EOF);
    assert(Song.Load(Bytes.data(),Song.Bytes));
    return Song.Ready();
}

double Rms(const Pcm& Clip,int Ch,int A,int B)
{
    double Sum=0.;
    for (int N=A*48;N<B*48;++N)
    {
        const int X=Clip.at(2*N+Ch);
        Sum+=double(X)*X;
    }
    return std::sqrt(Sum/(48.*(B-A)));
}

void Check(const Pcm& Clip,Event Cue,int Duration)
{
    assert(Clip.size()==size_t(Duration)*96);
    const int At=CueMs(Cue);
    for (int Ch:{0,1})
    {
        const auto Level=[&](int A,int B){return Rms(Clip,Ch,A,B);};
        assert(!Level(0,5) && !Level(Duration-10,Duration));
        if (At)
        {
            if (Cue!=Event::Start) assert(!Level(At-50,At));
            assert(Level(At,At+32)>1400. && Level(At,At+32)>1.6*Level(At-32,At));
            for (int Hz:{30,60,120})
            {
                const int Frame=(At*Hz+999)/1000;
                const int First=Frame*(48000/Hz);
                assert(First>=48*At && First-48000/Hz<48*At);
                int Top=0;
                for (int I=First;I<First+48000/Hz;++I)
                    Top=std::max(Top,std::abs(int(Clip.at(2*I+Ch))));
                assert(Top>1000);
            }
        }
        switch (Cue)
        {
        case Event::Arrival:assert(Level(210,535)>Level(840,970) && Level(1390,1530)>380.);break;
        case Event::Keys:
            assert(Rms(Clip,1,563,604)>Rms(Clip,0,563,604));
            assert(Rms(Clip,0,1433,1494)>Rms(Clip,1,1433,1494));break;
        case Event::Tape:assert(Level(325,735)>90. && !Level(1550,1750));break;
        case Event::Neighbor:assert(Level(1280,1350)>Level(1600,1670)*2.);break;
        case Event::Start:assert(Level(522,833)>70. && Level(2050,2190)>500.);break;
        case Event::Miss:assert(Level(389,436)>Level(582,625));break;
        case Event::Sofa:assert(Level(251,624)>600. && Level(1893,1923)>950.);break;
        default:break;
        }
    }
}

void Source(const PosadkaSound::Master& Song,const Pcm& Demo)
{
    const auto Empty=Sound(Event::Demo);
    Check(Empty,Event::Demo,2600);
    const PosadkaSound::Master Missing;
    assert(Sound(Event::Demo,&Missing)==Empty);
    if (!Song.Ready()) {assert(Demo==Empty);return;}
    assert(Demo!=Empty);
    // Исходное окно r02 из №29. Сверяем оба канала до паузы и после неё.
    Pcm Slice(2*48000*6);
    Song.OnTheBet(Slice.data(),48000*6,10.);
    for (int I=0;I<2600*96;++I)
    {
        if (I<200*96 || I>=2550*96) assert(Demo[I]==Empty[I]);
        if ((I>=790*96 && I<1200*96) || (I>=1860*96 && I<2320*96))
            assert(Demo[I]==PosadkaFirst::FoleyDetail::Add(0,.75*Slice[I+1000*96]));
    }
}

}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Arrival","Keys","Demo","Neighbor","Tape","Miss","Start","Sofa"};
    constexpr int Duration[]={2400,2100,2600,2300,2500,2000,2700,2400};
    constexpr int Cues[]={0,0,1500,1250,1750,0,1300,0};
    constexpr int Count=int(Event::Sofa)+1;
    static_assert(std::size(Names)==Count && std::size(Cues)==Count && std::size(Duration)==Count);
    PosadkaSound::Master Song;
    const bool Ready=Load(Song);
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
    for (int I:{-1,Count}) assert(Sound(Event(I)).empty() && !CueMs(Event(I)));
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,cue_ms,frame30,frame60,frame120,r02");
    for (int I=0;I<Count;++I)
    {
        const Event E=Event(I);
        const auto Clip=Sound(E,&Song);
        const int At=CueMs(E),Span=Duration[I];
        assert(At==Cues[I] && Clip==Sound(E,&Song));
        if (E==Event::Demo) Source(Song,Clip);
        else assert(Clip==Sound(E));
        int Peak=0;
        for (int V:Clip) Peak=std::max(Peak,std::abs(V));
        const double L=Rms(Clip,0,0,Span),R=Rms(Clip,1,0,Span);
        const auto Frame=[At](int Hz){return At ? (At*Hz+999)/1000:-1;};
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f,%d,%d,%d,%d,%d\n",I,Names[I],Span,
            Clip.size()/2,Peak,L,R,At,Frame(30),Frame(60),Frame(120),int(Ready && E==Event::Demo));
        assert(Peak>1800 && Peak<30000 && L>75. && R>75.);
        Check(Clip,E,Span);
    }
    std::fprintf(stderr,"HomeSound: 8 effects and 4 cues at 30/60/120 Hz, %s\n",Ready ? "r02 checked":"no r02, fallback only");
}
