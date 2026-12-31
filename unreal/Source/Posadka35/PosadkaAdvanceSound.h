// №52 «Шумовой порог». Стерео PCM16 LR 48 кГц. Саб, проба линии и
// выступление используют один и тот же фрагмент мастер-записи игрока.
#pragma once
#include "PosadkaAdvanceRun.h"
#include "PosadkaContractSound.h"
#include "PosadkaSoundcheckSound.h"

namespace PosadkaAdvance::Foley
{
inline constexpr int StartMs=280,EndMs=1900,BigMs=680,SmallMs=1490,StampMs=SlideMs+SlideDurationMs+40;
inline constexpr double InPoint=9.5;

namespace Detail
{
namespace Cafe=PosadkaCafe::WindowSound;
using Cafe::Air;
using Cafe::Pcm;
using Cafe::Ms;
using Cafe::Rate;
using Cafe::Noise;
using Cafe::Soft;
using Cafe::Tau;
using PosadkaEncore::Detail::Strike;
using PosadkaMarket::Foley::Detail::Tap;
using PosadkaMarket::Foley::Detail::Rustle;
using PosadkaMothersYard::Foley::Detail::Letter;
using PosadkaContract::Foley::Detail::Press;
using PosadkaOpenAir::Foley::Detail::MixPcm;

// Вентилятор в стойке справа и компрессор у двери. На пробе и в эфире
// компрессор отключён. Дальний фон интерполируем с 8 кГц.
inline Pcm Garage(Phase P,int Span)
{
    Pcm Out(2*Ms*Span);
    const bool Quiet=P==Phase::Trial || P==Phase::Live;
    const int Seed=17071*int(P);
    Air Fan,Pump,Road;
    double LastL=0.,LastR=0.;
    for (int N=8*Ms;N<(Span-8)*Ms;N+=6)
    {
        const double Fade=Soft(N-8*Ms,67*Ms)*Soft((Span-8)*Ms-N,130*Ms);
        const double Street=997.*Road.Band(Noise(Seed+N),.008,.132);
        const double Rack=724.*Fan.Band(Noise(Seed+7159-N),.076,.48);
        const double Turn=Quiet ? 0.:std::sin(N*Tau*23.6/Rate);
        const double Motor=Quiet ? 0.:441.*Turn*Turn-220.5+
            (780.+610.*Turn)*Pump.Band(Noise(Seed+4379+N),.011,.22);
        const double L=Fade*(Street+Motor+.29*Rack),R=Fade*(.41*Street+.34*Motor+Rack);
        for (int J=0;J<6;++J)
        {
            Out[(N+J)*2]=MixPcm(0,LastL+(L-LastL)*J/6.);
            Out[(N+J)*2+1]=MixPcm(0,LastR+(R-LastR)*J/6.);
        }
        LastL=L;LastR=R;
    }
    return Out;
}

// Тяжёлый длинный ключ падает на стальной край ящика. Короткий
// выше по тону, быстрее затихает на вкладыше и позже отскакивает.
inline void Spanner(Pcm& Out,int At,bool Small,double Gain)
{
    constexpr int Span=373;
    static const auto Set=[](){
        std::array<std::array<float,Span*Ms>,2> Tools{};
        for (int I:{0,1})
        {
            auto& Ring=Tools[I];
            for (int Bounce:{0,1})
            {
                const int Offset=Bounce ? (I ? 73:39)*Ms:0;
                const double Level=Bounce ? (I ? .43:.24):1.;
                Strike(Ring,Offset,I ? 1519.:807.,I ? .047:.079,Level*4890.);
                Strike(Ring,Offset,I ? 4157.:2247.,.039,Level*3380.);
                Strike(Ring,Offset,I ? 7564.:4381.,.014,Level*2540.);
                Strike(Ring,Offset,I ? 454.:261.,.019,Level*3500.);
            }
        }
        return Tools;
    }();
    const double Side=Small ? .62:.31;
    for (int Delay:{0,21})
        Cafe::Place(Out,At+Delay,Span,Delay ? -.79:Side,[=](int N)
        {
            return Gain*(Delay ? .16:1.)*Set[Small][N];
        });
}

inline void Squelch(Pcm& Out,int At)
{
    Tap(Out,At,.53,.57,219.,true);
    Cafe::Place(Out,At+17,175,.54,[Filter=Air{}](int N) mutable
    {
        const double Static=Filter.Band(Noise(6139+N),.083,.61);
        const double Tone=std::sin(Tau*1000.*N/Rate)*Soft(N-41*Ms,3*Ms)*Soft(133*Ms-N,17*Ms);
        return 4470.*Static*Soft(146*Ms-N,126*Ms)+3290.*Tone;
    });
}

// Уровень меняется на входе передатчика. Каскад ограничивает амплитуду
// до перевода в PCM16, включая слышимую перегрузку при завышении ручки.
inline double Send(double X,int Delta)
{
    if (Delta<0) return X*(Delta==-1 ? .398107:.158489);
    if (!Delta) return X;
    return 7460.*std::tanh(X*(Delta==1 ? 2.511886:6.309573)/7460.);
}

inline void Channel(Pcm& Out,const Take& V,const PosadkaSound::Master* Master)
{
    constexpr int Count=(EndMs-StartMs)*Ms;
    const bool Sub=V.Now==Phase::Inspect;
    const bool Trial=V.Now==Phase::Trial;
    if (!Trial && (!Master || !Master->Ready())) return;
    const int Delta=Trial ? V.Gain-V.Need():0;
    Pcm Tape(Count*2);
    if (Master && Master->Ready()) Master->OnTheBet(Tape.data(),Count,InPoint);

    // Два полюса среза около 145 Гц и защита от инфранизких частот.
    // Большой ход диффузора заставляет дребезжать решётку. На пробе
    // шум входа позволяет выставить уровень даже при отсутствии r02.
    Air Cone,Line,Mesh;
    double Bass=0.;
    for (int N=0;N<Count;++N)
    {
        const double Mid=.5*(Tape[2*N]+Tape[2*N+1]);
        Bass+=.019*(Cone.Band(Mid,.0031,.019)-Bass);
        const double Fade=Soft(N,36*Ms)*Soft(Count-1-N,83*Ms);
        const double Rub=Sub ? .77*std::max(0.,std::abs(Bass)-2300.)*Mesh.Band(Noise(N+4911),.07,.59):0.;
        const double Hiss=Trial ? 2010.*Line.Band(Noise(N+11927),.058,.39):0.;
        for (int Ch:{0,1})
        {
            const int I=2*N+Ch;
            const double Signal=Sub ? (Ch ? .91:1.27)*(Bass+Rub):
                .71*Tape[I]+.69*Bass+Hiss;
            auto& S=Out[2*Ms*StartMs+I];
            S=MixPcm(S,Fade*Send(Signal,Delta));
        }
    }
}

inline void Broadcast(Pcm& Out,Feed Source)
{
    namespace Concert=PosadkaOpenAir::Foley::Detail;
    switch (Source)
    {
    case Feed::Box:
        Spanner(Out,496,false,.59);
        Spanner(Out,1257,true,.63);
        break;
    case Feed::Van:
    {
        // Двигатель фургона глушат, чтобы открыть микрофон.
        static const auto Motor=[](){
            Pcm Run(1600*2*Ms);
            PosadkaSpare::Foley::Detail::Car(Run,false);
            return Run;
        }();
        for (size_t I=0;I<Motor.size();++I) Out[I]=MixPcm(Out[I],.54*Motor[I]);
        break;
    }
    case Feed::Coin:
        Concert::Change(Out,412);
        Concert::Change(Out,1196);
        Concert::Hands(Out,1660,11,12);
        break;
    case Feed::Hall:
        Concert::Hands(Out,389,9,28);
        Concert::Hands(Out,1453,19,19);
        break;
    default:break;
    }
}
}

inline std::vector<int16_t> Sound(const Take& V,const PosadkaSound::Master* Master=nullptr)
{
    using namespace Detail;
    switch (V.Now)
    {
    case Phase::Entry:
    {
        auto Out=Garage(V.Now,6000);
        Squelch(Out,53);
        Tap(Out,1847,.52,.47,224.);
        Letter(Out,2372,674,-.29,.61);
        if (V.Solo) Tap(Out,4282,.43,.71,127.);
        else Spanner(Out,V.Sorry ? 4719:4411,V.Sorry,.61);
        return Out;
    }
    case Phase::Inspect:
    {
        auto Out=Garage(V.Now,4000);
        if (V.Item==1)
        {
            Tap(Out,63,-.45,.67,330.,true);
            Channel(Out,V,Master);
            Tap(Out,1931,-.45,.51,175.);
            Rustle(Out,2528,614,-.34,.78);
        }
        else
        {
            Tap(Out,93,.37,.67,598.,true);
            Spanner(Out,BigMs,false,1.);
            Spanner(Out,SmallMs,true,1.);
            Rustle(Out,2291,392,.42,.71);
            Tap(Out,3297,.39,.51,148.);
        }
        return Out;
    }
    case Phase::Trial:
    {
        auto Out=Garage(V.Now,4000);
        Squelch(Out,42);
        Channel(Out,V,Master);
        Tap(Out,1941,.52,.45,316.);
        Tap(Out,3653,.52,.61,223.,true);
        return Out;
    }
    case Phase::Live:
    {
        auto Out=Garage(V.Now,6000);
        Squelch(Out,31);
        Broadcast(Out,V.Source);
        Channel(Out,V,Master);
        Tap(Out,3912,.49,.47,298.,true);
        Letter(Out,5073,427,.14,.46);
        return Out;
    }
    case Phase::Answer:
    {
        auto Out=Garage(V.Now,6000);
        if (V.Pick==1)
        {
            // Фишка питания выходит из гнезда, корпус садится на верстак.
            Tap(Out,197,-.47,.61,615.,true);
            Rustle(Out,319,647,-.33,.76);
            Tap(Out,1018,-.38,.98,103.);
        }
        else
        {
            Spanner(Out,371,false,.74);
            Spanner(Out,489,true,.84);
            Tap(Out,1104,.51,.81,162.);
        }
        const double Side=V.Pick==1 ? -.34:.34;
        Letter(Out,SlideMs,SlideDurationMs,Side,.77);
        Tap(Out,3400,Side,.52,237.);
        Press(Out,StampMs,.93);
        return Out;
    }
    case Phase::Review:
    {
        auto Out=Garage(V.Now,4000);
        Squelch(Out,29);
        if (V.Pick!=3) Letter(Out,793,742,V.Pick==1 ? -.34:.34,.58);
        Tap(Out,1847,.52,.51,312.);
        PosadkaSpare::Foley::Detail::Key(Out,2882,.39,.82,true);
        return Out;
    }
    default:return {};
    }
}
}
