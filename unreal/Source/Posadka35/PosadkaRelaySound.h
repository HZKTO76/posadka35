// №71 «Слишком громко». Проходная аэродрома. Стерео PCM16 LR 48 кГц.
// Никакой музыки и имитации речи. Куплет Бпанчика приходит как отдельные строки.
#pragma once
#include "PosadkaRelayRun.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaRelay::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),FirstMs=1000,SecondMs=1400,PressMs=350;
static_assert(BeatMs==2400);
inline int SpanMs(const Take& V){return V.Now==Phase::Listen ? 3000:V.Parts()*BeatMs;}
inline bool Remote(Voice Who){return Who==Voice::Anton || Who==Voice::Bpanchik;}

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

// Мотор на площадке набирает обороты. Шум винта отражается от двух
// стен ангара, левое ухо слышит второе отражение позже. Фон на 12 кГц.
inline Pcm Hangar(Phase P,int Span)
{
    Pcm Out(2*Ms*Span);
    const int Seed=4721*int(P);
    Air Fan,Wind;
    double Rotor=0.,LastL=0.,LastR=0.;
    constexpr int Step=4;
    std::array<double,48*Ms/Step> Echo{};
    for (int I=6*Ms;I<(Span-6)*Ms;I+=Step)
    {
        const double Thrust=P==Phase::Entry ? Soft(I-975*Ms,2961*Ms)*Soft(Span*Ms-I,2900*Ms):
            P==Phase::Find ? .36:P==Phase::Answer ? .47*Soft(I-2331*Ms,6070*Ms):.08;
        Rotor+=Step*Tau*(23.+8.*Thrust)/Rate;
        const double Wash=Fan.Band(Noise(Seed+I),.009,.16);
        const double Airflow=Wind.Band(Noise(8311-Seed-I),.027,.38);
        const double Motor=(.32+Thrust)*(680.*std::sin(4.*Rotor)+289.*std::sin(8.*Rotor)+
            472.*std::sin(2.*Rotor)+(1430.+470.*std::sin(Rotor))*Wash);
        const int Slot=I/Step%int(Echo.size());
        const double Early=Echo[(Slot+21*Ms/Step)%Echo.size()],Late=Echo[Slot];
        Echo[Slot]=Motor;
        const double Gate=Soft(I-6*Ms,57*Ms)*Soft((Span-6)*Ms-I,137*Ms);
        const double L=Gate*(.57*Motor+.41*Late+398.*Airflow);
        const double R=Gate*(Motor+.25*Early+224.*Airflow);
        for (int N=0;N<Step;++N)
        {
            const int At=2*(I+N);
            Out[At]=MixPcm(0,LastL+(L-LastL)*N/Step);
            Out[At+1]=MixPcm(0,LastR+(R-LastR)*N/Step);
        }
        LastL=L;LastR=R;
    }
    return Out;
}

// Шумоподавитель закрывается по мере настройки канала. Не обрезаем
// реплики под длину механических эффектов. В эфире шум идёт по тем же окнам.
inline void SignalNoise(Pcm& Out,int At,int Span,int Error)
{
    Air Speaker,Flicker;
    const double Floor=Error==0 ? 493.:Error==1 ? 2730.:4930.;
    for (int I=0;I<Span*Ms;++I)
    {
        const double Press=Soft(104*Ms-I,71*Ms)+Soft(I-(Span-103)*Ms,45*Ms);
        const double Fade=Soft(I,9*Ms)*Soft(Span*Ms-I,38*Ms);
        const double Crack=std::abs(Flicker.Band(Noise(I-7113+At),.0003,.003));
        const double Static=Speaker.Band(Noise(I+17113-43*At),.07,.58);
        const double Level=Fade*Static*(Floor*(.75+9.*Crack)+3180.*Press);
        const int N=2*(At*Ms+I);
        Out[N]=MixPcm(Out[N],.63*Level);
        Out[N+1]=MixPcm(Out[N+1],Level);
    }
}

// Костяшки Утюга по стойке. Глухой удар, звон незатянутой шайбы,
// короткое отражение. Последний хвост стихает за 40 мс до открытия окна.
inline void Knock(Pcm& Out,int At,double Gain)
{
    static const auto Post=[]{
        std::array<float,160*Ms> Ring{};
        using PosadkaEncore::Detail::Strike;
        Strike(Ring,0,126.,.034,6210.);
        Strike(Ring,0,309.,.027,3410.);
        Strike(Ring,6*Ms,717.,.013,1530.);
        Strike(Ring,19*Ms,2524.,.016,1340.);
        return Ring;
    }();
    Cafe::Place(Out,At,160,-.64,[=](int I)
    {
        const double Palm=2470.*Noise(31*At+I)*Soft(8*Ms-I,8*Ms);
        return Gain*(Palm+Post[I]+(I>=26*Ms ? .22*Post[I-26*Ms]:0.));
    });
}

inline void Tune(Pcm& Out,const Take& V)
{
    // Поворот ручки начинается на 0,24, фиксация канала на 0,56.
    Rustle(Out,241,317,.48,.47);
    Tap(Out,560,.43,.52,368.);
    SignalNoise(Out,568,2323,std::abs(V.Band-V.Code));
    if (V.Band==V.Code)
    {
        Knock(Out,FirstMs,1.07);
        Knock(Out,SecondMs,.94);
    }
}

inline void SwitchOn(Pcm& Out,int Pick)
{
    if (Pick==1)
    {
        Tap(Out,PressMs,.58,.73,513.,true);
        Tap(Out,PressMs+41,.57,.36,189.);
        SignalNoise(Out,PressMs+80,492,0);
        return;
    }
    // Вибрация телефона передаётся через стол слева.
    Tap(Out,PressMs,-.53,.42,917.);
    Cafe::Place(Out,PressMs+32,158,-.63,[Rotor=0.,Motor=Air{}](int I) mutable
    {
        const double Run=Soft(I,21*Ms)*Soft(158*Ms-I,97*Ms);
        Rotor+=Tau*(96.+91.*Run)/Rate;
        return Run*(2310.*std::sin(Rotor)+884.*std::sin(2.*Rotor)+
            2630.*Motor.Band(Noise(134+I),.08,.46));
    });
    Rustle(Out,843,681,-.58,.58);
}
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    const int Span=SpanMs(V);
    if (!Span) return {};
    auto Out=Detail::Hangar(V.Now,Span);
    switch (V.Now)
    {
    case Phase::Entry:
        Rustle(Out,184,670,-.41,.74);
        Tap(Out,914,.63,.51,226.);
        Tap(Out,2*BeatMs+431,.29,.36,634.,true);
        break;
    case Phase::Listen:Tune(Out,V);break;
    case Phase::Miss:
        Tap(Out,78,.41,.32,362.);
        Rustle(Out,347,591,-.35,.72);
        break;
    case Phase::Find:
        Rustle(Out,304,512,.39,.36);
        break;
    case Phase::Answer:SwitchOn(Out,V.Pick);break;
    default:break;
    }
    // Между двумя строчками куплета передатчик не отпускают.
    for (int I=0;I<V.Parts();++I)
    {
        const auto Speaker=V.Say(I).Actor;
        if (!Remote(Speaker)) continue;
        const int First=I;
        while (I+1<V.Parts() && V.Say(I+1).Actor==Speaker) ++I;
        Detail::SignalNoise(Out,First*BeatMs+18,(I-First+1)*BeatMs-36,0);
    }
    return Out;
}
}
