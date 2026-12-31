// №74 «Вместо взлёта». Кабина и посадка в затоне. Стерео PCM16 LR 48 кГц.
#pragma once
#include "PosadkaBackwaterRun.h"
#include "PosadkaRelaySound.h"

namespace PosadkaBackwater::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),BeltMs=90,DeckMs=120,WaterMs=640,BumpMs=1380;
static_assert(BeatMs==2400);
inline int SpanMs(const Take& V){return V.Now==Phase::Brace ? int(Deadline*1000.+.5):V.Parts()*BeatMs;}
inline bool Remote(Voice Who){return Who==Voice::Tsarev;}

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
using PosadkaRelay::Foley::Detail::SignalNoise;

// Лёгкое биение двух винтов, в повороте напор воздуха выше со стороны
// опущенного крыла. После контакта с водой слышны вал и короткая волна.
inline Pcm Cabin(const Take& V,int Span)
{
    Pcm Out(2*Ms*Span);
    const bool Down=V.Now==Phase::Splash,Floating=V.Now==Phase::After;
    const bool Low=V.Now==Phase::Final || V.Now==Phase::Brace;
    const int Tilt=V.Now==Phase::Turn ? (V.Side==1 ? -1:1):0;
    constexpr int Step=4;
    for (int Side:{-1,1})
    {
        const int Seed=23171*int(V.Now)+35197*Side;
        double Spin=Side>0 ? 1.16:0.,Previous=0.;
        Air Wash,Wind,Swell;
        for (int I=5*Ms;I<(Span-5)*Ms;I+=Step)
        {
            const double T=double(I)/Rate;
            const double Surge=Swell.Band(Noise(Seed-I),.00013,.0015);
            const double Blade=Wash.Band(Noise(Seed+I),.012,.35);
            const double Draft=Wind.Band(Noise(7134-Seed+I),.005,.083);
            double Value=Draft*(1110.+11600.*std::abs(Surge));
            if (!Floating && (!Down || I<(WaterMs+901)*Ms))
            {
                const double Bank=Side*Tilt*Soft(I,520*Ms)*Soft(Span*Ms-I,655*Ms);
                const double Rev=Down ? Soft((WaterMs+901)*Ms-I,1190*Ms):1.;
                Spin+=Tau*Step*(28.5+.41*Side-1.29*Bank+2.1*Surge)*Rev/Rate;
                const double Motor=562.*std::sin(4.*Spin)+236.*std::sin(8.*Spin)+
                    (1180.+569.*std::sin(Spin))*Blade;
                Value+=Rev*((Low ? 1.19:.93)*Motor+(1530.+940.*Bank)*Draft);
            }
            else Value+=237.*std::sin(Tau*T*(42.+.41*Side))*std::abs(7.*Surge);
            const double Next=Soft(I-5*Ms,49*Ms)*Soft((Span-5)*Ms-I,63*Ms)*Value;
            for (int N=0;N<Step;++N)
            {
                const int Ear=2*(I+N)+(Side>0);
                const double Y=Previous+(Next-Previous)*N/Step;
                Out[Ear]=MixPcm(Out[Ear],Y);
                Out[Ear^1]=MixPcm(Out[Ear^1],.37*Y);
            }
            Previous=Next;
        }
    }
    return Out;
}

// Резкий фронт у стойки, глухой ответ от днища и дрожание панели.
inline void Hull(Pcm& Out,int At,double Pan,double Gain)
{
    Cafe::Place(Out,At,395,Pan,[=,Panel=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        const double Weight=std::sin(Tau*T*(92.-93.*T));
        const double Rattle=Panel.Band(Noise(N+At*31),.047,.87);
        return Gain*(9140.*Weight*std::exp(-T/.063)+10500.*Rattle*std::exp(-T/.021));
    });
}

