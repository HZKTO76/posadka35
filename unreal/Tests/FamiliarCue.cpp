// №32. Собирать вместе с PosadkaMaster.cpp. Запуск из unreal/, с r02 и без него.
#include "../Source/Posadka35/PosadkaFamiliarMix.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace
{
using namespace PosadkaFamiliar;
using namespace PosadkaCafe::WindowSound;

double Rms(const Pcm& Clip,int Start,int End,int Ch=1)
{
    double Sum=0.;
    for (int I=Start*Ms;I<End*Ms;++I)
    {
        const double X=Clip.at(2*I+Ch);
        Sum+=X*X;
    }
    return std::sqrt(Sum/((End-Start)*Ms));
}

// До первого щелчка выделяем отклик на запись, вычитая собственный шум линии.
// Спектр в окне Ханна измеряем по трём частотам до и после телефонного фильтра.
void Band(const PosadkaSound::Master& Track)
{
    Reading B;B.Choice[29]=2;
    const auto Source=PosadkaSteps::Foley::Sound(PosadkaSteps::Foley::Event::Clean,&Track);
    const auto Phone=Receiver(B,&Track),NoiseOnly=Receiver(B,nullptr);
    const auto Gain=[&](int Hz)
    {
        double X=0.,Y=0.,U=0.,V=0.;
        for (int N=0;N<Rate/2;++N)
        {
            const int I=220*Ms+N;
            const double Window=.5*(1.-std::cos(Tau*N/(Rate/2)));
            const double C=Window*std::cos(Tau*Hz*N/Rate),S=Window*std::sin(Tau*Hz*N/Rate);
            const double A=.5*(Source[2*I]+Source[2*I+1]),D=Phone[2*I+1]-NoiseOnly[2*I+1];
            X+=C*A;Y+=S*A;U+=C*D;V+=S*D;
        }
        return std::hypot(U,V)/std::hypot(X,Y);
    };
    const double Low=Gain(80),Mid=Gain(1000),High=Gain(8000);
    assert(Mid>1. && Mid<1.7 && Low<Mid*.45 && High<Mid*.6);
    std::printf("phone gain at 80/1000/8000 Hz %.3f %.3f %.3f\n",Low,Mid,High);
}

void Check(const PosadkaSound::Master* Track)
{
    int Peak=0,Count=0;
    for (int Cut:{1,2,3}) for (unsigned Late=0;Late<16;++Late)
    {
        Reading B;B.Choice[29]=Cut;B.StepsLate=Late;
        Call V;V.Late=Late;V.Cut(Phase::Listen);
        const auto Clip=Signal(V,B,Track);
        assert(Clip.size()==8*Rate);
        for (int X:Clip) Peak=std::max(Peak,std::abs(X));
        const int Gate=int(std::lround((V.Cue()-Call::Radius)*1000));
        assert(Gate==(Late&8 ? 3145:2980));
        assert(Rms(Clip,Gate-64,Gate-32)>10.*Rms(Clip,Gate-6,Gate));
        assert(std::all_of(Clip.begin()+2*Ms*Gate,Clip.end(),[](auto X){return !X;}));
        for (int I=0;I<3;++I)
        {
            const int T=PosadkaSteps::FootMs(I,Late);
            assert(Rms(Clip,T,T+18)>1.5*Rms(Clip,T-18,T));
            assert(Rms(Clip,T,T+18)>1000.);
        }
        const double L=Rms(Clip,0,4000,0),R=Rms(Clip,0,4000);
        assert(R>L*1.1 && R<L*1.5 && L>100.);
        if (!Late)
        {
            V.Tick(0.,true);assert(V.Now==Phase::Miss && !V.Retry);
            V.Cut(Phase::Listen);assert(Signal(V,B,Track)==Clip);
        }
        ++Count;
    }
    assert(Peak>10000 && Peak<23000);
    std::printf("master=%d clips=%d peak=%d\n",int(Track!=nullptr),Count,Peak);
}
}

int main()
{
    using namespace PosadkaFamiliar;
    Check(nullptr);
    PosadkaSound::Master Track;
    std::ifstream In("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
    if (In)
    {
        std::vector<uint8_t> Data(Track.Bytes);
        assert(In.read(reinterpret_cast<char*>(Data.data()),Track.Bytes));
        assert(In.peek()==EOF && Track.Load(Data.data(),Track.Bytes));
        Check(&Track);Band(Track);
    }
    for (int Pilot:{1,2})
    {
        Call V;V.First=Pilot;V.Cut(Phase::Answer);
        const auto Two=Signal(V,{});
        assert(Two==Foley::Sound(Foley::Event::Knock));
        assert(std::lround(V.Cue()*1000)==524+(524-44));
        V.Tick(0.,true);assert(V.Now==Phase::Miss && V.Retry);
        V.Cut(Phase::Answer);assert(Signal(V,{})==Two);
        V.T=V.Cue();V.Tick(0.,true);
        assert(V.Relay && V.Now==Phase::Decide);
        const auto Third=Signal(V,{});
        const int Ch=Pilot==1 ? 1:0;
        assert(Rms(Third,3,38,Ch)>1.2*Rms(Third,3,38,1-Ch));
        V.Relay=false;
        assert(Signal(V,{})==Foley::Sound(Foley::Event::Lift));
    }
}
