// №93. ShoreSound [каталог для shore0.raw и shore1.raw] > shore-sound.csv
// Проверяем отдельно очереди UE и стык в двух дорожках PCM16 LR 48 кГц.
#include "../Source/Posadka35/PosadkaShoreSound.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>

namespace
{
namespace F=PosadkaShore::Foley;
using Audio=std::vector<int16_t>;
constexpr int Ms=48,Block=3000,End=6000;
static_assert(PosadkaCafe::WindowSound::Rate==48000);
static_assert(F::GripMs==1160 && F::FirstMs==3360 && F::SecondMs==3870 && F::CutMs==4340);

int Peak(const Audio& A,int Start,int Stop)
{
    int Max=0;
    for (int I=Start*2*Ms;I<Stop*2*Ms;++I) Max=std::max(Max,std::abs(int(A.at(I))));
    return Max;
}

double Rms(const Audio& A,int Start,int Stop,int Ch)
{
    double Sum=0.;
    for (int I=Start*Ms;I<Stop*Ms;++I)
    {
        const double V=A.at(I*2+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/((Stop-Start)*Ms));
}

Audio Part(int Id)
{
    auto A=F::Sound(Id);
    assert(F::SpanMs(Id)==Block && A.size()==2*Ms*Block && A==F::Sound(Id));
    assert(!Peak(A,0,4) && !Peak(A,Block-4,Block));
    for (int Hz:{30,60,120}) assert(Block*Hz/1000*(48000/Hz)==int(A.size()/2));
    return A;
}

Audio Mix(bool Tap,const char* Folder)
{
    auto A=Part(38);
    const auto B=Part(Tap ? 40:39);
    A.insert(A.end(),B.begin(),B.end());
    assert(A.size()==End*2*Ms);
    int Stereo=0;
    for (int I=0;I<End*Ms;++I) Stereo+=A[2*I]!=A[2*I+1];
    const int Max=Peak(A,0,End);
    assert(Max>3600 && Max<14500 && Stereo>.97*End*Ms);
    assert(Peak(A,1160,1170)>2700);
    assert(Peak(A,60,220)>1.55*Peak(A,2140,2300));
    for (int At:{3360,3870}) assert((Peak(A,At,At+10)>5000)==Tap);
    for (int Ch:{0,1}) assert(Rms(A,4600,5100,Ch)>1.25*Rms(A,3140,3300,Ch));
    if (Folder)
    {
        const auto File=std::filesystem::path(Folder)/(Tap ? "shore1.raw":"shore0.raw");
        std::ofstream Out(File,std::ios::binary);
        Out.write(reinterpret_cast<const char*>(A.data()),std::streamsize(A.size()*sizeof(A[0])));
        Out.close();
        assert(Out.good());
    }
    std::printf("38,%d,%d,%zu,%d,%d,%d,%d,%d,%.3f,%.3f,%d\n",Tap ? 40:39,End,A.size()/2,
        Peak(A,1160,1170),Peak(A,3360,3370),Peak(A,3870,3880),Max,32767-Max,
        Rms(A,0,End,0),Rms(A,0,End,1),Stereo);
    return A;
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==1 || Argc==2);
    const char* Folder=Argc==2 ? Argv[1]:nullptr;
    if (Folder) std::filesystem::create_directories(Folder);
    for (int Id:{std::numeric_limits<int>::min(),-1,0,37,41,std::numeric_limits<int>::max()})
        assert(!F::SpanMs(Id) && F::Sound(Id).empty());
    std::puts("cue1,cue2,ms,frames,grip_pcm,knock1_pcm,knock2_pcm,peak_pcm,spare_pcm,rms_l,rms_r,stereo_frames");
    const auto Quiet=Mix(false,Folder);
    auto Delta=Mix(true,Folder);
    for (std::size_t I=0;I<Delta.size();++I) Delta[I]-=Quiet[I];
    // На дорожке разности только два стука и их отражения. На плане
    // Царёва остатка сигнала с дальнего берега нет ни в одном канале.
    assert(!Peak(Delta,0,3360) && !Peak(Delta,3810,3870) && !Peak(Delta,4340,End));
    for (int At:{3360,3870})
    {
        assert(Peak(Delta,At,At+2)>5000 && Peak(Delta,At+309,At+320)>270);
        assert(Rms(Delta,At,At+26,0)==Rms(Delta,At,At+26,1));
    }
}
