// №93. Запуск из unreal/ — ./SummitSound > summit-sound.csv
// Сверка опорных кадров, длины и запаса громкости без устройства UE.
#include "../Source/Posadka35/PosadkaSummitSound.h"
#include "../Source/Posadka35/PosadkaSummitRun.h"
#include "../Source/Posadka35/PosadkaSummitWalk.h"
#include <cassert>
#include <complex>
#include <cstdio>
#include <limits>

namespace
{
namespace F=PosadkaSummit::Foley;
using P=PosadkaSummit::Phase;
using Audio=std::vector<int16_t>;
constexpr int Rate=48000,Ms=48;
static_assert(PosadkaCafe::WindowSound::Rate==Rate);
static_assert(PosadkaRotor::Foley::RevHz==5.2 && PosadkaRotor::Foley::Blades==3.);

int Peak(const Audio& A,int Begin,int End)
{
    int Max=0;
    for (int I=Begin*2*Ms;I<End*2*Ms;++I) Max=std::max(Max,std::abs(int(A.at(I))));
    return Max;
}

double Rms(const Audio& A,int Begin,int End,int Ch)
{
    double Sum=0.;
    for (int I=Begin*Ms;I<End*Ms;++I)
    {
        const double V=A.at(2*I+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(Ms*(End-Begin)));
}

// Амплитуда третьей гармоники лопастей в пяти секундах очередей ожидания.
double Tone(const Audio& A,double Frequency)
{
    std::complex<double> Sum{};
    for (int I=Rate/2;I<Rate*11/2;++I)
    {
        const double Angle=PosadkaCafe::WindowSound::Tau*I*Frequency/Rate;
        Sum+=double(A[2*I])*std::complex<double>(std::cos(Angle),-std::sin(Angle));
    }
    return std::abs(Sum)*2./(Rate*5.);
}

void Report(int Id,const char* Event,const Audio& A,int Begin,int End)
{
    const int High=Peak(A,Begin,End);
    // Даже до приглушения оставляем место для нормализованного дубля в 72%.
    const int Spare=32767-High-32768*72/100;
    assert(Spare>0 && High>100);
    std::printf("%d,%s,%d,%d,%d,%.3f,%.3f,%d\n",Id,Event,Begin,End,High,
                Rms(A,Begin,End,0),Rms(A,Begin,End,1),Spare);
}

void Verify(int Id,P Phase)
{
    const auto A=F::Sound(Id);
    assert(A==F::Sound(Id));
    PosadkaSummit::Take V;
    V.Now=Phase;V.CodeUsed=Id==8;
    const int End=int(1000.*V.Duration());
    assert(V.Cue()==Id && End==F::SpanMs(Id) && int(A.size())==End*Ms*2);
    for (int Hz:{30,60,120})
        assert(End*Hz%1000==0 && End*Hz/1000*(Rate/Hz)==int(A.size()/2));
    Report(Id,"track",A,0,End);
    int Diff=0;
    for (int I=0;I<End*Ms;++I) Diff+=A[2*I]!=A[2*I+1];
    assert(Diff>End*Ms*.95);
    if (V.Loop())
    {
        // Переход к первому отсчёту продолжает наклон конца без ступени.
        for (int Ch:{0,1})
        {
            const size_t I=A.size()-2+Ch;
            assert(std::abs(A[Ch]-2*A[I]+A[I-2])<=2);
            assert(Rms(A,0,15,Ch)>35. && Rms(A,End-15,End,Ch)>35.);
        }
        if (Id==2)
        {
            assert(Tone(A,46.8)>130. && Tone(A,56.16)>88.);
            assert(Rms(A,2100,3500,0)>1.16*Rms(A,2100,3500,1));
        }
        else assert(Tone(A,46.8*.57)>22. && Tone(A,46.8)<12.);
        return;
    }
    assert(!Peak(A,0,1) && !Peak(A,End-1,End));
    if (Id==1)
    {
        for (int Ch:{0,1})
        {
            const auto Interior=Rms(A,3160,5840,Ch);
            assert(Interior>140. && Interior*1.6<Rms(A,1100,2850,Ch));
            assert(Interior*1.9<Rms(A,6200,8850,Ch));
        }
        Report(Id,"cabin",A,3000,6000);
        return;
    }
    // События относительно чистого фона, независимо от уровня винта и ветра.
    const auto Bed=F::Detail::Airfield(Id);
    Audio Fx(A.size());
    for (size_t I=0;I<Fx.size();++I) Fx[I]=int16_t(A[I]-Bed[I]);
    if (Id==3)
    {
        assert(F::SkidMs==4500 && !Peak(Fx,0,4500));
        assert(Peak(Fx,4500,4503)>3500 && Peak(Fx,4557,4560)>3500);
        assert(Rms(Fx,4500,4540,0)>Rms(Fx,4500,4540,1));
        assert(Rms(Fx,4557,4597,0)<Rms(Fx,4557,4597,1));
        Report(Id,"skids",Fx,4500,5000);
        Report(Id,"belt",Fx,5221,5870);
    }
    if (Id==4)
    {
        assert(!Peak(Fx,0,253) && Peak(Fx,253,270)>1600);
        assert(Rms(A,700,1650,0)>1.3*Rms(A,2300,2950,0));
        Report(Id,"buckle",Fx,253,701);
    }
    if (Id==5)
    {
        assert(!Peak(Fx,0,250));
        for (int Who:{0,1})
        {
            const int Count=PosadkaSummit::Walk::Detail::Steps(6.,Who!=0).Count;
            assert(Count==(Who ? 16:15));
            for (int I=0;I<=Count;++I)
            {
                const int At=int(std::lround((Who ? 400.:250.)+5400.*I/Count));
                assert(std::abs(PosadkaSummit::Walk::Detail::Steps(At*.001,Who!=0).N-I)<.002);
                assert(Rms(Fx,At,At+50,Who)>540.);
                Report(Id,Who ? "utug":"tsarev",Fx,At,At+50);
            }
        }
    }
    if (Id==6 || Id==8)
    {
        static_assert(F::FirstMs==320 && F::SecondMs==940);
        assert(!Peak(Fx,0,Id==8 ? 940:320));
        if (Id==6)
        {
            for (int At:{320,940})
            {
                assert(PosadkaSummit::Walk::Detail::Hit(At*.001)>.99f);
                assert(Peak(Fx,At,At+5)>4100 && Rms(Fx,At,At+45,0)>Rms(Fx,At,At+45,1));
                Report(Id,"knock",Fx,At,At+90);
            }
        }
        else
        {
            const auto Pair=F::Sound(6);
            assert(std::equal(A.begin()+1300*96,A.end(),Pair.begin()+1300*96));
            assert(Rms(Fx,950,1035,1)>1.3*Rms(Fx,950,1035,0));
            Report(Id,"code",Fx,940,1084);
        }
        assert(!Peak(Fx,1300,1580) && Peak(Fx,1580,1585)>2200);
        assert(Peak(Fx,1800,1805)>580 && Peak(Fx,2700,2710)>2700);
        assert(Rms(Fx,2040,2440,0)>240.);
        Report(Id,"latch",Fx,1580,1799);
        Report(Id,"slide",Fx,1800,2700);
        Report(Id,"stop",Fx,2700,2999);
    }
}
}

int main()
{
    for (int Id:{std::numeric_limits<int>::min(),-1,0,9,std::numeric_limits<int>::max()})
        assert(F::Sound(Id).empty() && F::SpanMs(Id)==0);
    std::puts("cue,event,begin_ms,end_ms,peak_pcm,rms_l,rms_r,spare_pcm");
    Verify(1,P::Approach);Verify(2,P::Hold);Verify(3,P::Land);Verify(4,P::Abort);
    Verify(5,P::Cross);Verify(6,P::Unlock);Verify(7,P::Relay);Verify(8,P::Unlock);
}
