// №65. Координаты в см от остановки roma. Положительная ось X от
// Кубены к стоянке. Рома за камерой, в полуметре к югу от метки.
#pragma once
#include "PosadkaHeirRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"

namespace PosadkaHeir
{
using Site=PosadkaFirst::Point;
inline constexpr double Bank=2082.3592,WaterZ=-256.0576,DeckAngle=.2194586;
inline constexpr Site Roma{48.8,-10.89,164.},Writer{-151.,-12.,0.},Mate{-162.,105.,0.};
enum Prop {Land,Walkway,Current,Horizon,Trees,Post,Recorder,Thumb,Cursor,Rewind,Phone,Incoming,
    SoundOnly,Keep,Match,Total};

inline double Seek(const Take& V)
{
    if (V.Now!=Phase::Play) return V.Heard ? .74:.19;
    if (!V.Hit) return std::min(.97,.19+.55*V.T/2.4);
    // Захваченная позиция прокручивается назад до вдоха. Второй смех
    // попадает на ту же отметку, что и первый, независимо от ввода.
    if (V.T<3.13)
    {
        const double First=.19+.55*V.Lock/2.4;
        return std::lerp(First,.19-.55*.47/2.4,double(PosadkaFace::Ramp(float(V.T),float(V.Lock),3.13f)));
    }
    return .19+.55*(V.T-3.6)/2.4;
}
inline double Stroke(const Take& V)
{
    if (V.Now!=Phase::Play) return 0.;
    using PosadkaFace::Ramp;
    const double Ready=.68*Ramp(float(V.T),1.33f,2.02f);
    if (!V.Hit) return Ready*(1.-Ramp(float(V.T),2.69f,3.4f));
    return (Ready+.32*Ramp(float(V.T-V.Lock),0.f,.073f))*(1.-Ramp(float(V.T),3.11f,3.52f));
}
inline double Lift(const Take& V)
{
    if (V.Now==Phase::Review) return 1.;
    if (V.Now==Phase::Call) return .42+.58*PosadkaFace::Ramp(float(V.T),0.f,1.31f);
    if (V.Now==Phase::Copying) return .42*PosadkaFace::Ramp(float(V.T),3.86f,4.8f);
    return 0.;
}
inline double Pitch(const Take& V,int Item)
{
    if (Item==Phone || Item==Incoming) return -32.+12.*Lift(V);
    if ((Item>=Recorder && Item<=Rewind) || Item>=SoundOnly) return -23.+1.14*std::sin(V.Clock*1.82);
    return 0.;
}
inline double Yaw(const Take&,int Item){return ((Item>=Recorder && Item<=Rewind) || Item>=SoundOnly) ? 180.:0.;}
inline Site Pocket(const Take& V)
{
    const double K=Lift(V);
    return {Mate.X+31.+12.*K,Mate.Y+2.8*(1.-K),111.+24.*K+.39*std::sin(1.6*V.Clock)};
}
// Точки корпуса ещё до поворота. Кисть движется вместе с диктофоном.
inline Site Device(const Take& V,Site P)
{
    const double A=Pitch(V,Recorder)*.0174532925199433,C=std::cos(A),S=std::sin(A);
    const double T=V.Clock;
    return {-4.-P.X*C+P.Z*S+.46*std::cos(1.51*T),7.-P.Y+.32*std::sin(T*1.71),
        132.+P.Z*C+P.X*S+.68*std::cos(T*1.63)};
}
inline Site Place(const Take& V,int I)
{
    switch (I)
    {
    case SoundOnly:case Keep:case Match:case Recorder:case Rewind:return Device(V,{});
    case Thumb:return Device(V,{-1.22*(1.-Stroke(V)),0.,0.});
    case Cursor:return Device(V,{0.,(Seek(V)-.5)*2.82,0.});
    case Incoming:case Phone:return Pocket(V);
    case Current:return {3.6*std::sin(.8*V.Clock),8.4*std::sin(.61*V.Clock),0.};
    default:return {};
    }
}
inline bool Display(const Take& V)
{
    return (V.Now==Phase::Entry && V.Part()==1) || V.Now==Phase::Play || V.Now==Phase::Desk ||
        (V.Now==Phase::Copying && V.Part()==1);
}
inline bool Visible(const Take& V,int Item)
{
    if (Item<0 || Item>=Total) return false;
    if (Item==Incoming) return V.Now==Phase::Call || V.Ready();
    if (Item>=SoundOnly) return V.Now==Phase::Copying && V.Part()==1 && Item==SoundOnly+V.Pick-1;
    if (Item==Rewind) return V.Now==Phase::Play && V.Hit && V.T<3.13;
    if (Item>=Recorder && Item<=Cursor) return Display(V);
    return true;
}
}
