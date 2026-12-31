// №67. Ночная сходка, звуки в стерео PCM16 LR 48 кГц.
// Инструмент в руках, пневма и толпа. Никакой имитации слов вместо актёров.
#pragma once
#include "PosadkaMeetRun.h"
#include "PosadkaSpotSound.h"
#include "PosadkaOpenAirSound.h"

namespace PosadkaMeet::Foley
{
inline constexpr int BeatMs=int(Seconds*1000.+.5);
static_assert(BeatMs==2400);
namespace Detail
{
namespace Yard=PosadkaOpenAir::Foley::Detail;
using PosadkaCafe::WindowSound::Air;
using PosadkaCafe::WindowSound::Ms;
using PosadkaCafe::WindowSound::Noise;
using PosadkaCafe::WindowSound::Pcm;
using PosadkaCafe::WindowSound::Place;
using PosadkaCafe::WindowSound::Rate;
using PosadkaCafe::WindowSound::Soft;
using PosadkaCafe::WindowSound::Tau;
using PosadkaSpot::Foley::Detail::Valve;
using Yard::Tap;
using Yard::Rustle;
using Yard::Hands;

// Нагружаем компрессор и оставляем короткий выбег после отсечки.
// Сброс из подушек даёт другую подсказку на слух — выдох вместо гудения.
inline void Intake(Pcm& Out,int At,int Span,double Side,double Level)
{
    Place(Out,At,Span,Side,[=,Shaft=0.,Filter=Air{}](int I) mutable
    {
        const double Peak=Soft(I,51*Ms)*Soft(Span*Ms-I,77*Ms);
        Shaft+=Tau*(38.+45.*Peak+1.2*std::sin(.00124*I))/Rate;
        const double Hiss=Filter.Band(Noise(I+31*At),.03,.48);
        const double Stroke=std::max(0.,std::sin(Shaft+.64)-.31);
        return Level*Peak*(1820.*std::sin(Shaft)+974.*std::sin(Shaft*3.04)+
            (1510.+6800.*Stroke)*Hiss);
    });
}

inline int StrokeMs(const Take& V)
{
    const double Travel=std::abs(double(V.Target)-V.DropMm());
    if (!std::isfinite(Travel) || Travel<.0001) return 0;
    return 280+int(std::lround(std::min(55.,Travel)*7.));
}

inline Pcm ValveCue(const Take& V)
{
    const int Span=StrokeMs(V);
    if (!Span) return {};
    Pcm Out(Span*96);
    constexpr double Side=-.18;
    if (V.Target>V.DropMm()) Valve(Out,7,Span-54,Side,1.33);
    else
    {
        Valve(Out,7,Span/2,Side,.34);
        Intake(Out,18,Span-49,Side,1.);
    }
    return Out;
}

// На правой стороне площадки сдаёт кронштейн. Сначала металл щёлкает,
// затем нижняя кромка касается покрытия и остаток давления уходит в воздух.
inline void Bracket(Pcm& Out,int At)
{
    Tap(Out,At,.57,.94,943.,true);
    Tap(Out,At+114,.58,.99,87.);
    Tap(Out,At+218,.57,.43,142.);
    Valve(Out,At+136,811,.56,.83);
    Rustle(Out,At+963,497,.75,.87);
}

inline void Idle(Pcm& Out)
{
    Place(Out,26,1849,-.57,[Angle=0.,Road=Air{}](int I) mutable
    {
        const double Load=Soft(I,217*Ms)*Soft(1284*Ms-I,630*Ms);
        Angle+=Tau*(27.2+17.*Load)/Rate;
        return Soft(I,41*Ms)*Soft(1849*Ms-I,413*Ms)*
            (1103.*std::sin(Angle*2.)+489.*std::sin(Angle*3.)+
             2560.*Road.Band(Noise(I+2731),.008,.09));
    });
}
}

inline int SpanMs(const Take& V)
{
    return V.Now==Phase::Dial ? Detail::StrokeMs(V):V.Parts()*BeatMs;
}

inline std::vector<int16_t> Sound(const Take& V)
{
    using namespace Detail;
    using Crowd=PosadkaOpenAir::Phase;
    if (V.Now==Phase::Dial) return ValveCue(V);
    const int Span=SpanMs(V);
    if (!Span) return {};
    // Слева Читырка и судья. Бпанчик и соперники справа.
    const auto Group=V.Now==Phase::Entry ? Crowd::Entrance:V.Now==Phase::Miss ? Crowd::Miss:
        V.Now==Phase::Mark ? Crowd::Drop:V.Now==Phase::Kin ? Crowd::Offer:Crowd::Answer;
    auto Out=Yard::Rows(Group,Span);
    switch (V.Now)
    {
    case Phase::Entry:
        Idle(Out);
        Hands(Out,1176,13,56);
        Valve(Out,BeatMs+1190,785,.57,.74);
        Yard::Shoes(Out,2*BeatMs+1133,-.39,.62);
        Tap(Out,3*BeatMs+962,.17,.37,631.,true);
        break;
    case Phase::Miss:
        Tap(Out,76,.17,.57,765.,true);
        if (V.Error==3) Tap(Out,267,.16,.36,539.,true);
        Rustle(Out,572,413,-.41,.56);
        break;
    case Phase::Mark:
        Tap(Out,81,.17,.52,718.,true);
        if (V.Measured) Hands(Out,1153,17,44);
        Bracket(Out,BeatMs-318);
        break;
    case Phase::Answer:
        if (V.Pick==1)
        {
            Yard::Shoes(Out,53,.24,.86);
            Tap(Out,1145,.58,.73,615.,true);
            Tap(Out,1348,.56,.47,315.,true);
            Intake(Out,BeatMs+572,1245,.57,.67);
            Hands(Out,2*BeatMs+524,23,45);
        }
        else if (V.Pick==2)
        {
            Hands(Out,70,49,32);
            Tap(Out,BeatMs+716,-.29,.33,1581.,true);
            Rustle(Out,BeatMs+970,614,-.09,.57);
        }
        else if (V.Pick==3)
        {
            // Знак у ворот. Два удара остаются в записи стрима для №68.
            for (int At:{3687,4487})
            {
                Tap(Out,At,.41,.76,127.,true);
                Tap(Out,At+38,-.37,.18,197.,true);
            }
            Intake(Out,2*BeatMs+127,1191,.57,.76);
            Hands(Out,2*BeatMs+533,23,51);
        }
        break;
    case Phase::Kin:
        Yard::Shoes(Out,191,.45,.72);
        Rustle(Out,BeatMs+791,613,.17,.74);
        Hands(Out,3*BeatMs+628,19,64);
        break;
    default:break;
    }
    return Out;
}
}
