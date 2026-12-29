// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic Tests/SecondStrike.cpp -o Saved/SecondStrike
// Два очага в материале шины. Звук проверяем на выходе Mix, без доступа к очереди.
#include "../Source/Posadka35/PosadkaTyreSound.h"
#include <cstdio>
#include <stdexcept>

namespace
{
using PosadkaTyres::Damage;
using PosadkaTyres::Failure;
using PosadkaSound::TyreNoise;
constexpr double Pi=std::numbers::pi,Degree=Pi/180.,Dt=1./120.;
constexpr int N=TyreNoise::Samples;
using Audio=std::array<std::int16_t,N>;
static_assert(N==400 && TyreNoise::Rate==48000);

void Check(bool Ok,const char* Message)
{
    if (!Ok) throw std::runtime_error(Message);
}

bool Hit(Damage& T,double Angle,double Speed=14.,Failure Why=Failure::Sidewall,int I=1)
{
    return T.Strike(I,Why,Speed,300.,.09,Angle);
}

void Separation()
{
    for (double Direction:{-1.,1.})
    for (double Gap:{74.999,75.,75.001})
    {
        Damage T;
        const auto& C=T.Carcass[1];
        const double A=Direction*(Pi-.002),B=A+Direction*Gap*Degree;
        Check(Hit(T,A) && C.Tear==1.,"full first tear");
        T.Crush(1,.15,.09,B);
        Check(!C.SecondTear && !Hit(T,B,1.) && !C.SecondTear,"static crush or weak impact");
        const bool Split=Gap>=75.;
        Check(Hit(T,B+Direction*4.*Pi)==Split && (C.SecondTear>0.)==Split,"75 degree limit");
        Check(!Hit(T,B) && C.Angle==A && C.Tear==1. && T.Mask==2,"duplicate or moved first tear");
        if (Split) Check(std::abs(C.SecondAngle-std::remainder(B,2.*Pi))<1.e-12,"unwrapped second site");
    }
}

void Repeat()
{
    Damage T;
    T.SetRim(0,2);
    const auto& C=T.Carcass[1];
    constexpr double A=Pi-.5*Degree;
    Check(Hit(T,0.) && !Hit(T,-.1),"full initial strike");
    auto Bare=T;
    Bare.Belt[1].Wear=1.;
    Bare.Air[1]=0.;
    Check(Bare.Bare(1) && !Hit(Bare,A,14.,Failure::BottomOut) && !Bare.Carcass[1].SecondTear,"bare rim");
    Check(Hit(T,A,7.3,Failure::BottomOut) && C.SecondTear>.60 && C.SecondTear<1.,"partial second tear");
    const double Amount=C.SecondTear;
    Check(!Hit(T,-Pi*.5) && C.SecondTear==Amount && C.SecondAngle==A,"third site replaced second");
    Check(!Hit(T,A,7.3,Failure::BottomOut) && !Hit(T,-A,2.) && C.SecondTear==Amount,"duplicate grew");
    Check(Hit(T,-A) && C.SecondTear==1. && C.SecondAngle==A && C.SecondCause==Failure::BottomOut &&
          C.Angle==0. && C.Tear==1. && C.Cause==Failure::Sidewall,"growth across seam");
    Check(!Hit(T,-Pi*.5) && !Hit(T,A) && T.Mask==2,"saturated sectors");
    T.Restore();
    Check(!T.NeedsStep() && !T.Damaged() && C.SecondTear==0. && C.SecondAngle==0. &&
          C.SecondCause==Failure::None && Hit(T,A) && C.Angle==A && !C.SecondTear,"stale second site");
}

int Empty(Damage T)
{
    for (int Tick=1;Tick<=120;++Tick)
    {
        const double Old=T.Air[1];
        T.Leak(Dt,0.);
        Check(T.Air[1]>=0. && T.Air[1]<Old && T.Air[0]==1. && T.Air[2]==1. && T.Air[3]==1.,"leak");
        if (!T.Air[1]) return Tick;
    }
    throw std::runtime_error("pressure never drained");
}

void Pressure()
{
    Damage One;
    One.SetRim(0,2);
    Check(Hit(One,0.,5.) && One.Carcass[1].Tear<1.,"partial initial strike");
    One.Leak(Dt,0.);
    Damage Two=One;
    Check(Hit(Two,Pi) && Two.Carcass[1].Tear==One.Carcass[1].Tear &&
          Two.Air==One.Air && Two.Collapse(1)==One.Collapse(1) &&
          Two.RestCollapse(1)>One.RestCollapse(1),"instant jump or widest tear ignored");
    Damage Wide;
    Wide.SetRim(0,2);
    Check(Hit(Wide,Pi),"single large cut");
    Wide.Air=One.Air;
    Check(Wide.RestCollapse(1)==Two.RestCollapse(1),"support summed both apertures");
    const int Small=Empty(One),Large=Empty(Wide),Both=Empty(Two);
    Check(Both<Large && Large<Small,"independent leaks");
    std::printf("remaining pressure ticks: partial %d full %d both %d\n",Small,Large,Both);
}

Audio Frame(TyreNoise& Sound,const Damage& T,double Spin=0.,bool Touch=true)
{
    const double Angle[4]={Spin,Spin,Spin,Spin};
    const bool Ground[4]={Touch,Touch,Touch,Touch};
    Sound.Step(T,Angle,Ground,.28);
    Audio Out{};
    Sound.Mix(Out.data(),N);
    return Out;
}

void Burst()
{
    Damage Pair,Single;
    TyreNoise Test,Control;
    Check(Hit(Pair,0.),"burst setup");
    Test.Reset(Pair);
    Control.Reset(Single);
    Check(Hit(Pair,Pi,7.3,Failure::BottomOut) && Hit(Single,Pi,7.3,Failure::BottomOut),"burst strike");
    const auto Second=Frame(Test,Pair);
    Check(Second!=Audio{} && Second==Frame(Control,Single),"second burst missing or doubled");
    // Сравниваем с хвостом одиночного удара. На следующем шаге тишины ещё нет.
    Check(!Hit(Pair,Pi,7.3,Failure::BottomOut) && Frame(Test,Pair)==Frame(Control,Single),"burst replayed");
    Test.Reset(Pair);
    Check(Frame(Test,Pair)==Audio{},"burst on car selection");
}

Audio Roll(const Damage& T,double From,double To,bool Touch=true)
{
    TyreNoise Sound;
    Sound.Reset(T);
    Check(Frame(Sound,T,From)==Audio{},"unexpected initial tap");
    return Frame(Sound,T,To,Touch);
}

int FirstDifference(const Audio& A,const Audio& B)
{
    return int(std::mismatch(A.begin(),A.end(),B.begin()).first-A.begin());
}

void Seam()
{
    Damage T;
    Check(Hit(T,0.) && Hit(T,.5*Pi),"seam setup");
    T.Air[1]=0.;
    for (int Sign:{-1,1})
    {
        // Второй разрыв попадает вниз при фазе π. Берём середину аудиосэмпла.
        const int At=Sign>0 ? 100 : 300;
        const double Start=Pi-Sign*.25*(At+.5)/N;
        const double A=std::remainder(Start,2.*Pi),B=std::remainder(Start+Sign*.25,2.*Pi);
        Check(FirstDifference(Roll(T,A,B),{})==At && Roll(T,A,B,false)==Audio{},"second tap at seam");
        Check(FirstDifference(Roll(T,A,Pi),{})==N-1 && Roll(T,Pi,B)==Audio{},"tap at step boundary");
    }
}

void Eight()
{
    // За один шаг через пятно проходят обе прорези каждого колеса. Исключаем
    // по одному участку и ищем первое отличие PCM на фоне семи других.
    constexpr double Sweep=2.5;
    const auto Play=[](int Omit)
    {
        Damage T;
        for (int J=0;J<8;++J)
        {
            if (J==Omit) continue;
            const double Angle=(20.5+32.*(J%4)+240.*(J/4))*Sweep/N-.5*Pi;
            Check(Hit(T,Angle,14.,Failure::Sidewall,J%4),"eight tap setup");
        }
        T.Air.fill(0.);
        return Roll(T,0.,Sweep);
    };
    const auto All=Play(-1);
    for (int J=0;J<8;++J)
        Check(FirstDifference(All,Play(J))==20+32*(J%4)+240*(J/4),"missing or mistimed tap");
}
}

int main()
try
{
    Separation();
    Repeat();
    Pressure();
    Burst();
    Seam();
    Eight();
    std::puts("SecondStrike OK: 75 degrees, repair, burst, both spin directions, 8 taps in 400 samples");
    return 0;
}
catch (const std::exception& E)
{
    std::fprintf(stderr,"SecondStrike: %s\n",E.what());
    return 1;
}
