// №66. Начало координат бокса из №49. На оси X от руки к колбе.
// Шов, трещина и гильзы рычага привязаны к одной системе координат.
#pragma once
#include "PosadkaScoreRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"

namespace PosadkaScore
{
using Site=PosadkaFirst::Point;
enum Prop {Garage,DeskTop,Arm,Pass,Fracture,Cage,Mobile,Line,Total};
inline constexpr Site Joint{51.,0.,96.},Ticket{53.,-36.,96.},Cell{46.,66.,96.425};
inline constexpr int MovingLight=5;
inline double Raised(const Take& V)
{
    if (V.Now==Phase::Joint) return 1.-PosadkaFace::Ramp(float(V.T),.21f,1.37f);
    if (V.Now!=Phase::Sweep) return 0.;
    return PosadkaFace::Ramp(float(V.T),.77f,1.68f)*
        (V.Hit ? 1.:1.-PosadkaFace::Ramp(float(V.T),3.05f,3.98f));
}
inline Site Handle(const Take& V)
{
    // Вначале поднять над сайлентблоком, затем провести луч справа
    // налево. Попадание удерживает боковой свет до реплики о трещине.
    using PosadkaFace::Ramp;
    const double K=Raised(V);
    double Y=0.;
    if (V.Now==Phase::Sweep)
    {
        const double T=V.Hit ? std::min(V.T,V.Lock):V.T;
        Y=49.-45.*Ramp(float(T),1.19f,3.f);
        if (V.Hit) Y=std::lerp(Y,13.44,double(Ramp(float(V.T-V.Lock),0.f,.32f)));
        else Y=std::lerp(Y,49.,double(Ramp(float(V.T),2.98f,3.56f)));
    }
    else if (V.Now==Phase::Joint) Y=13.44+35.56*Ramp(float(V.T),.16f,1.03f);
    else Y=49.;
    return {43.-1.7*K,Y,100.25+K*(18.+.43*std::sin(4.*V.Clock))};
}
inline Site Bulb(const Take& V)
{
    const auto P=Handle(V);
    return {P.X+13.435,P.Y-13.435,P.Z-4.65};
}
inline bool Connected(const Take& V){return V.Pick==1 && (V.Now==Phase::Answer || V.Ready());}
inline bool Visible(const Take& V,int I)
{
    if (I==Line) return Connected(V);
    if (I==Fracture) return V.Hit || (V.Seen&2);
    return I>=0 && I<Total;
}
inline Site Place(const Take& V,int I)
{
    switch (I)
    {
    case Arm:case Fracture:return Joint;
    case Pass:return Ticket;
    case Cage:return Handle(V);
    case Mobile:case Line:return Cell;
    default:return {};
    }
}
inline double Pitch(const Take& V,int I){return I==Mobile && !Connected(V) ? 180.:0.;}
inline double Yaw(const Take&,int I){return I==Pass ? -6.:I==Cage ? -45.:0.;}
}
