// №49. ./ContractSound > contract-sound.csv. Никаких внешних записей.
#include "../Source/Posadka35/PosadkaContractSound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaContract;
using namespace PosadkaContract::Foley;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& Clip,int Ch,int Begin,int End)
{
    double Sum=0.;
    for (int N=Begin*48;N<End*48;++N)
    {
        const double X=Clip.at(2*N+Ch);
        Sum+=X*X;
    }
    return std::sqrt(Sum/(48.*(End-Begin)));
}

void Strike(const Pcm& Clip,int At,int Minimum)
{
    for (int Hz:{30,60,120})
    {
        const int F=At*Hz/1000;
        assert(F*(48000/Hz)==At*48);
        for (int Ch:{0,1})
        {
            int Peak=0;
            for (int N=0;N<48000/Hz;++N)
                Peak=std::max(Peak,std::abs(int(Clip.at(2*(At*48+N)+Ch))));
            assert(Peak>Minimum);
        }
    }
}

void Paths()
{
    Take V;
    V.Now=Phase::Answer;
    V.Pick=1;
    const auto Wait=Sound(V);
    V.Pick=2;
    const auto Solo=Sound(V);
    V.Pick=3;V.Public=true;
    assert(Wait==Sound(V));
    V.Stamped=true;
    const auto Signed=Sound(V);
    assert(!std::equal(Wait.begin(),Wait.begin()+1000*96,Signed.begin()));
    assert(std::equal(Wait.begin()+1000*96,Wait.end(),Signed.begin()+1000*96));
    assert(std::equal(Wait.begin(),Wait.begin()+2000*96,Solo.begin()));
    assert(!std::equal(Wait.begin()+2000*96,Wait.begin()+3600*96,Solo.begin()+2000*96));
    assert(std::equal(Wait.begin()+3600*96,Wait.begin()+5400*96,Solo.begin()+3600*96));
    assert(!std::equal(Wait.begin()+6500*96,Wait.begin()+7100*96,Solo.begin()+6500*96));
    for (int Ch:{0,1}) assert(Rms(Wait,Ch,6520,6640)>Rms(Solo,Ch,6520,6640));
}
}

int main()
{
    constexpr const char* Names[]={"Idle","Entry","Desk","Read","Case","Tape","Stamp","Miss","Seal",
                                   "Choose","Answer","Review"};
    constexpr int Length[]={0,6000,0,4000,4000,4000,4000,2000,4000,0,10000,2000};
    constexpr int Count=int(Phase::Review)+1;
    static_assert(std::size(Names)==Count && std::size(Length)==Count);
    static_assert(ImpactMs==2500 && ApproachMs==2000 && FirstPenMs==4500 && SecondPenMs==6500);
    std::puts("pick,stamped,phase,duration_ms,peak,rms_l,rms_r,cue1_ms,cue2_ms");
    for (int Pick:{1,2,3}) for (bool Stamped:{false,true})
    {
        Take V;
        V.Pick=Pick;V.Stamped=Stamped;V.Public=true;
        for (int I=0;I<Count;++I)
        {
            V.Now=Phase(I);
            const auto Clip=Sound(V);
            assert(Clip.size()==size_t(Length[I])*96 && Clip==Sound(V));
            if (!Length[I]) continue;
            int Peak=0;
            for (int16_t X:Clip) Peak=std::max(Peak,std::abs(int(X)));
            const double Left=Rms(Clip,0,0,Length[I]),Right=Rms(Clip,1,0,Length[I]);
            const bool Stamp=V.Now==Phase::Stamp,Sign=V.Now==Phase::Answer;
            std::printf("%d,%d,%s,%d,%d,%.2f,%.2f,%d,%d\n",Pick,int(Stamped),Names[I],Length[I],Peak,
                Left,Right,Stamp ? ApproachMs:Sign ? FirstPenMs:-1,Stamp ? ImpactMs:Sign && Pick!=2 ? SecondPenMs:-1);
            assert(Peak>1800 && Peak<12000 && Left>100. && Right>100. && Left!=Right);
            for (int Ch:{0,1}) assert(!Rms(Clip,Ch,0,4) && !Rms(Clip,Ch,Length[I]-5,Length[I]));
            if (Stamp)
            {
                Strike(Clip,ApproachMs,2400);
                Strike(Clip,ImpactMs,5200);
                for (int Ch:{0,1}) assert(Rms(Clip,Ch,2490,2500)*8.<Rms(Clip,Ch,2500,2520));
            }
            if (Sign)
            {
                Strike(Clip,FirstPenMs,1700);
                if (Pick!=2) Strike(Clip,SecondPenMs,1700);
            }
        }
    }
    Paths();
}
