// №36. Показ БПАН у ДК. Стерео PCM16, 48 кГц. Только Run использует r02.
#pragma once
#include "PosadkaSpotTiming.h"
#include "PosadkaMaster.h"
#include "PosadkaFamiliarSound.h"

namespace PosadkaSpot::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Material;
using PosadkaStarlet::Foley::Detail::Click;
using PosadkaFamiliar::Foley::Detail::StrikeBody;

// Соленоид открывается резко. С падением давления уходит свист струи.
inline void Valve(Pcm& Out,int At,int Span,double Pan,double Level)
{
    Click(Out,At,Pan,5300.*Level,Material().Latch);
    Place(Out,At+7,Span,Pan,[=,Jet=Air{},Bend=0.](int N) mutable
    {
        const double Pressure=1.-double(N)/(Span*Ms);
        const double Wind=Jet.Band(Noise(N+At*195),.09+.12*Pressure,.86);
        Bend+=Tau*(960.+1570.*Pressure+471.*Wind)/Rate;
        return Level*Soft(N,4*Ms)*Pressure*Pressure*(7850.*Wind+720.*std::sin(Bend));
    });
}

inline Pcm Pump(bool Stop)
{
    Pcm Out(2*(Stop ? 1600:2800)*Ms);
    if (!Stop)
    {
        // С дальнего ряда доносится неровный холостой ход.
        Place(Out,17,2720,-.73,[Motor=0.,Breeze=Air{}](int N) mutable
        {
            const double Load=Soft(N,247*Ms)*Soft(1440*Ms-N,584*Ms);
            Motor+=Tau*(26.5+28.*Load)/Rate;
            return Soft(N,169*Ms)*Soft(2720*Ms-N,417*Ms)*
                (683.*std::sin(Motor*2.)+391.*std::sin(Motor*3.)+
                    2630.*Breeze.Band(Noise(N+6313),.007,.084));
        });
        Click(Out,633,.23,5230.,Material().Latch);
    }
    const int Span=Stop ? 524:2030;
    Place(Out,Stop ? 9:648,Span,.54,[=,Phase=0.,Shell=Air{}](int N) mutable
    {
        const double Load=Stop ? Soft(Span*Ms-N,Span*Ms):Soft(N,377*Ms);
        Phase+=Tau*(24.+58.*Load+.87*std::sin(.0017*N))/Rate;
        const double Pulse=std::max(0.,std::sin(Phase)-.52);
        const double Rattle=Shell.Band(Noise(N+341),.049,.43);
        return Soft(N,11*Ms)*Soft(Span*Ms-N,84*Ms)*Load*
            (1130.*std::sin(Phase)+1340.*std::sin(3.*Phase)+Pulse*(2230.+9610.*Rattle));
    });
    Valve(Out,Stop ? 97:2141,Stop ? 732:386,.35,Stop ? 1.53:.76);
    if (Stop)
    {
        StrikeBody(Out,572,-.35,109.,1.14,false);
        StrikeBody(Out,819,-.28,121.,.42,false);
        Click(Out,1084,.53,4310.,Material().Sheet);
    }
    return Out;
}

// Неравные интервалы между касаниями ладоней и короткая отдача от фасада.
inline void Clap(Pcm& Out,int At,double Side,double Level)
{
    const int Seed=At*331;
    Place(Out,At,112,Side,[=,Palm=Air{},Slap=Air{}](int N) mutable
    {
        const double Hit=Noise(Seed+N);
        const double Cup=Palm.Band(Hit,.055,.23);
        const double Snap=Slap.Band(Hit,.21,.78);
        const int Gap=std::abs(N-286);
        return Level*(20400.*Cup+8100.*Snap)*(std::exp(-N/707.)+.57*std::exp(-Gap/138.));
    });
    Place(Out,At+72,103,-Side,[=,Wall=Air{}](int N) mutable
    {
        return Level*3980.*Wall.Band(Noise(Seed+N),.042,.37)*std::exp(-N/1060.);
    });
}

