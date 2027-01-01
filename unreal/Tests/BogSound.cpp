// №93. BogSound [каталог для bog41.raw … bog44.raw] > bog-sound.csv
// Сверяем исходную запись, 96 пиков монитора и стереовыход PCM16 LR 48 кГц.
#include "../Source/Posadka35/PosadkaBogSound.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>

namespace
{
namespace F=PosadkaBog::Foley;
using F::Pcm;
constexpr int Rate=48000,Ms=Rate/1000,End=6000;
static_assert(PosadkaCafe::WindowSound::Rate==Rate);
static_assert(F::StartMs==500 && F::SaveMs==4800 && F::RomaMs==5100 && F::CaseMs==5500);

int Peak(const Pcm& A,int Start,int Stop)
{
    int Max=0;
    for (int I=Start*2*Ms;I<Stop*2*Ms;++I) Max=std::max(Max,std::abs(int(A.at(I))));
    return Max;
}

double Rms(const Pcm& A,int Start,int Stop,int Ch)
{
    double Sum=0.;
    for (int I=Start*Ms;I<Stop*Ms;++I)
    {
        const double V=A.at(I*2+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/((Stop-Start)*Ms));
}

void Display()
{
    const auto Source=PosadkaStairs::Foley::Sound(24);
    const auto& Raw=F::Detail::Excerpt();
    assert(Raw.size()==2*4300*Ms && std::equal(Raw.begin(),Raw.end(),Source.begin()+2*3000*Ms));
    const auto& Bars=F::Peaks();
    assert(Bars.size()==96 && &F::Peaks()==&Bars);
    const int Max=Peak(Source,3000,7300);
    const int Base=3000*Ms;
    for (int K=0;K<96;++K)
    {
        int High=0;
        for (int I=Base+K*2150;I<Base+(K+1)*2150;++I)
            High=std::max({High,std::abs(int(Source.at(2*I))),std::abs(int(Source.at(2*I+1)))});
        assert(std::abs(Bars[K]-float(High)/float(Max))<1.e-6f);
    }
    assert(Bars[35]>.79f && Bars[71]>.79f);
}

void Compare(int Id,const Pcm& A,const Pcm& Previous)
{
    auto Delta=A;
    for (std::size_t I=0;I<A.size();++I) Delta[I]-=Previous[I];
    if (Id==42)
    {
        assert(!Peak(Delta,0,500) && !Peak(Delta,5000,End));
        assert(Peak(Delta,500,505)>1800 && Peak(Delta,4800,4805)>2000);
        for (int At:{2100,3700})
        {
            assert(Peak(Delta,At-8,At)<1100 && Peak(Delta,At,At+2)>4700);
            for (int Ch:{0,1}) assert(Rms(Delta,At,At+8,Ch)>850.);
        }
    }
    else
    {
        const int At=Id==43 ? 5100:5500,Near=Id==43 ? 0:1;
        assert(!Peak(Delta,0,At) && !Peak(Delta,At+260,End));
        assert(Peak(Delta,At,At+6)>2800);
        assert(Rms(Delta,At,At+77,Near)>1.12*Rms(Delta,At,At+77,1-Near));
    }
}

void Verify(int Id,const Pcm& A,const char* Folder)
{
    assert(A==F::Sound(Id) && F::SpanMs(Id)==End && A.size()==2*Ms*End);
    for (int Hz:{30,60,120}) assert(End*Hz/1000*(Rate/Hz)==int(A.size()/2));
    int Stereo=0;
    for (int I=0;I<End*Ms;++I) Stereo+=A[2*I]!=A[2*I+1];
    const int Max=Peak(A,0,End);
    assert(Max<19500 && Stereo>.97*End*Ms);
    assert(!Peak(A,0,4) && !Peak(A,End-4,End));
    if (Id==41)
    {
        assert(Max<2200);
        for (int I=276;I<End;I+=1000) assert(Peak(A,I,I+6)>920);
        for (int Ch:{0,1}) assert(Rms(A,0,End,Ch)>65. && Rms(A,0,End,Ch)<250.);
    }
    else
    {
        assert(Peak(A,2100,2104)>4700 && Peak(A,3700,3704)>4700);
        assert((Peak(A,5100,5110)>2500)==(Id>=43));
        assert((Peak(A,5500,5510)>2500)==(Id==44));
    }
    if (Folder)
    {
        const auto Path=std::filesystem::path(Folder)/("bog"+std::to_string(Id)+".raw");
        std::ofstream Out(Path,std::ios::binary);
        Out.write(reinterpret_cast<const char*>(A.data()),std::streamsize(A.size()*sizeof(A[0])));
        Out.close();
        assert(Out.good());
    }
    std::printf("%d,%d,%zu,%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%d\n",Id,End,A.size()/2,
        Peak(A,2100,2104),Peak(A,3700,3704),Peak(A,4800,4805),Peak(A,5100,5110),
        Peak(A,5500,5510),Max,32767-Max,Rms(A,0,End,0),Rms(A,0,End,1),Stereo);
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==1 || Argc==2);
    const char* Folder=Argc==2 ? Argv[1]:nullptr;
    if (Folder) std::filesystem::create_directories(Folder);
    for (int Id:{std::numeric_limits<int>::min(),-1,0,40,45,std::numeric_limits<int>::max()})
        assert(!F::SpanMs(Id) && F::Sound(Id).empty());
    Display();
    std::puts("cue,ms,frames,first_pcm,second_pcm,save_pcm,roma_pcm,case_pcm,peak_pcm,spare_pcm,rms_l,rms_r,stereo_frames");
    Pcm Previous;
    for (int Id=41;Id<=44;++Id)
    {
        auto A=F::Sound(Id);
        if (Id>41) Compare(Id,A,Previous);
        Verify(Id,A,Folder);
        Previous.swap(A);
    }
}
