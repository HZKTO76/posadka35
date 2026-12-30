// №35. Из unreal/ без аргументов — CSV. По имени эффекта — PCM16 LR 48 кГц.
#include "../Source/Posadka35/PosadkaDeliverySound.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaDelivery::Foley;
using Pcm=std::vector<int16_t>;

double Level(const Pcm& Clip,int Start,int Stop,int Ear)
{
    double Sum=0.;
    for (int N=48*Start;N<48*Stop;++N)
    {
        const double V=Clip.at(N*2+Ear);
        Sum+=V*V;
    }
    return std::sqrt(Sum/((Stop-Start)*48));
}

void VerifyCue(const Pcm& Clip,int At,int Ear)
{
    // Фиксируем фронт, а не максимум огибающей. Задержка между каналами
    // меньше одного мс. В предыдущем кадре ещё нет удара зуба.
    for (int Hz:{30,60,120})
    {
        const int Frame=At*Hz/1000;
        assert(At*Hz%1000==0 && Frame*(48000/Hz)==At*48);
        for (int Ch:{0,1})
        {
            int Peak=0;
            for (int N=0;N<48000/Hz;++N)
            {
                assert(!Clip.at(2*(At*48-1-N)+Ch));
                Peak=std::max(Peak,std::abs(int(Clip.at(2*(At*48+N)+Ch))));
            }
            assert(Peak>3000);
        }
    }
    for (int Ch:{0,1})
    {
        assert(Level(Clip,At-64,At,Ch)==0.);
        assert(Level(Clip,At,At+1,Ch)>500.);
        assert(Level(Clip,At,At+35,Ch)>1000.);
    }
    assert(Level(Clip,At,At+35,Ear)>1.1*Level(Clip,At,At+35,1-Ear));
}

void Check(const Pcm& Clip,Event E)
{
    const auto Pan=[&](int T,int Ear){return Level(Clip,T,T+42,Ear)>Level(Clip,T,T+42,1-Ear);};
    switch (E)
    {
    case Event::Load:
        VerifyCue(Clip,800,0);VerifyCue(Clip,1600,1);
        assert(Pan(326,0) && Pan(1250,1));break;
    case Event::Repair:
        VerifyCue(Clip,1000,1);assert(Pan(42,1) && Pan(1351,0));break;
    case Event::Loose:
        assert(Pan(69,0) && Pan(350,1));
        assert(Level(Clip,350,405,1)>Level(Clip,414,469,1));
        assert(Level(Clip,654,710,1)>Level(Clip,838,894,1));break;
    case Event::Shop:
        for (int At:{67,380,745}) assert(Pan(At,0) && Level(Clip,At,At+90,0)>700.);
        assert(!Level(Clip,700,740,0) && Pan(1040,0) && Pan(1320,1));break;
    case Event::Garage:
        assert(Pan(153,0) && Pan(746,1) && Pan(1420,1) && Pan(1910,0));
        assert(!Level(Clip,1250,1410,1));
        // Последний оборот головки. Задержка правого канала — 12 отсчётов.
        for (int N=0;N<=13;++N) assert(std::abs(int(Clip.at(2*(1910*48+N)+1)))<50);
        assert(std::abs(int(Clip.at(2*(1910*48+14)+1)))>50);
        break;
    case Event::Pickup:
        assert(Pan(293,0) && Pan(618,0) && Pan(1180,1));
        for (int At:{618,1180}) assert(Level(Clip,At,At+22,0)>1000.);
        break;
    }
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Load","Loose","Repair","Shop","Garage","Pickup"};
    constexpr int Span[]={2100,1180,1600,1800,2200,2250};
    constexpr int Count=int(Event::Pickup)+1;
    static_assert(std::size(Names)==Count && std::size(Span)==Count);
    if (argc>1)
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
    for (int Bad:{-1,Count}) assert(Sound(Event(Bad)).empty() && CueMs(Event(Bad))==-1);
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,cue0_ms,cue1_ms,first30,first60,first120,second30,second60,second120");
    for (int I=0;I<Count;++I)
    {
        const Event E=Event(I);
        const int A=CueMs(E),B=CueMs(E,1);
        assert(A==(I==0 ? 800:I==2 ? 1000:-1) && B==(I==0 ? 1600:-1));
        assert(A==CueMs(E,0) && CueMs(E,-1)==-1 && CueMs(E,2)==-1);
        const auto Clip=Sound(E);
        assert(Clip.size()==size_t(Span[I])*96 && Clip==Sound(E));
        int Peak=0;
        for (int V:Clip) Peak=std::max(Peak,std::abs(V));
        const double L=Level(Clip,0,Span[I],0),R=Level(Clip,0,Span[I],1);
        const auto Frame=[](int At,int Hz){return At<0 ? -1:At*Hz/1000;};
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f,%d,%d,%d,%d,%d,%d,%d,%d\n",
            I,Names[I],Span[I],Clip.size()/2,Peak,L,R,A,B,Frame(A,30),Frame(A,60),Frame(A,120),
            Frame(B,30),Frame(B,60),Frame(B,120));
        assert(Peak>2500 && Peak<27000 && L>125. && R>125.);
        for (int Ch:{0,1}) assert(!Level(Clip,0,5,Ch) && !Level(Clip,Span[I]-10,Span[I],Ch));
        Check(Clip,E);
    }
    std::fprintf(stderr,"DeliverySound: 6 stereo cues, clicks at 800/1600 and 1000 ms, 30/60/120 Hz OK\n");
}
