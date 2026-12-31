// №47. Анализ стерео PCM игры. ./SoundcheckSound > soundcheck-sound.csv
#include "../Source/Posadka35/PosadkaSoundcheckSound.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaSoundcheck::Foley;
using Pcm=std::vector<int16_t>;

double Rms(const Pcm& S,int From,int To,int Ear=-1)
{
    double Sum=0.;
    for (int I=From*48;I<To*48;++I)
        for (int Ch:{0,1}) if (Ear<0 || Ear==Ch)
        {
            const double X=S.at(2*I+Ch);
            Sum+=X*X;
        }
    return std::sqrt(Sum/((To-From)*(Ear<0 ? 96:48)));
}

// По реальной огибающей с шагом 1 мс. Между посылками и после них
// ветер, шины и отражение не должны давать ложную команду остановки.
std::vector<int> Bursts(const Pcm& S)
{
    std::vector<int> Edges;
    bool High=false;
    for (int T=0;T<2000;++T)
    {
        const double Level=Rms(S,T,T+1,1);
        if (High ? Level<820.:Level>1350.)
        {
            High=!High;
            Edges.push_back(T);
        }
    }
    return Edges;
}

// Записываем номер стереокадра первого выброса. Резонанс того же
// контакта не должен учитываться как ещё одно срабатывание реле.
std::vector<int> Attacks(const Pcm& S,int From,int Threshold)
{
    std::vector<int> Result;
    for (int I=From*96;I<int(S.size());++I)
        if (std::abs(int(S[I]))>Threshold)
        {
            Result.push_back(I/2);
            I+=86*96;
        }
    return Result;
}

void OnFrame(int Frame,int At)
{
    assert(Frame>=At*48 && Frame<(At+8)*48);
    for (int Hz:{30,60,120}) assert(Frame/(48000/Hz)==At*Hz/1000);
}
}

int main()
{
    constexpr const char* Names[]={"Start","Signal","Swap","Breakdown","Rescue","Solo","Crew","Finish"};
    constexpr int Length[]={4000,2000,4000,4000,4000,4000,4000,2000};
    constexpr int Count=int(Event::Finish)+1;
    static_assert(std::size(Names)==Count && std::size(Length)==Count);
    assert(Sound(Event(-1)).empty() && Sound(Event(Count)).empty());

    const auto Start=Sound(Event::Start),Signal=Sound(Event::Signal),Swap=Sound(Event::Swap);
    assert(Rms(Start,1350,2040)>2.*Rms(Start,680,748));
    assert(Rms(Start,2670,2730,1)>1.31*Rms(Start,2670,2730,0));
    const auto Edges=Bursts(Signal);
    assert(Edges.size()==4);
    for (int I:{0,1})
    {
        const int At=Edges[2*I],Span=Edges[2*I+1]-At;
        OnFrame(At*48,100+400*I);
        assert(Span>=128 && Span<=140);
        assert(Rms(Signal,At,At+128,1)>1.29*Rms(Signal,At,At+128,0));
    }
    assert(Rms(Swap,1500,1570,1)>1.19*Rms(Swap,1500,1570,0));
    assert(Rms(Swap,3100,3170,0)>1.39*Rms(Swap,3100,3170,1));

    const auto Failure=Sound(Event::Breakdown);
    assert(Rms(Failure,120,620)>2.7*Rms(Failure,1350,1560));
    const auto Relay=Attacks(Failure,1500,3100);
    assert(Relay.size()==6);
    for (int I=0;I<6;++I)
    {
        const int At=1600+400*I;
        OnFrame(Relay[I],At);
        assert(Rms(Failure,At,At+45)>1.64*Rms(Failure,At+124,At+340));
    }

    const auto Rescue=Sound(Event::Rescue),Solo=Sound(Event::Solo),Crew=Sound(Event::Crew);
    assert(Rms(Rescue,350,415,1)>1.28*Rms(Rescue,350,415,0));
    assert(Rms(Rescue,2100,2160,0)>1.17*Rms(Rescue,2100,2160,1));
    const auto Mic=Attacks(Solo,0,4680);
    assert(Mic.size()==1);
    OnFrame(Mic[0],2100);
    assert(Rms(Solo,1240,1600)>3.*Rms(Solo,2400,3100));
    assert(Rms(Crew,922,986,0)>1.28*Rms(Crew,922,986,1));
    assert(Rms(Crew,2590,2650,1)>2.1*Rms(Crew,2350,2470,1));
    const auto Stage=Sound(Event::Finish);
    for (int At:{753,1198})
    {
        assert(Rms(Stage,At,At+11,0)>1.13*Rms(Stage,At,At+11,1));
        assert(Rms(Stage,At+13,At+66,1)>1.28*Rms(Stage,At+13,At+66,0));
    }

    std::puts("event,name,duration_ms,frames,peak,rms_l,rms_r,bursts,first_ms,last_ms");
    for (int I=0;I<Count;++I)
    {
        const auto E=Event(I);
        const int Ms=Length[I];
        const auto S=Sound(E);
        assert(S.size()==size_t(Ms*96) && S==Sound(E));
        int Peak=0,Stereo=0;
        for (int J=0;J<Ms*96;++J)
        {
            Peak=std::max(Peak,std::abs(int(S[J])));
            if (J%2) Stereo+=S[J]!=S[J-1];
        }
        const double Left=Rms(S,0,Ms,0),Right=Rms(S,0,Ms,1);
        assert(Peak>3700 && Peak<18000 && Stereo>Ms*24 && Left>300. && Right>300.);
        assert(!Rms(S,0,5) && !Rms(S,Ms-5,Ms));
        std::printf("%d,%s,%d,%d,%d,%.2f,%.2f,",I,Names[I],Ms,Ms*48,Peak,Left,Right);
        if (E==Event::Signal) std::printf("2,%d,%d\n",Edges[0],Edges[2]);
        else if (E==Event::Breakdown) std::printf("6,%.2f,%.2f\n",Relay.front()/48.,Relay.back()/48.);
        else if (E==Event::Solo) std::printf("1,%.2f,%.2f\n",Mic[0]/48.,Mic[0]/48.);
        else std::puts(",,");
    }
}
