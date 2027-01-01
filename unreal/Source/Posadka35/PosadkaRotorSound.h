// №88. Воздух у площадки, вибрация закрытой кабины и служебная связь.
// Стерео PCM16 48 кГц. Время несущего винта совпадает с часами сцены.
#pragma once
#include "PosadkaRotorRun.h"
#include "PosadkaRotorCraftPose.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaRotor::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5),WashMs=Take::WashSeconds*1000;
inline constexpr double RevHz=5.2,Blades=3.,PassHz=RevHz*Blades;
static_assert(BeatMs==3000);
inline int SpanMs(const Take& V)
{
    return V.Waiting() ? WashMs:V.Parts()*BeatMs;
}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaOpenAir::Foley::Detail::MixPcm;
using PosadkaOpenAir::Foley::Detail::Tap;
using PosadkaOpenAir::Foley::Detail::Rustle;

// За 25 секунд оба вала делают целое число оборотов. Отсчёт фазы
// от Clock сохраняет дробный оборот при повторе шестисекундной очереди.
inline Pcm Bed(int Span,double Clock,bool Outside,double Load)
{
    const double Start=std::fmod(Clock,25.);
    const int Seed=int(std::lround(Start*Rate));
    Pcm Out(96*Span);
    Air Vortex,Left,Right,Frame;
    double LastL=0.,LastR=0.;
    constexpr int Step=6;
    for (int I=3*Ms;I<(Span-4)*Ms;I+=Step)
    {
        const double Angle=Tau*RevHz*(Start+double(I)/Rate);
        const double Pass=Angle*Blades;
        // Вихрь проходит мачту тремя короткими фронтами за оборот.
        // Перепад давления передаётся через раму даже за закрытым стеклом.
        const double Wake=std::max(0.,std::cos(Pass));
        const double Pulse=Wake*Wake*Wake*Wake;
        const double Pressure=Pulse*(1.+.083*std::sin(Angle));
        const double Wash=Vortex.Band(Noise(Seed+I),.012,.35);
        const double Roll=Frame.Band(Noise(Seed+I+5891),.001,.065);
        const double Hub=Load*(192.*std::sin(3.*Pass)+142.*std::sin(5.*Pass)+
            Pressure*(542.*std::sin(7.*Pass)+1910.*Wash)+732.*Roll);
        const double Tail=std::sin(Angle*Craft::Ratio*2.);
        const double Gear=std::sin(Angle*126.+.17*Wash);
        const double FrameSound=Outside ? .82*Hub+121.*Tail+61.*Gear:Hub+54.*Tail+93.*Gear;
        const double Wind=(Outside ? 922.:324.)*(.8+1.45*Pressure);
        const double AirL=Left.Band(Noise(Seed+I-27941),.043,Outside ? .86:.32);
        const double AirR=Right.Band(Noise(Seed+I+37317),.043,Outside ? .86:.32);
        const double Fade=Soft(I-3*Ms,7*Ms)*Soft((Span-4)*Ms-I,9*Ms);
        const double L=Fade*(FrameSound+Wind*AirL);
        const double R=Fade*(FrameSound+Wind*AirR+41.*Wash-32.*Tail);
        for (int K=0;K<Step;++K)
        {
            Out[2*(I+K)]=MixPcm(0,LastL+(L-LastL)*K/Step);
            Out[2*(I+K)+1]=MixPcm(0,LastR+(R-LastR)*K/Step);
        }
        LastL=L;LastR=R;
    }
    return Out;
}

// Шумоподавитель открывается в начале каждого ответа с катера.
inline void Squelch(Pcm& Out,int At)
{
    Place(Out,At+9,149,-.06,[=,Radio=Air{}](int I) mutable
    {
        const double Gain=Soft(I,4*Ms)*Soft(149*Ms-I,102*Ms);
        return 1130.*Gain*Radio.Band(Noise(At*Ms+451-I),.067,.58);
    });
}
}

// Нажатие тангенты подтверждает выход на связь при любом исходе.
// Если машину сносило, слышен ещё и короткий дребезг крепления.
inline Detail::Pcm Response(bool Smooth)
{
    using namespace Detail;
    Pcm Out(96*462);
    Tap(Out,6,-.18,.27,431.);
    Tap(Out,47,-.12,.15,823.);
    if (!Smooth)
    {
        Tap(Out,112,.38,.23,161.,true);
        Tap(Out,168,.42,.14,127.);
    }
    return Out;
}

inline Detail::Pcm Sound(const Take& V)
{
    using namespace Detail;
    const int Span=SpanMs(V);
    if (!Span) return {};
    const bool Pass=V.Now==Phase::Cruise || (V.Now==Phase::After && V.Pick==2);
    auto Out=Bed(Span,V.Clock,V.Now==Phase::Entry,Pass ? 1.22:V.Now==Phase::Board ? .84:1.);
    if (V.Now==Phase::Board)
    {
        // Шорох ремня и короткий контакт язычка с замком справа.
        Rustle(Out,4340,673,.48,.64);
        Tap(Out,5080,.46,.29,773.,true);
        Tap(Out,5130,.47,.15,167.);
    }
    if (V.Now==Phase::Call && !V.Smooth)
        Rustle(Out,586,402,.36,.49);
    for (int I=0;I<V.Parts();++I)
        if (V.Say(I).Actor==Voice::Roma) Squelch(Out,I*BeatMs);
    return Out;
}
}
