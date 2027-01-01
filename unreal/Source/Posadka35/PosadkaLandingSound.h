// №89. Вода под сваями, обрыв настила и спасательный круг. PCM16 LE, стерео, 48 кГц.
#pragma once
#include "PosadkaLandingRun.h"
#include "PosadkaRoccoSound.h"

namespace PosadkaLanding::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),WashMs=Take::WashSeconds*1000;
inline constexpr int BreakMs=5440,FallMs=5900,ReleaseMs=480,SplashMs=1360,GripMs=2180;
inline constexpr int HaulMs=2550,StopMs=7600,LadderMs=8200,DogMs=8650,LandMs=10800;
inline constexpr int FirstMs=1720,SecondMs=2220;
static_assert(BeatMs==3000 && WashMs==6000);
inline int SpanMs(const Take& V)
{
    return V.Waiting() ? WashMs:V.Parts()*BeatMs;
}

namespace Detail
{
using namespace PosadkaWharf::Foley::Detail;
using PosadkaRocco::Foley::Detail::Paws;

// У каждого берега своя рябь. Низкий гул винта второго катера слышен
// после обрушения только в вариантах, где дождались своих у моста.
inline Pcm River(int Span,double Clock,bool Motor)
{
    const double Start=std::fmod(Clock,300.);
    const int Seed=int(std::lround(Start*Rate));
    Pcm Out(96*Span);
    Air Swell,Wind,Lap[2];
    double Prev[2]{};
    constexpr int Step=6;
    for (int I=4*Ms;I<(Span-5)*Ms;I+=Step)
    {
        const double T=Start+double(I)/Rate;
        const double Low=Swell.Band(Noise(Seed+I),.0023,.092);
        const double Airflow=Wind.Band(Noise(Seed+I+92483),.0005,.021);
        const double Idle=Motor ? 177.*std::sin(Tau*57.*T+.19*std::sin(Tau*2.*T)):0.;
        const double Gate=Soft(I-4*Ms,14*Ms)*Soft((Span-5)*Ms-I,18*Ms);
        for (int Ch:{0,1})
        {
            const double Current=Lap[Ch].Band(Noise(Seed+I-6124+Ch*19046),.035,.69);
            const double Wave=std::max(0.,std::sin(Tau*.46*T+Ch)+.27*std::sin(Tau*.69*T-Ch));
            const double Next=Gate*(910.*Low+1280.*Airflow+(354.+605.*Wave*Wave)*Current+(Ch ? Idle:.72*Idle));
            for (int K=0;K<Step;++K) Out[2*(I+K)+Ch]=MixPcm(0,Prev[Ch]+(Next-Prev[Ch])*K/Step);
            Prev[Ch]=Next;
        }
    }
    return Out;
}

// Сначала удар о воду, затем распад гребня на брызги и отдельные капли.
inline void Splash(Pcm& Out,int At,double Side,double Gain)
{
    Place(Out,At,989,Side,[=,Wave=Air{},Foam=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        const double White=Noise(At*Ms-N);
        const double Body=Wave.Band(White,.001,.042);
        const double Spray=Foam.Band(White,.018,.53);
        const double Rise=Soft(N,49*Ms);
        return Gain*(27100.*Body*std::exp(-11.*T)+7100.*Rise*Spray*std::exp(-5.9*T));
    });
    for (int K=0;K<25;++K)
    {
        const int Seed=K*109+At;
        const int Delay=431+int(314.*Noise(Seed));
        Place(Out,At+Delay,113,Side+.24*Noise(Seed+9),[=](int N)
        {
            const double T=double(N)/Rate;
            return Gain*1200.*std::sin(Tau*(680.+421.*Noise(Seed+2)+3651.*T)*T)*std::exp(-78.*T);
        });
    }
}

inline void Deck(Pcm& Out)
{
    Rustle(Out,1592,765,-.38,.64);
    Tap(Out,2470,-.31,.48,76.);
    Tap(Out,2536,-.27,.21,129.);
    for (int Offset:{-1010,-827,-307,0,19,95,173})
    {
        const double Force=Offset<0 ? .14:Offset==0 ? .66:.36;
        Tap(Out,BreakMs+Offset,.52,Force,127.+48.*Noise(Offset));
        Rustle(Out,BreakMs+Offset,267,.47,1.9*Force);
    }
    Splash(Out,FallMs,.52,1.22);
    Splash(Out,FallMs+161,-.28,.85);
    Tap(Out,8910,.22,.21,549.,true);
}

// Общий Place работает внутри первых десяти секунд. Последние шаги
// и свистки с прежней сцены подмешиваем с отдельным смещением.
inline void AddAt(Pcm& Out,int At,const Pcm& Layer)
{
    const auto Offset=size_t(96)*At;
    if (Offset+Layer.size()>Out.size()) return;
    for (size_t I=0;I<Layer.size();++I) Out[Offset+I]=MixPcm(Out[Offset+I],Layer[I]);
}

inline void Throw(Pcm& Out,const Take& V)
{
    const double Side=V.Pick==2 ? .56:-.46;
    Rustle(Out,51,387,-.32,.65);
    Tap(Out,ReleaseMs,-.24,.19,171.);
    Rustle(Out,ReleaseMs,797,Side,.98);
    Splash(Out,SplashMs,Side,1.);
    Splash(Out,GripMs,Side,.49);
    if (V.Pick==3 && V.Signal==3)
    {
        AddAt(Out,FirstMs,PosadkaRocco::Foley::Response(3,1));
        AddAt(Out,SecondMs,PosadkaRocco::Foley::Response(3,2));
    }
    // За каждый рывок мокрый линь успевает протереться о кромку настила.
    for (int T=HaulMs;T<StopMs;T+=674+int(75.*Noise(T)))
        Rustle(Out,T,std::min(487,StopMs-T),-.19,.85);
    constexpr int Start=8000;
    Pcm Last(96*4000);
    if (V.Pick!=2)
    {
        Tap(Last,LadderMs-Start,-.58,.32,412.,true);
        Tap(Last,LadderMs-Start+401,-.54,.22,267.,true);
        Rustle(Last,2210,536,-.57,.76);
        Tap(Last,LandMs-Start,-.43,.49,91.);
    }
    if (V.Pick!=1)
    {
        for (int T:{DogMs,8983,9410,9806,10100,10439})
            Paws(Last,T-Start,.67-.00023*(T-DogMs),.7);
    }
    AddAt(Out,Start,Last);
}
}

inline Detail::Pcm Sound(const Take& V)
{
    using namespace Detail;
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=River(Span,V.Clock,V.Crew && V.Now>=Phase::Distress && V.Now<Phase::Review);
    switch (V.Now)
    {
    case Phase::Entry:
        Tap(Out,702,.45,.14,733.,true);
        Paws(Out,4610,.49,.59);
        break;
    case Phase::Found:Deck(Out);break;
    case Phase::Distress:
        Tap(Out,21,-.23,.21,317.);
        for (int I=1;I<V.Parts();++I)
            if (V.Say(I).Actor==Voice::Utug && V.Say(I-1).Actor!=Voice::Utug)
                Rustle(Out,I*BeatMs+6,151,.23,.97);
        break;
    case Phase::Aim:
        Rustle(Out,1239,267,-.17,.66);
        Rustle(Out,4239,267,-.17,.66);
        break;
    case Phase::Pull:Throw(Out,V);break;
    default:break;
    }
    return Out;
}
}
