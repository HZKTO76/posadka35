// №31. FairSound <номер или имя> выдаёт s16le 48 кГц LR, без аргументов — проверка и CSV.
#include "../Source/Posadka35/PosadkaFairSound.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <string_view>

namespace
{
using namespace PosadkaFair::Foley;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& A,int Ch,int Start,int Stop)
{
    double Energy=0.;
    for (int I=Start*48;I<Stop*48;++I)
        Energy+=double(A.at(2*I+Ch))*A.at(2*I+Ch);
    return std::sqrt(Energy/((Stop-Start)*48));
}

double Tone(const Pcm& A,int Ch,int Start,double Hz)
{
    double X=0.,Y=0.;
    for (int I=0;I<72*48;++I)
    {
        const double P=PosadkaCafe::WindowSound::Tau*I*Hz/48000.;
        const double V=A.at(2*(Start*48+I)+Ch);
        X+=V*std::sin(P);
        Y+=V*std::cos(P);
    }
    return 2.*std::hypot(X,Y)/(72*48);
}

void Check(const Pcm& A,Event Cue)
{
    switch (Cue)
    {
    case Event::Arrival:
        assert(Rms(A,1,250,800)>Rms(A,1,1910,2110)*1.8);
        break;
    case Event::Door:
        assert(Rms(A,0,22,91)>Rms(A,1,22,91)*1.25);
        assert(Rms(A,0,788,830)>Rms(A,0,523,711)*1.6);
        break;
    case Event::Stretcher:
        for (int At:{44,524}) assert(Rms(A,0,At,At+26)>Rms(A,1,At,At+26)*1.22);
        assert(Rms(A,1,1690,1749)>Rms(A,1,1590,1688)*1.4);
        break;
    case Event::Bag:
        assert(Rms(A,0,41,165)>Rms(A,1,41,165));
        assert(Rms(A,1,823,864)>Rms(A,0,823,864)*1.2);
        break;
    case Event::Relay:
        assert(Tone(A,1,383,1556.)>2500. && Tone(A,1,183,1556.)<85.);
        assert(Rms(A,1,45,89)>Rms(A,1,162,262)*3.);
        break;
    case Event::Good:
        assert(Rms(A,1,10,162)>1.3*Rms(A,0,10,162));
        assert(Rms(A,1,312,340)>Rms(A,1,550,659));
        break;
    case Event::Late:
        assert(Rms(A,0,10,162)>1.27*Rms(A,1,10,162));
        assert(Rms(A,0,311,352)>2.*Rms(A,0,461,503));
        break;
    case Event::Clinic:
        for (int At:{287,1026,1765}) assert(Tone(A,0,At+4,1024.)>1500.);
        assert(Rms(A,1,1481,1515)>Rms(A,0,1481,1515)*1.42);
        break;
    case Event::Motel:
        for (int At:{287,1026,1765}) assert(Tone(A,0,At+4,1024.)<144.);
        assert(Rms(A,1,671,716)>Rms(A,0,671,716)*1.1);
        assert(Rms(A,0,1472,1553)>Rms(A,1,1472,1553)*1.25);
        break;
    }
}
}

int main(int argc,char** argv)
{
    constexpr const char* Names[]={"Arrival","Door","Stretcher","Bag","Relay","Good","Late","Clinic","Motel"};
    constexpr int Length[]={2200,1100,2100,1200,800,800,1100,2200,2200};
    constexpr int N=sizeof(Names)/sizeof(*Names);
    static_assert(N==int(Event::Motel)+1 && N==sizeof(Length)/sizeof(*Length));
    if (argc!=1)
    {
        if (argc!=2) return 2;
        for (int I=0;I<N;++I)
            if (std::string_view(argv[1])==std::to_string(I) || std::string_view(argv[1])==Names[I])
            {
                const auto Clip=Sound(Event(I));
                return std::fwrite(Clip.data(),sizeof(int16_t),Clip.size(),stdout)==Clip.size() ? 0:1;
            }
        return 2;
    }
    assert(Sound(Event(-1)).empty() && Sound(Event(N)).empty());
    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r");
    for (int I=0;I<N;++I)
    {
        const auto Clip=Sound(Event(I));
        assert(Clip.size()==size_t(Length[I])*96 && Clip==Sound(Event(I)));
        assert(!Clip.front() && !Clip[1] && !Clip.back() && !Clip[Clip.size()-2]);
        int Peak=0;
        for (const int V:Clip) Peak=std::max(Peak,std::abs(V));
        const double L=Rms(Clip,0,0,Length[I]),R=Rms(Clip,1,0,Length[I]);
        std::printf("%d,%s,%d,%zu,%d,%.2f,%.2f\n",I,Names[I],Length[I],Clip.size()/2,Peak,L,R);
        assert(L>80. && R>80. && Peak>1250 && Peak<27500);
        Check(Clip,Event(I));
    }
    std::fprintf(stderr,"FairSound: 9 deterministic stereo cues, handoff direction, radio and clinic timing OK\n");
}
