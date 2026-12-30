// №37. Вокзал, кипятильник и чек. Стерео PCM16, 48 кГц.
// Хлопки Каспера синхронны с действием даже при отсутствии мастера.
#pragma once
#include "PosadkaWarmRun.h"
#include "PosadkaDebtSound.h"
#include "PosadkaShiftSound.h"
#include "PosadkaDeliverySound.h"
#include "PosadkaSpotSound.h"

namespace PosadkaWarm::Foley
{
inline constexpr int CueMs(Event Cue,int I)
{
    if (I<0 || I>1) return -1;
    return Cue==Event::Beat ? 1000+1500*I:Cue==Event::Cancel ? 800+800*I:-1;
}

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaShift::Foley::Detail::Spoon;
using PosadkaShift::Foley::Detail::Thump;
using PosadkaShift::Foley::Detail::Receipt;

inline void Vent(Pcm& Out,int Duration)
{
    Place(Out,17,Duration-40,.45,[=,Fan=Air{}](int N) mutable
    {
        const auto Hum=Tau*49.83*N/Rate;
        return Soft(N,73*Ms)*Soft((Duration-40)*Ms-N,217*Ms)*
            (422.*std::sin(Hum)+306.*std::sin(2.04*Hum)+1840.*Fan.Band(Noise(308+N),.013,.14));
    });
}

inline Pcm Train()
{
    using namespace PosadkaDebt;
    Pcm Out(2*3200*Ms),Rail(2*WorkshopAudio::Frames);
    // Тот же гудок и отражение от пакгауза, которые Каспер слышал в №2.
    WorkshopAudio::Horn(Rail);
    for (int N=0;N<2060*Ms*2;++N) Out[N+645*Ms*2]=Add(0,.71*Rail[N+2700*Ms*2]);
    Vent(Out,3200);
    for (int I=0;I<4;++I)
    {
        const double Side=.71-.46*I;
        Thump(Out,143+725*I,Side,.62);
        Thump(Out,291+725*I,Side,.41);
    }
    return Out;
}

inline Pcm Pour()
{
    Pcm Out(2*3600*Ms);
    // Клапан закрылся, две капли, затем тишина для ответа Царёва.
    Vent(Out,1760);
    Spoon(Out,24,-.63,1.1);
    Place(Out,190,1290,-.38,[Jet=Air{},AirColumn=0.](int N) mutable
    {
        const double Fill=double(N)/(1290*Ms);
        const double Splash=Jet.Band(Noise(N+73),.09,.55);
        AirColumn+=Tau*(670.+725.*Fill+188.*Splash)/Rate;
        return Soft(N,43*Ms)*Soft(1290*Ms-N,163*Ms)*(3890.*Splash+670.*std::sin(AirColumn));
    });
    for (int At:{1496,1624}) Place(Out,At,76,-.52,[](int N)
    {
        return 3980.*std::sin(.126*N+.00009*N*N)*std::exp(-N/693.);
    });
    return Out;
}

inline Pcm Cancel()
{
    Pcm Out(2*1800*Ms);
    Vent(Out,717);
    Thump(Out,97,-.41,.71);
    // Последний звонок отмечает закрытие окна. Хвост остаётся
    // слышимым при подстраховке, когда таймер не прерывает дубль.
    for (int I:{0,1})
        Place(Out,CueMs(Event::Cancel,I),173,.52,[I](int N)
        {
            const double T=double(N)/Rate,A=Tau*T;
            return (I ? 1.06:1.)*(8830.*std::sin(1792.*A)*std::exp(-T/.061)+
                4940.*std::sin(3741.*A)*std::exp(-T/.034)+3820.*Noise(N)*std::exp(-T/.007));
        });
    return Out;
}

inline Pcm Beat(const PosadkaSound::Master* Song)
{
    constexpr int Count=2750*Ms;
    Pcm Out(2*Count);
    if (Song && Song->Ready())
    {
        Song->OnTheBet(Out.data(),Count,10.);
        for (int I=0;I<Count;++I)
        {
            double Gain=.85*Soft(I-8*Ms,64*Ms)*Soft(Count-15*Ms-I,106*Ms);
            for (int J:{0,1})
            {
                const int D=I-CueMs(Event::Beat,J)*Ms;
                Gain*=D<0 ? Soft(-D-46*Ms,74*Ms):Soft(D-21*Ms,92*Ms);
            }
            for (int C:{0,1}) Out[2*I+C]=Add(0,Gain*Out[2*I+C]);
        }
    }
    for (int J:{0,1})
        PosadkaSpot::Foley::Detail::Clap(Out,CueMs(Event::Beat,J),J ? .59:-.57,1.24);
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue,const PosadkaSound::Master* Song=nullptr)
{
    using namespace Detail;
    switch (Cue)
    {
    case Event::Train:return Train();
    case Event::Tea:return Pour();
    case Event::Cancel:return Cancel();
    case Event::Beat:return Beat(Song);
    case Event::Miss:
    {
        Pcm Out(2*940*Ms);
        Thump(Out,16,.73,.93);
        Spoon(Out,140,.31,.81,true);
        Vent(Out,940);
        return Out;
    }
    case Event::Paper:
    {
        auto Out=PosadkaDelivery::Foley::Detail::Thermal();
        Out.resize(2*3200*Ms);
        Vent(Out,3200);
        Thump(Out,2010,.65,.74);
        return Out;
    }
    case Event::Pen:
    {
        auto Out=Receipt(true);
        Out.resize(2*3200*Ms);
        Vent(Out,3200);
        Thump(Out,2751,.53,.71);
        return Out;
    }
    case Event::Reveal:
    {
        auto Out=Receipt(false);
        Out.resize(2*3000*Ms);
        Vent(Out,3000);
        Spoon(Out,1364,-.71,.79);
        Spoon(Out,1543,-.71,.43,true);
        return Out;
    }
    default:return {};
    }
}
}
