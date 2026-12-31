// №69. Перфоратор у ангара. Лампа показывает текущее гнездо,
// медная риска — требуемый номер, определённый на сходке.
#pragma once
#include "PosadkaAirliftRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"

namespace PosadkaAirlift
{
using Site=PosadkaFirst::Point;
enum Prop {Hangar,Desk,Equipment,Office,Packet,Stencil,Handle,Lamp,Target,Ink,Total};
inline bool OnSet(const Take& V){return V.Active() && !V.Road();}
inline float Syllable(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline bool Talk(const Take& V){return V.Audible() && V.Say().Actor==Voice::Utug;}
inline float Hold(const Take& V)
{
    if (V.Now==Phase::Entry) return PosadkaFace::Ramp(float(V.T),8.45f,9.55f);
    if (V.Now==Phase::Proof) return 1.f-PosadkaFace::Ramp(float(V.T),.93f,1.97f);
    return V.Now==Phase::Sweep || V.Now==Phase::Miss ? 1.f:0.f;
}
inline float Press(const Take& V)
{
    return V.Now==Phase::Proof && V.Copy ? PosadkaFace::Beat(float(V.T),.12f,.55f,.63f,.93f):0.f;
}
inline double Slot(int Code){return -22.+(Code-2)*10.;}
inline Site Ticket(const Take& V)
{
    const double Slide=V.Now==Phase::Proof ? PosadkaFace::Ramp(float(V.T),1.1f,1.8f):V.Printed ? 1.:0.;
    const double Give=V.Now==Phase::Answer ? PosadkaFace::Ramp(float(V.T),.66f,1.53f):V.Ready() ? 1.:0.;
    // Ролики выдают копию со стороны пассажира. При отказе чистый бланк
    // уходит с другой стороны под защитный кожух. Копия остаётся на столе.
    return {51.-(V.Pick==2 ? 5.*Give:0.),-22.+(V.Copy ? 36.:-30.)*Slide+(V.Pick==1 ? 25.*Give:0.),100.03};
}
inline Site Place(const Take& V,int I)
{
    switch (I)
    {
    case Desk:return {58.,0.,0.};
    case Stencil:case Ink:return Ticket(V);
    case Handle:return {51.,-22.,111.8-2.86*Press(V)};
    case Target:return {70.6,Slot(V.Code),107.1};
    case Lamp:return {77.8,Slot(std::max(1,V.Lit())),107.14};
    default:return {};
    }
}
inline bool Visible(const Take& V,int I)
{
    if (I==Lamp) return V.Lit()!=0;
    if (I==Ink) return V.Copy && (V.Now!=Phase::Proof || V.T+.000001>=.55);
    if (I==Stencil && V.Printed && !V.Copy) return V.Now==Phase::Proof && V.T<1.8;
    return I>=0 && I<Total;
}
}
