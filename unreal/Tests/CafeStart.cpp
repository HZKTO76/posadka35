// c++ -std=c++20 -O2 -UNDEBUG Tests/CafeStart.cpp -o /tmp/CafeStart
// /tmp/CafeStart [cold.raw warm.raw running.raw] > start.csv    (48 kHz LR PCM16)
#include "../Source/Posadka35/PosadkaCafeStart.h"
#include "../Source/Posadka35/PosadkaCafe.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace
{
using PosadkaEncore::Detail::Ms;
using PosadkaEncore::Detail::Rate;
using Buf=std::vector<int16_t>;
double Rms(const Buf& B,int Begin,int End)
{
    assert(Begin>=0 && End>Begin && 2*End*Ms<=int(B.size()));
    double E=0;
    for (int I=2*Begin*Ms;I<2*End*Ms;++I) E+=double(B[I])*B[I];
    return std::sqrt(E/(2*Ms*(End-Begin)));
}
void Check(const char* Label,const Buf& B,int Open,int Stop)
{
    assert(int(B.size())==2*Stop*Ms);
    assert(!B[0] && !B[1] && !B[B.size()-2] && !B.back());
    int L=0,R=0,Stereo=0;
    for (int I=0;I<int(B.size());I+=2)
    {
        L=std::max(L,std::abs(int(B[I])));
        R=std::max(R,std::abs(int(B[I+1])));
        Stereo+=B[I]!=B[I+1];
    }
    assert(std::min(L,R)>4200 && std::max(L,R)<30000 && Stereo>int(B.size()/3));
    const double Before=Open ? Rms(B,Open-70,Open):0.;
    const double Fire=Rms(B,Open,Open+45);
    const double Bed=Rms(B,Stop-510,Stop-431),Tail=Rms(B,Stop-12,Stop);
    assert(Fire>2*Before && Bed>250 && Tail<.6*Bed);
    if (Open)
    {
        assert(Before>170);
        // Первый слышимый такт попадает в первый игровой кадр окна.
        for (int Hz:{30,60,120})
        {
            const int N=Open*Ms;
            const int Count=Rate/Hz;
            using PosadkaCafe::Ignition;
            using Event=Ignition::Event;
            Ignition Key;
            const double Dt=1./Hz;
            assert(Key.Tick(Dt,true,true,true,Open==740)==Event::Crank);
            assert(std::lround(Key.Catch()*Rate)==N && std::lround(Key.Limit()*Rate)==Stop*Ms);
            for (int J=0;J<N;J+=Count)
            {
                assert(!Key.Window());
                assert(Key.Tick(Dt,true,false,true,false)==Event::None);
            }
            assert(Key.Window() && Key.Tick(Dt,true,false,false,false)==Event::Started);
            const auto It=B.begin()+2*N;
            assert(std::any_of(It,It+2*Count,[](int16_t X){return std::abs(int(X))>3800;}));
        }
    }
    std::printf("%s,%d,%d,%d,%d,%.2f,%.2f,%.2f,%.2f\n",
                Label,Open,Stop,L,R,Before,Fire,Bed,Tail);
}
void Save(const char* File,const Buf& B)
{
    std::ofstream Out(File,std::ios::binary);
    Out.write(reinterpret_cast<const char*>(B.data()),std::streamsize(B.size()*sizeof(int16_t)));
    Out.close();
    assert(Out);
}
}
int main(int argc,char** argv)
{
    using namespace PosadkaCafe;
    assert(argc==1 || argc==4);
    const auto Cold=Crank(false),Hot=Crank(true),Started=Running();
    assert(Cold==Crank(false) && Hot==Crank(true) && Started==Running());
    assert(Cold==IgnitionNoise::Render(false,false) && Hot==IgnitionNoise::Render(false,true));
    assert(Started==IgnitionNoise::Render(true,false));
    std::puts("phase,catch_ms,stop_ms,left_peak,right_peak,before_rms,fire_rms,bed_rms,tail_rms");
    Check("cold",Cold,1050,1900);
    Check("warm",Hot,740,1650);
    Check("running",Started,0,1300);
    if (argc==4)
    {
        Save(argv[1],Cold);
        Save(argv[2],Hot);
        Save(argv[3],Started);
    }
}
