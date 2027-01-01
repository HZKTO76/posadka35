// №93. ApartSound [каталог для apart31.raw … apart36.raw] > apart-sound.csv
// Стерео PCM16 LR, 48 кГц. Проверка по звуковым отсчётам без UE и аудиокарты.
#include "../Source/Posadka35/PosadkaApartSound.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>

namespace
{
namespace F=PosadkaApart::Foley;
using Audio=std::vector<int16_t>;
constexpr int Rate=48000,Ms=Rate/1000,End=9000;
static_assert(PosadkaCafe::WindowSound::Rate==Rate);
static_assert(F::ShotMs==4900 && F::KneeMs==5700 && F::ShoulderMs==5920);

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

void Footsteps(const Audio& A,int Start,int Step,int Count,int Ear)
{
    for (int I=0;I<Count;++I)
    {
        const int At=Start+I*Step;
        assert(Peak(A,At,At+55)>510);
        assert(Rms(A,At,At+50,Ear)>1.07*Rms(A,At,At+50,1-Ear));
    }
}

void Cover(int Id,const Audio& A)
{
    Footsteps(A,2560,320,8,1);
    assert(Peak(A,4894,4900)<2500 && Peak(A,4900,4901)>15000);
    const int Ear=Id==32 ? 1:0;
    assert(Rms(A,4900,4908,Ear)>1.14*Rms(A,4900,4908,1-Ear));
    for (int At:{5700,5920})
    {
        assert(Peak(A,At,At+12)>3200);
        assert(Rms(A,At,At+12,1)>1.2*Rms(A,At,At+12,0));
    }
    // У второго шага разворота ещё слышно падение Царёва справа.
    assert(Peak(A,5620,5670)>800 && Peak(A,5980,6030)>800);
    Footsteps(A,6340,360,8,0);
}

void Verify(int Id,const Audio& A,const Audio& Opening,const char* Folder)
{
    assert(A==F::Sound(Id) && F::SpanMs(Id)==End && A.size()==2*Ms*End);
    for (int Hz:{30,60,120}) assert(End*Hz/1000*(Rate/Hz)==int(A.size()/2));
    int Stereo=0;
    for (int I=0;I<End*Ms;++I) Stereo+=A[2*I]!=A[2*I+1];
    const int Max=Peak(A,0,End);
    assert(Max>4100 && Max<20500 && Stereo>.97*End*Ms);
    assert(!Peak(A,0,4) && !Peak(A,End-4,End));
    assert(std::equal(A.begin(),A.begin()+1140*Ms*2,Opening.begin()));
    assert(Peak(A,884,892)>4100 && Peak(A,1000,1009)>2550 && Peak(A,1620,1675)>1800);
    std::vector<int> Shots;
    for (int I=0;I<End;++I)
        if (Peak(A,I,I+1)>12000 && (Shots.empty() || I-Shots.back()>5)) Shots.push_back(I);
    if (Id==32 || Id==35)
    {
        assert(Shots.size()==1 && Shots[0]==4900);
        Cover(Id,A);
    }
    else assert(Shots.empty());
    if (Folder)
    {
        const auto Path=std::filesystem::path(Folder)/("apart"+std::to_string(Id)+".raw");
        std::ofstream Out(Path,std::ios::binary);
        Out.write(reinterpret_cast<const char*>(A.data()),std::streamsize(A.size()*sizeof(A[0])));
        Out.close();
        assert(Out.good());
    }
    std::printf("%d,%d,%zu,%d,%zu,%d,%d,%d,%.3f,%.3f,%d\n",Id,End,A.size()/2,
        Peak(A,884,892),Shots.size(),Peak(A,8760,8960),Max,32767-Max,
        Rms(A,0,End,0),Rms(A,0,End,1),Stereo);
}

void Site(int Base,const Audio& Intro,const char* Folder)
{
    const auto Alone=F::Sound(Base);
    Verify(Base,Alone,Intro,Folder);
    Footsteps(Alone,2710,470,14,1);
    Verify(Base+1,F::Sound(Base+1),Intro,Folder);
    auto Both=F::Sound(Base+2);
    Verify(Base+2,Both,Intro,Folder);
    // В разности остаётся только Утюг. Проверяем даже последний
    // шаг в 8,90 с и более тихий разворот перед уходом.
    for (std::size_t I=0;I<Both.size();++I) Both[I]-=Alone[I];
    assert(!Peak(Both,0,3530));
    Footsteps(Both,4040,540,10,0);
    for (int At:{4040,4580,5120}) assert(Peak(Both,At,At+55)<Peak(Both,5660,5715));
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==1 || Argc==2);
    const char* Folder=Argc==2 ? Argv[1]:nullptr;
    if (Folder) std::filesystem::create_directories(Folder);
    for (int Id:{std::numeric_limits<int>::min(),-1,0,30,37,std::numeric_limits<int>::max()})
        assert(!F::SpanMs(Id) && F::Sound(Id).empty());
    std::puts("cue,ms,frames,disc_pcm,shots,last_step_pcm,peak_pcm,spare_pcm,rms_l,rms_r,stereo_frames");
    Site(31,PosadkaStairs::Foley::Sound(24),Folder);
    Site(34,PosadkaWave::Foley::Sound(27),Folder);
}
