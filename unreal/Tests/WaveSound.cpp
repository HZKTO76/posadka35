// №93. WaveSound [каталог для wave27.raw … wave30.raw] > wave-sound.csv
// Проверяем отсчёты стерео PCM16 LR, 48 кГц. Без движка и звуковой карты.
#include "../Source/Posadka35/PosadkaWaveSound.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>

namespace
{
namespace F=PosadkaWave::Foley;
using Audio=std::vector<int16_t>;
constexpr int Rate=48000,Ms=Rate/1000,End=12000;
static_assert(PosadkaCafe::WindowSound::Rate==Rate);
static_assert(F::MarkMs==1650 && F::FirstMs==4900 && F::SecondMs==5660);
static_assert(F::EntryMs==5760 && F::FriendMs==6530);

int Peak(const Audio& A,int Begin,int Stop)
{
    int Max=0;
    for (int I=2*Ms*Begin;I<2*Ms*Stop;++I) Max=std::max(Max,std::abs(int(A.at(I))));
    return Max;
}

double Rms(const Audio& A,int Begin,int Stop,int Ch)
{
    double Sum=0.;
    for (int I=Ms*Begin;I<Ms*Stop;++I)
    {
        const double V=A.at(2*I+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/((Stop-Begin)*Ms));
}

// Разность с той же дорожкой без движения пиджака. Проверяем сам микс,
// иначе эхо первого выстрела может подменить шорох в тесте по пику.
void Jacket(const Audio& A)
{
    auto Diff=F::Detail::Bridge(27);
    F::Detail::Signal(Diff);
    F::Detail::Rush(Diff);
    for (std::size_t I=0;I<A.size();++I)
    {
        const int D=int(A[I])-Diff[I];
        assert(std::abs(D)<1800);
        Diff[I]=int16_t(D);
    }
    assert(!Peak(Diff,0,5080) && !Peak(Diff,5520,6730) && !Peak(Diff,7500,End));
    // Левая сторона громче, затем рука идёт к центру. Перекат остаётся слева.
    const auto Pan=[&](int From,int Until){return Rms(Diff,From,Until,0)/Rms(Diff,From,Until,1);};
    assert(Rms(Diff,5140,5200,0)>100. && Pan(5140,5200)>1.3);
    assert(Rms(Diff,5310,5390,1)>100. && Pan(5310,5390)<1.15);
    assert(Rms(Diff,6910,7030,0)>135. && Pan(6910,7030)>1.3);
    assert(Rms(Diff,7160,7240,0)>50. && Rms(Diff,7360,7430,0)<25.);
}

void Charge(const Audio& A)
{
    for (int I=0;I<8;++I)
    {
        const int Right=2560+320*I,Left=3190+330*I;
        assert(Peak(A,Right,Right+55)>1800 && Peak(A,Left,Left+55)>1800);
    }
    for (int At:{4900,5660})
    {
        assert(Peak(A,At-6,At)<2500 && Peak(A,At,At+1)>15000);
        assert(Rms(A,At,At+8,0)>1.14*Rms(A,At,At+8,1));
    }
    // Первая посадка правее, вторая левее. Пауза и возврат дороги.
    assert(Peak(A,5700,5710)>3600 && Peak(A,5920,5930)>4600);
    assert(Peak(A,6540,6550)>3600 && Peak(A,6650,6660)>4600);
    assert(Rms(A,5920,5930,1)>1.2*Rms(A,5920,5930,0));
    assert(Rms(A,6650,6660,0)>1.2*Rms(A,6650,6660,1));
    for (int Ch:{0,1}) assert(Rms(A,10700,11200,Ch)>1.9*Rms(A,7500,7700,Ch));
}

void Dive(int Id,const Audio& A)
{
    for (int At:{3570,4340}) assert(Peak(A,At,At+9)>3400);
    for (int At:{5760,6530})
    {
        const int Near=At==5760 ? 1:0;
        assert(Peak(A,At-8,At)<1600 && Peak(A,At,At+5)>4400);
        assert(Rms(A,At,At+55,Near)>1.21*Rms(A,At,At+55,1-Near));
    }
    // Всплытие и три гребка слышны только в двух живых исходах.
    // Последние два лежат уже за десятисекундной границей общего Place.
    for (int At:{7300,8100,9540,10430,11320})
        assert((Peak(A,At,At+55)>3200)==(Id!=28));
    assert((Peak(A,8740,8795)>2500)==(Id==29));
    assert((Peak(A,9360,9415)>2500)==(Id==30));
    for (int Ch:{0,1})
    {
        const double Last=Rms(A,11320,11375,Ch);
        assert(Id==28 ? Last<110.:Last>700.);
    }
}

void Verify(int Id,const Audio& A,const char* Folder)
{
    assert(A==F::Sound(Id) && F::SpanMs(Id)==End && A.size()==2*Ms*End);
    for (int Hz:{30,60,120}) assert(End*Hz/1000*(Rate/Hz)==int(A.size()/2));
    int Stereo=0;
    for (int I=0;I<End*Ms;++I) Stereo+=A[2*I]!=A[2*I+1];
    const int Max=Peak(A,0,End);
    assert(Max>9000 && Max<20500 && Stereo>.97*End*Ms);
    assert(!Peak(A,0,4) && !Peak(A,End-4,End));
    assert(Peak(A,884,892)>4100 && Peak(A,1000,1009)>2550);
    // Единственный акцент в окне E начинается в 1650 мс, слева у патруля.
    assert(Peak(A,1320,1650)<2000 && Peak(A,1650,1651)>3900 && Peak(A,1700,1980)<2800);
    assert(Rms(A,1650,1659,0)>1.26*Rms(A,1650,1659,1));
    std::vector<int> Shots;
    for (int I=0;I<End;++I)
        if (Peak(A,I,I+1)>12000 && (Shots.empty() || I-Shots.back()>5)) Shots.push_back(I);
    if (Id==27)
    {
        assert(Shots.size()==2 && Shots[0]==4900 && Shots[1]==5660);
        Charge(A);
        Jacket(A);
    }
    else {assert(Shots.empty());Dive(Id,A);}
    if (Folder)
    {
        const auto Path=std::filesystem::path(Folder)/("wave"+std::to_string(Id)+".raw");
        std::ofstream Out(Path,std::ios::binary);
        Out.write(reinterpret_cast<const char*>(A.data()),std::streamsize(A.size()*sizeof(A[0])));
        Out.close();
        assert(Out.good());
    }
    std::printf("%d,%d,%zu,%d,%zu,%d,%d,%d,%.3f,%.3f,%d\n",Id,End,A.size()/2,
        Peak(A,1650,1660),Shots.size(),Peak(A,11320,11375),Max,32767-Max,
        Rms(A,0,End,0),Rms(A,0,End,1),Stereo);
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==1 || Argc==2);
    const char* Folder=Argc==2 ? Argv[1]:nullptr;
    if (Folder) std::filesystem::create_directories(Folder);
    for (int Id:{std::numeric_limits<int>::min(),-1,0,26,31,std::numeric_limits<int>::max()})
        assert(!F::SpanMs(Id) && F::Sound(Id).empty());
    std::puts("cue,ms,frames,relay_pcm,shots,stroke3_window_pcm,peak_pcm,spare_pcm,rms_l,rms_r,stereo_frames");
    Audio Previous;
    for (int Id=27;Id<=30;++Id)
    {
        auto A=F::Sound(Id);
        Verify(Id,A,Folder);
        if (Id!=27)
        {
            const int SameUntil=Id==28 ? 2000:Id==29 ? 7180:8740;
            assert(std::equal(A.begin(),A.begin()+SameUntil*Ms*2,Previous.begin()) && A!=Previous);
        }
        Previous.swap(A);
    }
}
