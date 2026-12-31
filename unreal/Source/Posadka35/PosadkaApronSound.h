// №73 «Музыку выключи». Стерео PCM16 LR 48 кГц. Мастер r02 звучит до
// физического нажатия кнопки. Голосов в эффектах нет.
#pragma once
#include "PosadkaApronRun.h"
#include "PosadkaRelaySound.h"
#include "PosadkaMaster.h"

namespace PosadkaApron::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),ButtonMs=250,LockMs=980;
inline constexpr int Shots[]={2720,2870,3020};
static_assert(BeatMs==2400 && Shots[0]>BeatMs && Shots[2]+1500<2*BeatMs);
inline int SpanMs(const Take& V)
{
    return V.Now==Phase::Signal ? BeatMs:V.Now==Phase::Turn ? 1200:V.Parts()*BeatMs;
}
inline bool Runout(const Take& V)
{
    return V.Now==Phase::Cut && V.Mute==1 && V.RunoutSeconds>0. && V.RunoutSeconds<=Seconds;
}
inline bool Remote(Voice Who){return Who==Voice::Utug || Who==Voice::Bpanchik;}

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
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaOpenAir::Foley::Detail::Tap;
using PosadkaOpenAir::Foley::Detail::Rustle;

// За сеткой винты самолёта. До отключения колонок слышен и ветер
// у пульта. После очереди забор перестаёт отдавать высоким звоном.
inline Pcm ApronNoise(Phase P,int Span)
{
    Pcm Out(2*Ms*Span);
    Air Wind,Wash;
    const bool Rush=P==Phase::Call || P==Phase::After;
    double Spin=0.,PriorL=0.,PriorR=0.;
    const int Seed=8573*int(P);
    for (int I=6*Ms;I<(Span-6)*Ms;I+=4)
    {
        const double Move=Soft(I,Span*Ms);
        const double Thrust=Rush ? 1.17-.72*Move:.73;
        Spin+=Tau*4.*(22.+6.4*Thrust)/Rate;
        const double Draft=Wind.Band(Noise(Seed+I),.005,.12);
        const double Wake=Wash.Band(Noise(1913-Seed-I),.014,.41);
        const double Rotor=Thrust*(512.*std::sin(4.*Spin)+282.*std::sin(8.*Spin)+
            (1510.+780.*std::sin(Spin))*Wake);
        const double Fade=Soft(I-6*Ms,65*Ms)*Soft((Span-6)*Ms-I,85*Ms);
        const double L=Fade*(Rotor+760.*Draft);
        const double R=Fade*((.47+.31*Move)*Rotor+1670.*Draft);
        for (int N=0;N<4;++N)
        {
            const int At=2*(I+N);
            Out[At]=MixPcm(0,PriorL+(L-PriorL)*N*.25);
            Out[At+1]=MixPcm(0,PriorR+(R-PriorR)*N*.25);
        }
        PriorL=L;PriorR=R;
    }
    return Out;
}

// Эту же точку записи Царёв ловил в студии №68. Вокруг щелчка
// лампы музыка отступает. Без файла остаются лампа и её контакт.
inline void Playback(Pcm& Out,const PosadkaSound::Master& Source,int Offset,bool Tail)
{
    constexpr int Lit=int(LightOn*1000.+.5);
    const int Frames=(Tail ? ButtonMs:BeatMs)*Ms;
    Pcm Input(2*Frames);
    Source.OnTheBet(Input.data(),Frames,9.54-Lit*.001+double(Offset)/Rate);
    for (int I=0;I<Frames;++I)
    {
        // При раннем нажатии продолжаем ту же огибающую, включая
        // ослабление под лампой. Никакой новой атаки на стыке фаз.
        const int N=Offset+I;
        const double Dip=Soft(N-(Lit-65)*Ms,62*Ms)*Soft((Lit+227)*Ms-N,173*Ms);
        const double Fade=Tail ? Soft(Frames-I-1,22*Ms):Soft(Frames-I-4*Ms,40*Ms);
        const double Gain=.86*(1.-.71*Dip)*Soft(N-4*Ms,21*Ms)*Fade;
        for (int Ear:{0,1})
        {
            const int K=2*I+Ear;
            Out[K]=MixPcm(Out[K],Gain*Input[K]);
        }
    }
}

inline void Console(Pcm& Out)
{
    constexpr int Lit=int(LightOn*1000.+.5);
    Tap(Out,Lit,.49,.94,562.,true);
    Tap(Out,Lit+27,.43,.28,247.);
}

inline void Off(Pcm& Out,bool Late)
{
    Rustle(Out,31,190,.42,.62);
    Tap(Out,ButtonMs,.59,1.07,171.);
    Tap(Out,ButtonMs+34,.53,.44,413.,true);
    Cafe::Place(Out,ButtonMs+10,149,.31,[Cable=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        return (4790.*std::sin(Tau*86.*T)+5150.*Cable.Band(Noise(N+122),.008,.47))*std::exp(-T/.024);
    });
    if (Late) Rustle(Out,481,766,-.63,.95);
}

