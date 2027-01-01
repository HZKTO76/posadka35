// №93. LegacySound [legacy52.raw] > legacy-sound.csv
// Стерео PCM16 LR 48 кГц. Проверяем время и характер звука по самому миксу.
#include "../Source/Posadka35/PosadkaLegacySound.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <limits>

namespace
{
namespace F=PosadkaLegacy::Foley;
using F::Pcm;
constexpr int Ms=48,Span=6000;
static_assert(PosadkaCafe::WindowSound::Rate==48000 && F::SpanMs(52)==Span);
static_assert(F::LatchMs==180 && F::UtugMs==301 && F::TsarevMs==311 && F::LiftMs==1640);
static_assert(F::TyresMs==3780 && F::StopMs==4120 && F::FirstMs==4720 && F::SecondMs==5040);

int Peak(const Pcm& A,int Begin,int End)
{
    int Max=0;
    for (int I=Begin*Ms*2;I<End*Ms*2;++I) Max=std::max(Max,std::abs(int(A.at(I))));
    return Max;
}

double Rms(const Pcm& A,int Begin,int End,int Ch,bool Difference=false)
{
    double Sum=0.;
    for (int I=Begin*Ms;I<End*Ms;++I)
    {
        const int N=2*I+Ch;
        const double V=A.at(N)-(Difference && I ? A.at(N-2):0);
        Sum+=V*V;
    }
    return std::sqrt(Sum/((End-Begin)*Ms));
}

void Verify(const Pcm& A)
{
    assert(A.size()==2*Ms*Span && A==F::Sound(52));
    assert(!Peak(A,0,5) && !Peak(A,Span-5,Span));
    int Stereo=0,Step=0;
    for (int I=0;I<Span*Ms;++I)
    {
        Stereo+=A[2*I]!=A[2*I+1];
        if (I) for (int Ch:{0,1}) Step=std::max(Step,std::abs(A[2*I+Ch]-A[2*I+Ch-2]));
    }
    const int Max=Peak(A,0,Span);
    assert(Max>4500 && Max<16000 && Stereo>.97*Span*Ms && Step<8000);
    for (int Ch:{0,1})
    {
        assert(Rms(A,5,12,Ch)<.2*Rms(A,95,155,Ch));
        assert(Rms(A,Span-12,Span-5,Ch)<.2*Rms(A,5400,5610,Ch));
        for (int At=110;At<5680;At+=50) assert(Rms(A,At,At+50,Ch)>25.);
        for (int At=1820;At<3600;At+=100) assert(Rms(A,At,At+100,Ch)>300.);
    }
    for (int At:{180,301,1640,3780,4120,4720,5040})
    {
        assert(Peak(A,At-8,At)<1500 && Peak(A,At,At+9)>2450);
        assert(Rms(A,At,At+16,0)>2.*Rms(A,At-16,At,0));
        assert(Rms(A,At,At+16,1)>2.*Rms(A,At-16,At,1));
    }
    assert(Rms(A,180,199,0)>1.42*Rms(A,180,199,1));
    assert(Rms(A,301,310,1)>1.10*Rms(A,301,310,0));
    assert(Rms(A,311,339,0)>1.05*Rms(A,311,339,1));
    for (int Ch:{0,1})
    {
        double Last=0.;
        for (int K=0;K<5;++K)
        {
            const int At=Ch ? 301+256*K:311+277*K;
            const double V=Rms(A,At,At+10,Ch);
            if (K) assert(V<.90*Last && V>1.4*Rms(A,At-10,At,Ch));
            Last=V;
        }
    }
    // Больше высоких частот на ключах, низких на контакте с бетоном.
    assert(Rms(A,311,355,0,true)>.32*Rms(A,311,355,0));
    assert(Rms(A,3780,3803,1,true)<.19*Rms(A,3780,3803,1));
    assert(Rms(A,3780,3840,0)>2.*Rms(A,3950,4010,0));
    assert(Rms(A,4120,4180,1)>3.*Rms(A,4530,4590,1));
    for (int At:{4720,5040}) assert(Rms(A,At,At+12,1)>1.10*Rms(A,At,At+12,0));
    assert(Rms(A,4817,4845,1)>4.*Rms(A,5137,5165,1));
    assert(Peak(A,5400,6000)<770);

    std::puts("cue,ms,frames,latch_peak,keys_peak,lift_rms_l,lift_rms_r,tyres_peak,stop_peak,first_peak,second_peak,tail_rms_l,tail_rms_r,peak_pcm,spare_pcm,max_step,stereo_frames");
    std::printf("52,%d,%zu,%d,%d,%.2f,%.2f,%d,%d,%d,%d,%.2f,%.2f,%d,%d,%d,%d\n",
        Span,A.size()/2,Peak(A,180,250),Peak(A,301,1590),Rms(A,1820,3570,0),Rms(A,1820,3570,1),
        Peak(A,3780,4120),Peak(A,4120,4500),Peak(A,4720,4735),Peak(A,5040,5055),
        Rms(A,5400,5650,0),Rms(A,5400,5650,1),Max,32767-Max,Step,Stereo);
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==1 || Argc==2);
    for (int Id:{std::numeric_limits<int>::min(),-1,0,51,53,std::numeric_limits<int>::max()})
        assert(!F::SpanMs(Id) && F::Sound(Id).empty());
    const auto Track=F::Sound(52);
    Verify(Track);
    if (Argc==2)
    {
        std::ofstream Out(Argv[1],std::ios::binary);
        Out.write(reinterpret_cast<const char*>(Track.data()),std::streamsize(Track.size()*sizeof(Track[0])));
        Out.close();
        if (!Out) return 1;
    }
}
