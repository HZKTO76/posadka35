// №74. Связанная система самолёта, +X вперёд, +Y вправо, см.
// Внешние слои сначала повёрнуты на −90°, поэтому угол тангажа
// компонента после установки Yaw=90 действует как крен вокруг X.
#pragma once
#include "PosadkaBackwaterRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"

namespace PosadkaBackwater
{
using Site=PosadkaFirst::Point;
enum Prop { Cabin,Seat,PanelBox,Wheel,Harness,Clasp,Attitude,Warning,
            River,Banks,Pier,Plume,Streaks,Wing,RadioLamp,Sky,Headlights,NearDeck,FarDeck,Total };
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline double SeaTime(const Take& V)
{
    if (V.Now==Phase::Splash) return V.T;
    if (V.Now==Phase::After) return 4.8+V.T;
    if (V.Now==Phase::Review) return 14.4+V.T;
    if (V.Now==Phase::Brace) return V.T-1.45;
    if (V.Now==Phase::Final) return V.T-3.85;
    return -3.85;
}
inline double Apparent(const Take& V)
{
    const auto T=SeaTime(V);
    return T<.12 ? V.Roll:V.Roll+std::sin((T-.12)*12.)*6.1*std::exp(-1.3*(T-.12))
        +2.16*PosadkaFace::Ramp(float(T),.72f,2.8f);
}
inline double Height(const Take& V)
{
    const double T=SeaTime(V);
    double Z=0.;
    if (V.Now==Phase::Entry || V.Now==Phase::Course || V.Now==Phase::Turn) Z=450.;
    if (V.Now==Phase::Approach) Z=450.*(1.-PosadkaFace::Ramp(float(V.T),0.f,4.8f));
    if (T<.64) return Z+27.+(.64-T)*144.;
    return 3.+24.*std::exp(-1.82*(T-.64))*std::cos(7.3*(T-.64))+1.04*std::sin(2.17*(T-.64));
}
inline double Press(const Take& V)
{
    if (!V.Braced && V.Pick!=1) return 0.;
    if (V.PressAt<=0.) return 1.;
    return PosadkaFace::Ramp(float(SeaTime(V)+1.45-V.PressAt),0.f,.09f);
}
inline double Punch(const Take& V)
{
    using PosadkaFace::Beat;
    const float T=float(SeaTime(V));
    return .57*Beat(T,.12f,.18f,.24f,.48f)+Beat(T,.64f,.78f,.88f,1.31f)+.52*Beat(T,1.38f,1.51f,1.59f,2.06f);
}
inline double BeltAngle(const Take& V)
{
    return Punch(V)*(V.Pick==1 ? -6.:-21.);
}
// Две части настила уходят под крыло последовательно. Соседнюю секцию
// кромка задевает на 152 см пути позже, после первого треска в 120 мс.
inline constexpr double Edge=-617.,Top=142.,Speed=1770.;
inline double Split(double T,int I)
{
    const double D=T-.12-(I==FarDeck ? 152./Speed:0.);
    return D<=0. ? 0.:1.-std::exp(-8.*D);
}
inline double Pitch(const Take& V,int I)
{
    if (I==Attitude || I==Banks || I==Headlights || I==Sky || I==River || I==Pier) return Apparent(V);
    if (I==NearDeck || I==FarDeck)
        return Apparent(V)-(I==NearDeck ? 26.:18.)*Split(SeaTime(V),I);
    if (I==Wheel) return -.94*V.Roll-3.6*Punch(V);
    if (I==Harness) return BeltAngle(V);
    if (I==Wing) return 2.91*Punch(V)-2.4*PosadkaFace::Ramp(float(SeaTime(V)),.12f,.43f);
    return 0.;
}
inline double Turn(const Take&,int I)
{
    return I==Wheel || I==Attitude || I==Banks || I==Headlights || I==Sky || I==River ||
           I==Pier || I==NearDeck || I==FarDeck ? 90.:0.;
}
inline Site Place(const Take& V,int I)
{
    const double T=SeaTime(V);
    switch (I)
    {
    case Wheel:return {46.,0.,82.};
    case Harness:return {19.,0.,72.};
    case Clasp:return {25.3,2.1,75.4-1.07*Press(V)};
    case Warning:return {26.,-4.,75.7};
    case Attitude:return {60.9,0.,92.};
    case Banks:case Headlights:case Sky:case River:case Pier:case NearDeck:case FarDeck:
    {
        // Перед касанием декорации проходят под бортом. По воде скорость
        // гасится сопротивлением, остаётся медленная качка у причала.
        const double Run=T<.64 ? (.12-T)*Speed:-920.4-1460.*(1.-std::exp(-1.21*(T-.64)));
        const double A=Apparent(V)*.017453292519943295;
        // Вода движется без смены фазы на стыке выравнивания и снижения.
        // Время свободного управления сохраняется в смещении каждого гребня.
        const double Before=V.Clock-std::max(0.,T+3.85);
        const double WaterX=Run-Speed*Before;
        if (I==NearDeck || I==FarDeck)
        {
            const double U=Split(T,I),Z=Top-Height(V)-U*U*47.;
            return {Run+U*U*(I==NearDeck ? 22.:47.),
                    Edge*std::cos(A)-Z*std::sin(A),Edge*std::sin(A)+Z*std::cos(A)};
        }
        const double ShoreRun=V.Now<Phase::Final ? 912.-835.*std::min(1.,V.Clock/10.4):77.+.13*(Run-7026.9);
        const double L=I==Pier ? Run:I==River ? std::remainder(WaterX,1800.):ShoreRun;
        return {L,Height(V)*std::sin(A),-Height(V)*std::cos(A)};
    }
    case Wing:return {-14.,-44.,51.};
    case Plume:
    {
        const double D=T-.64;
        return {93.-197.*D,-102.-88.*D,-6.+392.*D-262.*D*D};
    }
    case Streaks:return {0.,0.,-8.2*(1.-std::exp(-.38*std::max(0.,T-1.13)))};
    case RadioLamp:return {61.1,32.,90.};
    default:return {};
    }
}
inline bool Visible(const Take& V,int I)
{
    const auto D=SeaTime(V);
    if (I==Headlights)
    {
        const double Blink=std::fmod(V.Clock+.16,1.4);
        return V.Mechanic && !((Blink>.32 && Blink<.47) || (Blink>.62 && Blink<.81));
    }
    if (I==Warning) return V.Window() && !V.Braced;
    if (I==Plume) return D>=.64 && D<2.37;
    if (I==Streaks) return D>=.95;
    if (I==Pier || I==NearDeck || I==FarDeck) return D> -3.85;
    if (I==RadioLamp) return V.Audible() && V.Say().Actor==Voice::Tsarev;
    return I>=0 && I<Total;
}
inline float Dimmer(const Take& V,int I)
{
    const float T=float(SeaTime(V));
    if (I==4) return Visible(V,Warning) ? 1.f:0.f;
    if (I==5) return Visible(V,RadioLamp) ? 1.f:.12f;
    if (I==7) return 1.f-.69f*PosadkaFace::Beat(T,.64f,.78f,1.1f,2.37f);
    if (I==1 || I==3) return T<.12f ? 1.f:T<.64f ? .4f:
        .06f+.69f*PosadkaFace::Beat(T,1.16f,1.21f,1.38f,1.51f);
    return 1.f;
}
}