// Трос выворачивает указатель на стойке. У дальнего упора контакт
// короче, при возвращении к исходной позиции трос хлопает о сетку.
inline void Sign(Pcm& Out,const Take& V)
{
    const double Pan=V.Side==1 ? -.72:-.32;
    const double Swing=V.WasWrong && V.Right() ? 1.38:1.;
    Cafe::Place(Out,80,900,Pan,[Swing,Wobble=0.,Pivot=Air{}](int N) mutable
    {
        const double Turn=Soft(N,273*Ms)*Soft(900*Ms-N,181*Ms);
        Wobble+=Tau*(161.+Swing*318.*Turn)/Rate;
        const double Grain=Pivot.Band(Noise(861+N),.066,.69);
        return Turn*(1880.*Grain+470.*std::sin(Wobble));
    });
    const double Hz=V.Side==1 ? 353.:471.;
    const bool Wrong=!V.Right();
    Cafe::Place(Out,LockMs,210,Pan,[=](int N)
    {
        const double T=double(N)/Rate;
        const double Stop=(6280.*std::sin(Tau*Hz*T)+5530.*Noise(N+724))*std::exp(-T/.028);
        if (!Wrong || N<67*Ms) return Stop;
        const double Rebound=double(N-67*Ms)/Rate;
        return Stop+4170.*std::sin(Tau*154.*Rebound)*std::exp(-Rebound/.026);
    });
}

// Открытый перрон. Три коротких фронта слева, у ангара справа
// запаздывает одно отражение. До ответа по рации слух восстанавливается.
inline void Volley(Pcm& Out)
{
    for (int N=0;N<1800*Ms;++N)
    {
        const double Gain=.095+.905*Soft(N-460*Ms,1340*Ms);
        for (int Ear:{0,1})
        {
            auto& S=Out[2*(Shots[0]*Ms+N)+Ear];
            S=MixPcm(0,Gain*S);
        }
    }
    for (int I=0;I<3;++I)
    {
        const int Seed=13577*I;
        const double Side=-.87+.08*I;
        Cafe::Place(Out,Shots[I],186,Side,[=,Airburst=Air{}](int N) mutable
        {
            const double T=double(N)/Rate;
            const double Front=Airburst.Band(Noise(Seed+2721-N),.032,.89);
            const double Body=std::sin(Tau*T*(172.+11.*I-209.*T));
            return 16570.*Front*std::exp(-T/.007)+6480.*Body*std::exp(-T/.029);
        });
        Tap(Out,Shots[I]+54,Side,.31,716.-51.*I,true);
        Cafe::Place(Out,Shots[I]+83,490,.79,[=,Wall=Air{}](int N) mutable
        {
            return 6030.*Wall.Band(Noise(Seed+2721-N),.008,.43)*std::exp(-N/(.084*Rate));
        });
    }
    Rustle(Out,Shots[2]+145,536,-.13,.26);
    Cafe::Place(Out,Shots[2]+69,1330,-.39,[](int N)
    {
        return 460.*std::sin(Tau*2779.*N/Rate)*Soft(N,57*Ms)*Soft(1330*Ms-N,1230*Ms);
    });
}

// После третьей фразы оставляем весь такт сетке на ветру.
inline void Fence(Pcm& Out)
{
    constexpr int At=BeatMs*3;
    Cafe::Place(Out,At+103,2138,-.69,[Gust=Air{},Wire=Air{}](int N) mutable
    {
        const double Wind=Gust.Band(Noise(17941+N),.004,.11);
        const double Shake=Wire.Band(Noise(N+747),.013,.84);
        const double Fade=Soft(N,776*Ms)*Soft(2138*Ms-N,1336*Ms);
        return Fade*(4280.*Wind+2110.*std::abs(Wind)*Shake);
    });
    for (int Lag:{535,882,1037,1521})
        Tap(Out,At+Lag,-.68,.31,516.+44.*Noise(Lag),true);
}
}

inline std::vector<int16_t> Sound(const Take& V,const PosadkaSound::Master* Source=nullptr)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::ApronNoise(V.Now,Span);
    switch (V.Now)
    {
    case Phase::Entry:
        Detail::Rustle(Out,119,582,-.24,.58);
        Detail::Tap(Out,1639,.42,.33,251.);
        break;
    case Phase::Signal:
        if (Source && Source->Ready()) Detail::Playback(Out,*Source,0,false);
        Detail::Console(Out);
        break;
    case Phase::Cut:
        if (Source && Source->Ready() && Runout(V))
            Detail::Playback(Out,*Source,int(std::lround(V.RunoutSeconds*Detail::Rate)),true);
        Detail::Off(Out,V.Mute==2);
        break;
    case Phase::Turn:Detail::Sign(Out,V);break;
    case Phase::Call:Detail::Volley(Out);break;
    case Phase::After:Detail::Fence(Out);break;
    default:break;
    }
    for (int I=0;I<V.Parts();++I)
    {
        const auto Speaker=V.Say(I).Actor;
        if (!Remote(Speaker)) continue;
        const int First=I;
        while (I+1<V.Parts() && V.Say(I+1).Actor==Speaker) ++I;
        PosadkaRelay::Foley::Detail::SignalNoise(Out,First*BeatMs+18,(I-First+1)*BeatMs-36,0);
    }
    return Out;
}
}
