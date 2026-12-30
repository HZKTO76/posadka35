// c++ -std=c++20 -O2 -Wall -Wextra -Werror -Wshadow -UNDEBUG Tests/DebtSound.cpp -o /tmp/DebtSound
// /tmp/DebtSound [garage.raw station.raw [ident.raw]] > debt.csv    (48 kHz LR PCM16)
#include "../Source/Posadka35/PosadkaDebtSound.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace
{
using namespace PosadkaDebt::WorkshopAudio;
double Rms(const Pcm& B,int Begin,int End)
{
    assert(Begin>=0 && Begin<End && 2*End*Ms<=int(B.size()));
    double Energy=0.;
    for (int I=2*Begin*Ms;I<2*End*Ms;++I) Energy+=double(B[I])*B[I];
    return std::sqrt(Energy/(2*Ms*(End-Begin)));
}

int Peak(const Pcm& B,int Begin,int End)
{
    int Max=0;
    for (int I=2*Begin*Ms;I<2*End*Ms;++I) Max=std::max(Max,std::abs(int(B[I])));
    return Max;
}

void Check(const Pcm& B)
{
    assert(B.size()==576000 && Rate==48000);
    assert(B[0]==0 && B[1]==0 && B.back()==0 && B[B.size()-2]==0);
    int Different=0;
    for (int I=0;I<Frames;++I) Different+=B[I*2]!=B[I*2+1];
    assert(Different>Frames*.86 && Peak(B,0,6000)<30000);
    for (int I=0;I<6000;I+=250) assert(Rms(B,I,I+250)>95.);
}

void Cue(const Pcm& B,const char* Label,int At,bool Whistle=false)
{
    const int Width=Whistle ? 80:8;
    const double Quiet=Rms(B,At-19,At),Strike=Rms(B,At,At+Width);
    const int High=Peak(B,At,At+Width);
    std::printf("%s,%d,%d,%d,%.2f,%.2f\n",Label,At,High,Peak(B,0,6000),Quiet,Strike);
    assert(Strike>3.*Quiet && High>5400);
    if (!Whistle) assert(Peak(B,At,At+1)>9200 && Peak(B,At-1,At)<5800);
    for (int Fps:{30,60,120})
    {
        const int Frame=1000/Fps;
        assert(Peak(B,At,At+Frame)>2650);
    }
}

void Save(const char* Path,const Pcm& B)
{
    std::ofstream Out(Path,std::ios::binary);
    Out.write(reinterpret_cast<const char*>(B.data()),std::streamsize(B.size()*sizeof(int16_t)));
    Out.close();
    assert(Out);
}
}

int main(int argc,char** argv)
{
    assert(argc==1 || argc==3 || argc==4);
    const auto Garage=PosadkaDebt::Garage(),Station=PosadkaDebt::Station();
    assert(Garage==Bay() && Station==Pavement());
    Check(Garage);
    Check(Station);
    std::puts("event,at_ms,peak,scene_peak,before_rms,cue_rms");
    for (int At:{1200,2850,4500})
    {
        Cue(Garage,"wrench",At);
        assert(Rms(Garage,At-288,At-133)>Rms(Garage,At-629,At-423)*1.5);
    }
    Cue(Station,"receipt_1",1230);
    Cue(Station,"horn",2700,true);
    Cue(Station,"receipt_2",4650);
    // Длинный прямой гудок, за ним слышно эхо до новой протяжки чека.
    assert(Rms(Station,3000,3900)>1700.);
    Pcm Solo(Frames*2);
    Horn(Solo);
    assert(Peak(Solo,0,2700)==0 && Rms(Solo,4180,4260)>265. && Peak(Solo,4733,6000)==0);
    const auto Straight=PosadkaDebt::Ident(7);
    for (int Marks:{3,5,6})
    {
        const auto Alt=PosadkaDebt::Ident(Marks);
        assert(Alt.size()==Straight.size() && Alt.size()==2*2070*Ms);
        for (int J=0;J<3;++J)
        {
            const int I=J*690*2*Ms;
            assert(std::equal(Alt.begin()+I,Alt.begin()+I+690*2*Ms,Straight.begin()+I)==bool(Marks&(1<<J)));
            assert(Rms(Alt,690*J+20,690*J+370)>50.);
        }
    }
    if (argc==4) Save(argv[3],PosadkaDebt::Ident(5));
    if (argc>=3)
    {
        Save(argv[1],Garage);
        Save(argv[2],Station);
    }
}
