// №61. Предметный звук в салоне. Двигатель и шины звучат у машины.
// Стерео PCM16 48 кГц. Утюг с камерой справа, Царёв за рулём слева.
#pragma once
#include "PosadkaCylinderCues.h"
#include "PosadkaSuiteSound.h"
#include "PosadkaSoundcheckSound.h"

namespace PosadkaCylinder::Foley
{
namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaSuite::Foley::Detail::Knock;
using PosadkaMarket::Foley::Detail::Tap;
using PosadkaSoundcheck::Foley::Detail::Click;
using PosadkaWard::Corridor::Fabric;

// Привод фокуса. При удачном захвате слышны две шторки, при промахе
// линза возвращается к упору без затвора. Обратная связь без голоса.
inline void Camera(Pcm& Out,int At,bool Kept)
{
    constexpr double Side=.63;
    const int Span=Kept ? 47:182;
    Place(Out,At,Span,Side,[=,Angle=0.,Teeth=Air{}](int N) mutable
    {
        const double Load=Soft(N,13*Ms)*Soft(Span*Ms-N,38*Ms);
        Angle+=Tau*(Kept ? 613.+760.*Load:353.+509.*Load)/Rate;
        return Load*(621.*std::sin(Angle)+251.*std::sin(2.*Angle)+
            1410.*Teeth.Band(Noise(7204+N),.31,.81));
    });
    if (Kept)
    {
        Click(Out,At+43,Side,6120.);
        Click(Out,At+101,Side,4490.);
        Tap(Out,At+119,Side,.21,221.);
    }
    else Click(Out,At+180,Side,1490.);
}

// Тяжёлый брелок прокатной машины. Касание стальной петли и короткое
// послезвучие ключа о пластиковую панель.
inline void Key(Pcm& Out,int At,double Pan)
{
    Tap(Out,At,Pan,.41,320.);
    Tap(Out,At+39,Pan,.24,817.,true);
    Tap(Out,At+103,Pan,.13,684.,true);
}
}

inline constexpr int SpanMs(Event E)
{
    return E==Event::Kept || E==Event::Missed ? 400:Part(E).Role==Voice::None ? 0:DurationMs;
}

inline std::vector<int16_t> Sound(Event E)
{
    using namespace Detail;
    Pcm Out(SpanMs(E)*Ms*2);
    switch (E)
    {
    case Event::Intro:
        Fabric(Out,24,831,.48,3760.);
        Click(Out,711,.61,5150.);
        break;
    case Event::Song:
        Knock(Out,0,.76);
        Knock(Out,800,.58);
        break;
    case Event::Own:
        Fabric(Out,106,581,-.6,3040.);
        Click(Out,312,-.47,4910.);
        Click(Out,356,-.47,2270.);
        break;
    case Event::Rent:
        Key(Out,39,-.4);
        Fabric(Out,376,458,-.51,3110.);
        break;
    case Event::Kept:case Event::Missed:Camera(Out,0,E==Event::Kept);break;
    case Event::Done:
        Fabric(Out,108,782,.48,3920.);
        Tap(Out,535,.42,.32,387.);
        break;
    case Event::Whole:
        Click(Out,116,.45,3720.);
        Fabric(Out,532,633,.57,3140.);
        break;
    case Event::Clip:
        Tap(Out,18,-.6,.28,345.);
        Fabric(Out,156,645,-.39,3510.);
        break;
    case Event::Vintage:
        Fabric(Out,34,491,-.28,3100.);
        Key(Out,512,-.42);
        break;
    case Event::Bad:
        Fabric(Out,11,531,.53,5630.);
        Tap(Out,227,.23,.38,241.);
        break;
    default:break;
    }
    return Out;
}
}
