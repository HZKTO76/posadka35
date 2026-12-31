// №71. Аналоговая радиостанция в проходной. Переключатель имеет три
// фиксированных положения. Шкала и палец следуют за той же осью.
#pragma once
#include "PosadkaRelayRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"

namespace PosadkaRelay
{
using Site=PosadkaFirst::Point;
enum Prop {Hangar,Desk,Office,Console,Phone,Wheel,Button,BandGlow,Meter,Lamp,RecordLamp,Total};
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline bool Sent(const Take& V){return V.Now==Phase::Answer && V.T+.000001>=.35;}
inline bool Carrier(const Take& V)
{
    return V.Now==Phase::Find || V.Now==Phase::Choose || V.Now==Phase::Answer ||
        (V.Now==Phase::Listen && V.Band==V.Code && V.T+.000001>=.56);
}
inline float Press(const Take& V)
{
    return V.Now==Phase::Answer && V.Pick==1 ? PosadkaFace::Beat(float(V.T),.24f,.35f,1.2f,1.37f):0.f;
}
inline double Tuning(const Take& V)
{
    const double From=V.LastBand ? V.LastBand:2.,To=V.Band ? V.Band:2.;
    const double D=V.Now==Phase::Miss ? V.Heard+V.T:V.T;
    return V.Now==Phase::Listen || V.Now==Phase::Miss ?
        From+(To-From)*PosadkaFace::Ramp(float(D),.24f,.56f):To;
}
inline double Rotation(const Take& V,int I){return I==Wheel ? 48.*(Tuning(V)-2.):0.;}
inline Site Place(const Take& V,int I)
{
    switch (I)
    {
    case Desk:return {58.,0.,0.};
    case Phone:return {0.,30.,11.};
    case Wheel:return {49.,-31.,105.};
    case Lamp:case Button:return {49.,-17.,105.53-.56*Press(V)};
    case RecordLamp:return {49.,21.,108.01};
    case BandGlow:return {63.,-31.+8.*(Tuning(V)-2.),105.18};
    case Meter:
    {
        const double H=Carrier(V) ? .82+.12*std::sin(17.*V.Clock)*std::cos(5.2*V.Clock):
            .16+.06*std::sin(29.*V.Clock);
        return {73.,-41.+20.*H,105.28};
    }
    default:return {};
    }
}
inline bool Visible(const Take& V,int I)
{
    if (I==Lamp) return V.Pick==1 && Sent(V);
    if (I==RecordLamp) return V.Pick==2 && Sent(V);
    return I>=0 && I<Total;
}
inline float Dimmer(const Take& V,int I)
{
    if (I==6) return Carrier(V) ? .93f:.21f;
    if (I==7) return .09f+.91f*PosadkaFace::Beat(float(std::fmod(V.Clock,1.67)),.02f,.11f,.17f,.53f);
    if (I==8) return Visible(V,Lamp) ? 1.f:.03f;
    if (I==9) return Visible(V,RecordLamp) ? 1.f:.04f;
    return 1.f;
}
}
