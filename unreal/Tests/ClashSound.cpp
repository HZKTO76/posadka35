// №92. Сборка из unreal без редактора. ./ClashSound > clash-sound.csv
#include "../Source/Posadka35/PosadkaClashSound.h"
#include "../Source/Posadka35/PosadkaBendSound.h"
#include "../Source/Posadka35/PosadkaClashPose.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using Audio=std::vector<int16_t>;
using Bank=std::array<Audio,10>;
using PosadkaClash::Foley::Sound;
using PosadkaBend::Phase;
constexpr int Ms=48,Rate=48000;
static_assert(Rate==PosadkaCafe::WindowSound::Rate);

double Rms(const Audio& A,int Ch,int Begin,int End)
{
    double Sum=0.;
    for (int I=Begin*Ms;I<End*Ms;++I)
    {
        const double V=A.at(I*2+Ch);
        Sum+=V*V;
    }
    return std::sqrt(Sum/(Ms*(End-Begin)));
}

int Peak(const Audio& A)
{
    int P=0;
    for (int V:A) P=std::max(P,std::abs(V));
    return P;
}

void Tracks(const Bank& Clips)
{
    constexpr int Duration[]={8500,1100,4400};
    for (int I:{std::numeric_limits<int>::min(),-1,0,1,6,10,42,std::numeric_limits<int>::max()})
        assert(Sound(I).empty());
    std::fprintf(stderr,"Cue / peak / RMS L R\n");
    for (int I:{7,8,9})
    {
        const int N=Duration[I-7];
        const auto& A=Clips[I];
        assert(A.size()==size_t(N*Ms*2) && A==Sound(I));
        assert(Peak(A)>1800 && Peak(A)<5000);
        int Stereo=0;
        for (int J=0;J<N*Ms;++J) Stereo+=A[2*J]!=A[2*J+1];
        assert(Stereo>N*Ms/2);
        std::fprintf(stderr,"%d %d %.2f %.2f\n",I,Peak(A),Rms(A,0,0,N),Rms(A,1,0,N));
        for (int Ch:{0,1})
        {
            assert(!Rms(A,Ch,0,5) && !Rms(A,Ch,N-5,N));
            assert(Rms(A,Ch,0,N)>220. && Rms(A,Ch,0,N)<680.);
        }
    }
    const auto& Engine=Clips[7];
    for (int Ch:{0,1})
    {
        assert(Rms(Engine,Ch,2640,3870)<.78*Rms(Engine,Ch,1860,2490));
        assert(Rms(Engine,Ch,4000,5250)<.50*Rms(Clips[1],Ch,0,1250));
        assert(Rms(Engine,Ch,5250,6350)<.22*Rms(Clips[2],Ch,0,1100));
        assert(Rms(Engine,Ch,6800,7450)>Rms(Engine,Ch,5740,6160));
        assert(Rms(Clips[8],Ch,195,436)>300.);
        for (int T:{620,930}) assert(Rms(Clips[8],Ch,T,T+94)>250.);
        assert(!Rms(Clips[9],Ch,0,680));
        assert(Rms(Clips[9],Ch,0,1200)<.25*Rms(Clips[4],Ch,0,1200));
        assert(Rms(Clips[9],Ch,1650,2850)<.52*Rms(Clips[6],Ch,0,1200));
        for (int T:{1260,2460})
        {
            const double Landing=Rms(Clips[9],Ch,T,T+92);
            assert(Landing>1.55*Rms(Clips[9],Ch,T+330,T+422));
            for (int Step:{330,650,920,1120,1460})
                assert(Rms(Clips[9],Ch,T+Step,T+Step+85)>170.);
        }
    }
    // Даже если на любом сэмпле совпадут максимумы всех трёх источников.
    const int Truck=std::max({Peak(Clips[1]),Peak(Clips[2]),Peak(Clips[4]),Peak(Clips[6])});
    const int Latch=std::max(Peak(Clips[3]),Peak(Clips[5]));
    const int Layer=std::max({Peak(Clips[7]),Peak(Clips[8]),Peak(Clips[9])});
    assert(Truck+Latch+Layer<25000);
    std::fprintf(stderr,"Worst independent alignment %d / 32767\n",Truck+Latch+Layer);
}