// Несколько досок ломаются последовательно. Между треском волокон и
// ударом о воду остаётся короткий зазор с шелестом щепок.
inline void Boards(Pcm& Out,double Side)
{
    Hull(Out,DeckMs,Side,.74);
    for (int I=0;I<6;++I)
    {
        const int Lag=I*(27+I*6);
        const double Gain=1.-I*.117;
        Cafe::Place(Out,DeckMs+Lag,181,Side*(1.-I*.19),[=,Snap=Air{}](int N) mutable
        {
            const double T=double(N)/Rate;
            const double Bite=Snap.Band(Noise(21373*I-N),.135,.92);
            const double Wood=std::sin(Tau*(381.+I*56.)*T);
            return Gain*(9850.*Bite*std::exp(-T/.013)+4120.*Wood*std::exp(-T/.027));
        });
    }
    Rustle(Out,DeckMs+258,241,-Side,.58);
}

// На стекле сначала широкая полоса брызг, затем отдельные капли.
// Каналы не зеркальны. Второй толчок поднимает новую волну короче первой.
inline void Spray(Pcm& Out)
{
    for (int Side:{-1,1})
        Cafe::Place(Out,WaterMs+10,1420,.94*Side,[=,Foam=Air{},Ripple=Air{}](int N) mutable
        {
            const double S=Noise(N+Side*13277);
            const double Crest=Soft(N,42*Ms)*Soft(1420*Ms-N,1230*Ms);
            const double Again=Soft(N-730*Ms,65*Ms)*Soft(1370*Ms-N,490*Ms);
            const double Wash=Foam.Band(S,.023,.58);
            const double Swell=Ripple.Band(S,.001,.006);
            return (Crest+.6*Again)*(5320.+28100.*std::abs(Swell))*Wash;
        });
}
inline void Glass(Pcm& Out,int Begin,int End)
{
    for (int At=Begin;At<End-96;At+=173+int(152.*Noise(At)))
    {
        const double Pan=.86*Noise(At+17);
        const double Freq=1427.+544.*Noise(At+73);
        Cafe::Place(Out,At,82,Pan,[=](int N)
        {
            const double T=double(N)/Rate;
            const double Drop=std::sin(Tau*T*(Freq+9370.*T));
            return (1060.*Drop+1570.*Noise(N+At))*std::exp(-T/.007);
        });
    }
}
}

inline std::vector<int16_t> Belt()
{
    Detail::Pcm Out(96*418);
    Detail::Rustle(Out,3,124,-.38,.87);
    Detail::Tap(Out,BeltMs,-.34,.89,348.,true);
    Detail::Tap(Out,BeltMs+36,-.36,.49,163.);
    Detail::Rustle(Out,158,222,-.43,.52);
    return Out;
}

inline std::vector<int16_t> Sound(const Take& V)
{
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::Cabin(V,Span);
    switch (V.Now)
    {
    case Phase::Entry:
        Detail::Rustle(Out,128,798,-.7,.74);
        Detail::Tap(Out,731,-.31,.41,174.);
        break;
    case Phase::Turn:
        Detail::Tap(Out,145,V.Side==1 ? -.72:.72,.53,273.);
        if (V.Side!=V.SafeSide()) Detail::Tap(Out,1320,.48,.61,423.,true);
        break;
    case Phase::Approach:
        Detail::Rustle(Out,248,620,-.61,.49);
        break;
    case Phase::Final:
        Detail::Tap(Out,374,.67,.56,287.);
        break;
    case Phase::Brace:
        Detail::Tap(Out,int(V.Start()*1000.+.5),.18,.88,761.,true);
        break;
    case Phase::Splash:
    {
        // Настил цепляет левое крыло при обоих маршрутах.
        Detail::Boards(Out,-.81);
        Detail::Hull(Out,WaterMs,-.06,1.21);
        Detail::Spray(Out);
        Detail::Hull(Out,BumpMs,.59,.78);
        if (V.Pick==2) Detail::Hull(Out,BumpMs+61,-.67,.62);
        Detail::Glass(Out,2110,Span);
        Detail::SignalNoise(Out,BeatMs+74,711,1);
        break;
    }
    case Phase::After:Detail::Glass(Out,92,Span);break;
    default:break;
    }
    for (int I=0;I<V.Parts();++I)
        if (Remote(V.Say(I).Actor)) Detail::SignalNoise(Out,I*BeatMs+18,BeatMs-36,0);
    return Out;
}
}
