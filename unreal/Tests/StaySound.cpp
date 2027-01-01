// №93. StaySound [каталог для stay45.raw … stay48.raw] > stay-sound.csv
// Стерео PCM16 LR 48 кГц. Проверяем входы, панораму, частоту гудка и стык.
#include "../Source/Posadka35/PosadkaStaySound.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>

namespace
{
namespace F=PosadkaStay::Foley;
using F::Pcm;
constexpr int Rate=48000,Ms=Rate/1000;
static_assert(PosadkaCafe::WindowSound::Rate==Rate && F::OrderMs==500 && F::TouchMs==900);
static_assert(F::ResultMs==1750 && F::CopyMs==2320 && F::RomaMs==3600);
static_assert(F::MotorMs==4700 && F::HornMs==5200);

int Peak(const Pcm& A,int Begin,int End)
{
    int Max=0;
    for (int I=Begin*Ms*2;I<End*Ms*2;++I) Max=std::max(Max,std::abs(int(A.at(I))));
    return Max;
}

double Rms(const Pcm& A,int Begin,int End,int Ch)
{
    double Sum=0.;
    for (int I=Begin*Ms;I<End*Ms;++I)
    {
        const double V=A.at(2*I+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/((End-Begin)*Ms));
}

// Измеряем основной тон на установившемся участке по левому каналу.
int HornHz(const Pcm& A)
{
    double Max=0.;
    int Best=0;
    for (int Hz=370;Hz<=450;++Hz)
    {
        const double C=2.*std::cos(PosadkaCafe::WindowSound::Tau*Hz/Rate);
        double U=0.,V=0.;
        for (int I=5250*Ms;I<5450*Ms;++I)
        {
            const double Next=A.at(2*I)+C*U-V;
            V=U;U=Next;
        }
        const double Power=U*U+V*V-C*U*V;
        if (Power>Max) {Max=Power;Best=Hz;}
    }
    return Best;
}

void Edge(const Pcm& A,int Span)
{
    assert(!Peak(A,0,4) && !Peak(A,Span-4,Span));
    for (int Ch:{0,1})
    {
        assert(Rms(A,5,12,Ch)<.2*Rms(A,100,141,Ch));
        assert(Rms(A,Span-12,Span-5,Ch)<.2*Rms(A,Span-122,Span-71,Ch));
    }
    for (int Hz:{30,60,120})
    {
        PosadkaPlayout::Tail Tail;
        Tail.Arm(Span*.001);
        int Frames=0;
        double T=0.;
        while (T+1.e-6<Span*.001)
        {
            assert(++Frames<7*Hz);
            T+=Tail.Step(T,1.f/Hz);
        }
        assert(!Tail.End && Frames==((Span+80)*Hz+999)/1000);
    }
}

void Difference(const Pcm& A,const Pcm& Previous,int At)
{
    Pcm Delta=A;
    for (std::size_t I=0;I<A.size();++I) Delta[I]-=Previous[I];
    assert(!Peak(Delta,0,At) && !Peak(Delta,At+278,6000));
    assert(Peak(Delta,At,At+6)>2700);
}

void Verify(int Id,const Pcm& A,const char* Folder)
{
    const bool First=Id==45;
    const int Span=First ? 3000:6000;
    assert(A==F::Sound(Id) && F::SpanMs(Id)==Span && A.size()==std::size_t(2*Ms*Span));
    Edge(A,Span);
    int Stereo=0;
    for (int I=0;I<Span*Ms;++I) Stereo+=A[2*I]!=A[2*I+1];
    const int Max=Peak(A,0,Span);
    assert(Max>3700 && Max<16500 && Stereo>.97*Span*Ms);
    int Hz=0;
    if (First)
    {
        assert(Peak(A,450,500)<900 && Peak(A,500,520)>1250);
        for (int At:{500,879})
        {
            assert(Rms(A,At+25,At+97,1)>980.);
            assert(Rms(A,At+25,At+97,1)>1.045*Rms(A,At+25,At+97,0));
        }
        assert(Peak(A,2276,2284)>820);
    }
    else
    {
        // Последняя секунда часов в первой очереди продолжается через
        // 80 мс резерва. 3000 + 80 + 196 − 2276 = 1000 мс.
        assert(Peak(A,196,204)>820);
        assert(Peak(A,897,900)<1100 && Peak(A,900,905)>3050);
        assert(Peak(A,1750,1758)>2750);
        assert((Peak(A,2320,2328)>2500)==(Id>=47));
        assert((Peak(A,3600,3608)>2500)==(Id==48));
        assert(Rms(A,4630,4790,0)>2.1*Rms(A,4000,4100,0));
        assert(Rms(A,4630,4790,0)>1.24*Rms(A,4630,4790,1));
        assert(Rms(A,5210,5225,0)>1.32*Rms(A,5210,5225,1));
        assert(Rms(A,5240,5450,0)>3.*Rms(A,5100,5190,0));
        Hz=HornHz(A);
        assert(Hz>=408 && Hz<=412);
    }
    if (Folder)
    {
        const auto Path=std::filesystem::path(Folder)/("stay"+std::to_string(Id)+".raw");
        std::ofstream Out(Path,std::ios::binary);
        Out.write(reinterpret_cast<const char*>(A.data()),std::streamsize(A.size()*sizeof(A[0])));
        Out.close();
        assert(Out.good());
    }
    std::printf("%d,%d,%zu,%d,%d,%d,%d,%d,%d,%d,%d,%.3f,%.3f,%d\n",Id,Span,A.size()/2,
        First ? Peak(A,500,795):0,First ? 0:Peak(A,900,905),First ? 0:Peak(A,1750,1758),
        First ? 0:Peak(A,2320,2328),First ? 0:Peak(A,3600,3608),Hz,Max,32767-Max,
        Rms(A,0,Span,0),Rms(A,0,Span,1),Stereo);
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==1 || Argc==2);
    const char* Folder=Argc==2 ? Argv[1]:nullptr;
    if (Folder) std::filesystem::create_directories(Folder);
    for (int Id:{std::numeric_limits<int>::min(),-1,0,44,49,std::numeric_limits<int>::max()})
        assert(!F::SpanMs(Id) && F::Sound(Id).empty());
    std::puts("cue,ms,frames,buzz_pcm,touch_pcm,result_pcm,copy_pcm,roma_pcm,horn_hz,peak_pcm,spare_pcm,rms_l,rms_r,stereo_frames");
    Pcm Previous;
    for (int Id=45;Id<=48;++Id)
    {
        auto A=F::Sound(Id);
        if (Id>46) Difference(A,Previous,Id==47 ? 2320:3600);
        Verify(Id,A,Folder);
        Previous.swap(A);
    }
}
