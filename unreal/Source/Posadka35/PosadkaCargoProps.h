// №72. Координаты в см UE. Корпус, петли и обе клавиши движутся
// относительно одной оси. Открывается только крышка, купюры остаются на дне.
#pragma once
#include "PosadkaCargoRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"

namespace PosadkaCargo
{
using Site=PosadkaFirst::Point;
enum Prop {Hangar,Station,Radio,Trunk,Cover,LockL,LockR,Webbing,Alert,Total};
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline double Travel(const Take& V)
{
    if (V.Now==Phase::Entry) return 26.*(1.-PosadkaFace::Ramp(float(V.T),0.f,1.6f));
    if (V.Now==Phase::Alarm) return 134.*PosadkaFace::Ramp(float(V.T),0.f,1.6f);
    return 0.;
}
inline double Pitch(const Take& V,int I)
{
    if (I!=Cover) return 0.;
    const double K=V.Now==Phase::Close ? PosadkaFace::Ramp(float(V.T),.30f,1.45f):
        V.Now==Phase::Choose || V.Now==Phase::Entry ? 0.:1.;
    return -58.*(1.-K);
}
inline double Clip(const Take& V,int Side)
{
    if (V.Mask&Side) return 1.;
    if (V.Now!=Phase::Latch || V.Side!=Side) return 0.;
    return PosadkaFace::Ramp(float(V.T),.42f,.55f);
}
inline double StrapMotion(const Take& V)
{
    return V.Now==Phase::Close ? PosadkaFace::Ramp(float(V.T),2.8f,3.8f):0.;
}
inline double Turn(const Take& V,int I){return I==Webbing ? (V.Strap==1 ? 6.:-23.)*StrapMotion(V):0.;}
inline Site Place(const Take& V,int I)
{
    const double X=59.+Travel(V);
    switch (I)
    {
    case Trunk:return {X,0.,100.};
    case Cover:return {X+17.,0.,111.};
    case LockL:case LockR:
        return {X-19.,I==LockL ? -15.:15.,111.89-1.01*Clip(V,I==LockL ? 1:2)};
    case Webbing:
    {
        const double K=StrapMotion(V);
        return {59.+(V.Strap==1 ? -10.:72.)*K,-42.-(V.Strap==1 ? 80.:12.)*K,100.+17.*K};
    }
    case Radio:return {54.,40.,100.};
    case Alert:return {87.,-68.,126.};
    default:return {};
    }
}
inline bool Visible(const Take& V,int I)
{
    if (I>=Trunk && I<=LockR) return V.Now==Phase::Entry || V.Now==Phase::Choose ||
        V.Now==Phase::Close || V.Now==Phase::Locks || V.Now==Phase::Latch || (V.Now==Phase::Alarm && V.T<1.6);
    if (I==Webbing) return V.Now==Phase::Entry || V.Now==Phase::Choose || (V.Now==Phase::Close && V.T<3.8);
    if (I==Alert) return V.Window();
    return I>=0 && I<Total;
}
inline float Flash(const Take& V)
{
    return V.Now==Phase::After ? PosadkaFace::Beat(float(V.T),2.712f,2.72f,2.761f,2.83f):0.f;
}
inline float Dimmer(const Take& V,int I)
{
    if (I==5) return Visible(V,Alert) ? 1.f:.028f;
    if (I==6) return V.Say().Actor==Voice::Tsarev || V.Say().Actor==Voice::Bpanchik ? .91f:.23f;
    if (I==7) return Flash(V);
    return 1.f;
}
}
