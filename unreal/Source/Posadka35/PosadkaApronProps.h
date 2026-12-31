// №73. Царёв смотрит на полосу вдоль +X, ближайший левый выход ведёт к −Y.
#pragma once
#include "PosadkaApronRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"

namespace PosadkaApron
{
using Site=PosadkaFirst::Point;
enum Prop {Field,Desk,Controls,Phones,Gate,Button,Lamp,Pointer,Level,GuideLamp,Total};
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}

inline float Flash(const Take& V)
{
    if (V.Now!=Phase::Call) return 0.f;
    const float D=float(V.T);
    return PosadkaFace::Beat(D,2.712f,2.72f,2.761f,2.83f)
        +.79f*PosadkaFace::Beat(D,2.862f,2.87f,2.911f,2.98f)
        +.93f*PosadkaFace::Beat(D,3.012f,3.02f,3.061f,3.13f);
}
inline double Pitch(const Take& V,int I)
{
    if (I!=Pointer) return 0.;
    const double Dest=V.Side==1 ? -180.:V.Side==2 ? 0.:-90.;
    if (V.Now!=Phase::Turn) return Dest;
    // Мотор возвращает указатель через нижнее положение, без скачка вокруг оси.
    const double From=V.WasWrong && V.Right() ? -180.-Dest:-90.;
    return From+(Dest-From)*PosadkaFace::Ramp(float(V.T),.08f,.98f);
}
inline double Turn(const Take&,int I){return I==Pointer ? 90.:0.;}
inline Site Place(const Take& V,int I)
{
    switch (I)
    {
    case Button:
    {
        const double D=V.Now==Phase::Cut ? PosadkaFace::Beat(float(V.T),.18f,.25f,.46f,.64f):0.;
        return {43.,18.,104.7-D*.87};
    }
    case Lamp:return {51.,18.,103.64};
    case Pointer:return {185.,-83.,149.};
    case Level:return {57.,-3.,103.51};
    case GuideLamp:return {188.,V.Side==1 ? -136.:-30.,149.};
    default:return {};
    }
}
inline bool Visible(const Take& V,int I)
{
    if (I==Lamp) return V.Window();
    if (I==GuideLamp) return V.Side && V.Right() && (V.Now!=Phase::Turn || V.T>=.98);
    if (I==Level) return V.Now==Phase::Signal || (V.Now==Phase::Cut && V.T<.25);
    return I>=0 && I<Total;
}
inline float Dimmer(const Take& V,int I)
{
    if (I==7) return Flash(V);
    if (I==5) return V.Window() ? 1.f:.021f;
    if (I==6) return V.Audible() ? .78f:.11f;
    if (I==4) return V.Now==Phase::Turn || V.Now==Phase::Guide ? 1.f:.46f;
    return 1.f;
}
}
