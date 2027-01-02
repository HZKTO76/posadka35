// №76. Система координат пульта в см UE. Царёв смотрит вдоль +X,
// поэтому первая клавиша со стороны −Y, вторая справа.
#pragma once
#include "PosadkaSilenceRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"
#include <array>
#include <cmath>

namespace PosadkaSilence
{
using Site=PosadkaFirst::Point;
enum Prop {Garage,Desk,Memorial,Headset,Phone,Tow,KeyOne,KeyTwo,LampOne,LampTwo,Fader,Plug,Total};
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline bool Pulling(const Take& V){return V.Pick==2 && (V.Now==Phase::After || V.Now==Phase::Review);}
inline float PullTime(const Take& V){return V.Now==Phase::Review ? 10.f:float(V.T-Seconds);}
inline float Unseat(const Take& V)
{
    if (!Pulling(V)) return 0.f;
    // Кончик штекера покидает контакт на звуковом срезе 350 мс.
    return PosadkaFace::Ramp(PullTime(V),.20f,.50f);
}
inline float Withdraw(const Take& V)
{
    return Pulling(V) ? PosadkaFace::Ramp(PullTime(V),.36f,.77f):0.f;
}
inline bool Live(const Take& V)
{
    return !(Pulling(V) && PullTime(V)>=.35f) &&
        !(V.Pick==3 && !V.MixWithFather() && (V.Now==Phase::Review || (V.Now==Phase::After && V.Part()==3)));
}
inline float Press(const Take& V,int Channel)
{
    if (V.Now!=Phase::Listen || V.Monitor!=Channel) return 0.f;
    return PosadkaFace::Beat(float(V.T),.075f,.13f,.21f,.29f);
}
inline Site Place(const Take& V,int I)
{
    switch (I)
    {
    case KeyOne:case KeyTwo:
        return {45.,I==KeyOne ? -15.:15.,105.28-.42*Press(V,I-KeyOne+1)};
    case LampOne:case LampTwo:return {53.,I==LampOne ? -15.:15.,105.36};
    case Fader:return {57.-13.*V.Fade,0.,105.};
    case Plug:return {92.+7.*Unseat(V)+5.*Withdraw(V),18.+8.*Withdraw(V),112.};
    case Memorial:return {56.,48.,100.};
    case Phone:return {72.,46.,100.43};
    case Headset:return {4.,-7.,0.};
    default:return {};
    }
}
inline double Pitch(const Take&,int I){return I==Phone ? 90.:0.;}
inline double Turn(const Take&,int I){return I==Phone ? -16.:0.;}
inline bool Visible(const Take& V,int I)
{
    if (I==Phone) return V.Mechanic;
    if (I==Tow) return V.Towed;
    if (I==LampOne || I==LampTwo)
    {
        const int N=I-LampOne+1;
        if (V.Now==Phase::Listen) return V.Monitor==N;
        return V.Now>=Phase::Quiet && Live(V) && N!=V.Motor;
    }
    return I>=0 && I<Total;
}
template<class Lamp> inline constexpr auto Lights()
{
    return std::array<Lamp,9>{{
        {{65.,-72.,266.},.47f,.70f,1.f,1250.f,468.f,false},
        {{65.,72.,266.},1.f,.59f,.29f,1120.f,426.f,false},
        {{-216.,-127.,222.},1.f,.43f,.17f,753.f,398.f,false},
        {{-64.,138.,216.},.41f,.67f,1.f,736.f,350.f,false},
        {{213.,-18.,187.},.29f,.55f,1.f,795.f,324.f,false},
        {{67.,-49.,173.},1.f,.75f,.52f,162.f,181.f,false},
        {{53.,-15.,109.},.16f,.92f,1.f,1.61f,16.f,false},
        {{53.,15.,109.},1.f,.28f,.09f,1.61f,16.f,false},
        {{89.,18.,119.},1.f,.12f,.03f,2.35f,24.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    if (I==8) return Live(V) ? .74f:0.f;
    if (I!=6 && I!=7) return 1.f;
    if (!Visible(V,LampOne+I-6)) return .018f;
    if (V.Now==Phase::Listen && V.Monitor==V.Motor)
        return float((1.-V.Fade)*(.69+.20*std::sin(34.*V.Clock)));
    if (V.Now!=Phase::Quiet) return .81f;
    const float T=float(V.T);
    const auto Tap=[&](float A){return PosadkaFace::Beat(T,A-.03f,A,A+.04f,A+.26f);};
    return .27f+.72f*(Tap(.425f)+Tap(.825f)+Tap(1.56f));
}
}