inline Pcm Show(const PosadkaSound::Master* Song)
{
    constexpr int Count=5500*Ms;
    Pcm Out(2*Count);
    if (Song && Song->Ready())
    {
        // Тот же дубль, что на балконе №29. Перед ответами приглушаем
        // дорожку, её позиция не сбрасывается между тремя сигналами.
        Song->OnTheBet(Out.data(),Count,10.);
        for (int I=0;I<Count;++I)
        {
            double Gain=.79*Soft(I-8*Ms,74*Ms)*Soft(Count-18*Ms-I,171*Ms);
            for (int J=0;J<3;++J)
            {
                const int Delta=I-CueMs(J)*Ms;
                Gain*=Delta<0 ? Soft(-Delta-54*Ms,89*Ms):Soft(Delta-17*Ms,138*Ms);
            }
            for (int Ch:{0,1}) Out[2*I+Ch]=Add(0,Gain*Out[2*I+Ch]);
        }
    }
    // Первый ряд слева, правый ряд, затем оба. Удары по крыше
    // задают точное время и в отсутствие мастера.
    Click(Out,55,.47,4440.,Material().Latch);
    for (int J=0;J<3;++J)
    {
        const int At=CueMs(J);
        const double Side=J==0 ? -.59:J==1 ? .59:0.;
        StrikeBody(Out,At,Side,137.,1.46,true);
        Clap(Out,At+9,Side,.82);
        StrikeBody(Out,At+56,-Side,161.,.48,true);
        Valve(Out,At+86,472,-Side,.83);
        Clap(Out,At+131,-.64,.76);
        Clap(Out,At+197,.73,.81);
        if (J==2)
        {
            Clap(Out,At+359,.61,1.07);
            Clap(Out,At+412,-.74,.94);
        }
    }
    return Out;
}

inline Pcm Ovation(bool Guest)
{
    Pcm Out(2*3400*Ms);
    // Для новичка аплодисменты идут волной к фотографу. Царёву
    // хлопают ближе, после чего дважды срабатывает затвор у барьера.
    const int People=Guest ? 14:7;
    for (int I=0;I<People;++I)
    {
        const double Side=1.76*I/(People-1)-.88;
        int At=41+(Guest ? 37*I:19*I)+int(31.*Noise(I+81));
        const int Interval=244+int(63.*Noise(I+74));
        const int Stop=(Guest ? 3070:2460)+int(124.*Noise(I+91));
        while (At<Stop)
        {
            const double Gain=(.77+.29*Noise(At))*Soft(Stop+119-At,624);
            Clap(Out,At,Side,Gain);
            At+=Interval+int(26.*Noise(571+At));
        }
    }
    const double Camera=Guest ? .67:-.64;
    for (int I=0;I<(Guest ? 1:2);++I)
    {
        const int At=Guest ? 2046:2297+I*547;
        // Фотограф оказывается у самого микрофона. Оставляем место
        // под обе шторки, не заглушая хлопки на дальней стороне.
        for (int N=-67*Ms;N<271*Ms;++N)
        {
            const double Mask=Soft(N+67*Ms,54*Ms)*Soft(271*Ms-N,132*Ms);
            for (int Ch:{0,1})
            {
                auto& V=Out[2*(At*Ms+N)+Ch];
                V=Add(0,V*(1.-.84*Mask));
            }
        }
        Click(Out,At,Camera,8610.,Material().Latch);
        Click(Out,At+21,Camera,4320.,Material().Steel);
        Click(Out,At+102,Camera,6590.,Material().Sheet);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue,const PosadkaSound::Master* Song=nullptr)
{
    switch (Cue)
    {
    case Event::Arrival:return Detail::Pump(false);
    case Event::Run:return Detail::Show(Song);
    case Event::Miss:return Detail::Pump(true);
    case Event::Guest:return Detail::Ovation(true);
    case Event::Owner:return Detail::Ovation(false);
    default:return {};
    }
}
}
