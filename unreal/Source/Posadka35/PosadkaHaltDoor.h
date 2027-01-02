// №79. Петля и шпиндель задают движение в сантиметрах от центра будки.
// У рычага продольная локальная ось +X, у двери +X направлен наружу.
#pragma once
#include "PosadkaHaltRun.h"
#include "PosadkaFirstCamera.h"
#include <numbers>

namespace PosadkaHalt::Exit
{
using PosadkaFirst::Point;
inline constexpr Point Hinge{316.,99.,0.};
inline constexpr Point AxisPoint{294.,13.,98.};
inline constexpr double More=ExtraMs*.001;
inline double Time(const Take& V)
{
    if (V.Pick!=1) return -1.;
    if (V.Now==Phase::Source) return V.T;
    return V.Now==Phase::Listen ? 3.*Seconds+V.T:-1.;
}
inline float Ease(double T,double Begin,double End)
{
    const float A=float(std::clamp((T-Begin)/(End-Begin),0.,1.));
    return A*A*(3.f-2.f*A);
}
struct Door
{
    double Angle,Depress,C,S,U,V;
    explicit Door(double T)
    {
        // Сначала язычок уходит в замок. Ручка отпружинивает, пока
        // створка по инерции продолжает открываться наружу.
        Angle=84.*Ease(T,8.21,9.22)*(1.-Ease(T,11.60,12.95));
        Depress=-16.*Ease(T,GripMs*.001,8.22)*(1.-Ease(T,ReleaseMs*.001+.035,8.57));
        constexpr double Rad=std::numbers::pi/180.;
        C=std::cos(Angle*Rad);S=std::sin(Angle*Rad);
        U=std::cos(Depress*Rad);V=std::sin(Depress*Rad);
    }
    Point Rotate(Point P) const
    {
        return {P.X*C-P.Y*S,P.X*S+P.Y*C,P.Z};
    }
    Point Axis() const
    {
        const auto Q=Rotate({AxisPoint.X-Hinge.X,AxisPoint.Y-Hinge.Y,0.});
        return {Hinge.X+Q.X,Hinge.Y+Q.Y,AxisPoint.Z};
    }
    // Смещение в осях будки при закрытой двери и горизонтальной рукояти.
    Point Follow(Point P) const
    {
        return Rotate({P.X,U*P.Y-V*P.Z,V*P.Y+U*P.Z});
    }
};
}