// В каждой из двух очередей выхода измеряем высоту стопы до и после звука.
// В фазе Corner время отсчитывается заново через 1,65 с после открытия двери.
void Feet(bool Utug)
{
    for (bool First:{false,true})
    {
        const auto Height=[&](double T)
        {
            PosadkaClash::Take V;
            V.Game.FirstUtug=Utug;
            V.Game.Now=T<1.65 ? Phase::Door:Phase::Corner;
            V.Game.T=T<1.65 ? T:T-1.65;
            V.Clock=T+1.44;V.Pull=0.;
            const PosadkaClash::Acting::Move M(V,First==Utug);
            const auto P=PosadkaClash::Acting::Foot(V,M,M.S);
            return P.Y*100.+M.Origin().Z;
        };
        const double T=First ? 2.46:1.26;
        assert(Height(T-.085)>Height(T)+10. && Height(T)<10.);
        assert(std::abs(Height(T)-Height(T+.09))<.01);
    }
}

// На каждом кадре запускаем PCM теми же событиями, которые даёт Take.
// Не ограничиваем сумму до PCM16 при измерении, чтобы обнаружить клиппинг.
void Scene(const Bank& Clips,int Hz,int Plan)
{
    PosadkaChapters::Reading Book;
    Book.Page=92;
    const bool Utug=Plan&1,Slip=Plan&2;
    PosadkaClash::Take V;
    V.Begin(Book,Utug);
    std::vector<int> Mix(20*Rate*2);
    std::array<int,10> Count{};
    const auto Play=[&](int Cue,int Tick)
    {
        const int Begin=Tick*(Rate/Hz)*2;
        assert(size_t(Begin)+Clips[Cue].size()<=Mix.size());
        for (int J=0;J<int(Clips[Cue].size());++J) Mix[Begin+J]+=Clips[Cue][J];
        ++Count[Cue];
    };
    Play(7,0);
    int Door=0,Corner=0;
    for (int Tick=1;Tick<19*Hz && V.Game.Now!=Phase::Done;++Tick)
    {
        const bool Tab=V.Transfer();
        const auto& G=V.Game;
        const bool Grip=G.Now==Phase::Brace && !G.Tried && (Slip ? G.T>=1.139:G.Window());
        const bool Open=G.Now==Phase::Pull && ((Slip && !G.Slipped) || G.Window());
        const int Cue=V.Advance(1./Hz,Grip || Open);
        if (Tab)
        {
            V.Switch(!Utug);
            assert(V.Game.Now==Phase::Pull && V.Clock>=8.5);
            Play(8,Tick);
        }
        if (Cue) Play(Cue,Tick);
        if (Cue==4) {Door=Tick;Play(9,Tick);}
        if (Cue==6) Corner=Tick;
    }
    assert(V.Game.Now==Phase::Done && V.Game.Slipped==Slip && V.Game.Caught!=Slip);
    for (int Cue:{1,2,4,6,7,8,9}) assert(Count[Cue]==1);
    assert(Count[3]==int(!Slip) && Count[5]==2*int(Slip));
    assert(Corner-Door==int(std::ceil(1.65*Hz)));
    int Max=0;
    for (int V0:Mix) Max=std::max(Max,std::abs(V0));
    assert(Max>11000 && Max<19000);
    std::printf("%d,%d,%d,%.5f,%.5f,%d,%.3f\n",Hz,int(Utug),int(Slip),double(Door)/Hz,double(Corner)/Hz,
                Max,20.*std::log10(Max/32767.));
}
}

int main()
{
    Bank Clips;
    for (int I=1;I<=9;++I) Clips[I]=I<7 ? PosadkaBend::Foley::Sound(I):Sound(I);
    Tracks(Clips);
    for (bool Utug:{false,true}) Feet(Utug);
    std::puts("hz,first_utug,slip,door_s,corner_s,peak_pcm,peak_dbfs");
    for (int Hz:{30,60,120}) for (int I=0;I<4;++I) Scene(Clips,Hz,I);
}
