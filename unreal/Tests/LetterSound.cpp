// №42. Точки действия и переходы звукового двора. CSV, без файлов аудио.
#include "../Source/Posadka35/PosadkaLetterSound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaMothersYard::Foley;
using Pcm=std::vector<int16_t>;
double Level(const Pcm& Clip,int Ch,int From,int To)
{
    double Sum=0.;
    for (int I=From*48;I<To*48;++I)
    {
        const double S=Clip.at(2*I+Ch);
        Sum+=S*S;
    }
    return std::sqrt(Sum/((To-From)*48));
}

int Maximum(const Pcm& Clip,int Ch,int First,int Count)
{
    int Peak=0;
    for (int I=First;I<First+Count;++I)
        Peak=std::max(Peak,std::abs(int(Clip.at(2*I+Ch))));
    return Peak;
}

void CheckCue(const Pcm& Clip,int At)
{
    for (int Ch:{0,1})
    {
        assert(Level(Clip,Ch,At-499,At-213)>680.);
        assert(Level(Clip,Ch,At-32,At)==0.);
        assert(Level(Clip,Ch,At,At+36)>1600.);
        for (int Hz:{30,60,120})
        {
            const int Frame=Hz*At/1000;
            assert(Frame*(48000/Hz)==At*48);
            assert(Maximum(Clip,Ch,At*48,48000/Hz)>4900);
        }
    }
}
}

int main()
{
    constexpr const char* Titles[]={"Arrival","Lift","Pin","Miss","Open","Ask","Truth","Shift","Read","Key","Leave"};
    constexpr int Length[]={4000,2600,3200,2400,3200,3600,6000,6000,8000,4000,3200};
    constexpr int Count=int(Event::Leave)+1;
    static_assert(std::size(Titles)==Count && std::size(Length)==Count);
    static_assert(CueMs(Event::Lift)==1500 && CueMs(Event::Pin)==2100);
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,cue_ms,cue_sample");
    double Failed=0.;
    for (int I=0;I<Count;++I)
    {
        const Event E=Event(I);
        const auto Clip=Sound(E);
        const int Span=Length[I],At=CueMs(E);
        assert(Clip.size()==size_t(Span*96) && Sound(E)==Clip);
        int Stereo=0;
        for (int K=0;K<Span*48;++K) Stereo+=Clip[2*K]!=Clip[2*K+1];
        const int Peak=std::max(Maximum(Clip,0,0,Span*48),Maximum(Clip,1,0,Span*48));
        const double L=Level(Clip,0,0,Span),R=Level(Clip,1,0,Span);
        std::printf("%d,%s,%d,%d,%d,%.2f,%.2f,%d,%d\n",I,Titles[I],Span,Span*48,Peak,L,R,At,At<0 ? -1:At*48);
        assert(Peak>2400 && Peak<30000 && Stereo>Span*24 && L>145. && R>145.);
        for (int Ch:{0,1})
        {
            assert(!Level(Clip,Ch,0,5) && !Level(Clip,Ch,Span-5,Span));
            if (E==Event::Arrival)
                for (int T:{330,608}) assert(Level(Clip,Ch,T,T+51)>700.);
        }
        if (E==Event::Lift || E==Event::Pin) CheckCue(Clip,At);
        else assert(At==-1);
        if (E==Event::Miss) Failed=Level(Clip,1,53,120);
        if (E==Event::Open) assert(Failed>2.*Level(Clip,1,1350,1417));
        if (E==Event::Truth) assert(Level(Clip,1,2921,2967)>950.);
        if (E==Event::Shift) assert(Level(Clip,1,2664,2831)>510.);
        if (E==Event::Read) assert(Level(Clip,0,981,1457)>590.);
        if (E==Event::Key)
        {
            assert(Level(Clip,0,760,805)>1100.);
            assert(Level(Clip,1,2228,3597)>2.*Level(Clip,1,101,640));
        }
        if (E==Event::Leave)
            assert(Level(Clip,1,2671,2924)>1.3*Level(Clip,0,2671,2924));
    }
}
