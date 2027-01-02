// №51. Стол с пультом и аппаратная в см UE, начало рукоятки на штифте.
#pragma once
#include "PosadkaStudioRun.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaStudio
{
enum Prop {Room,Desk,Left,Right,Card,Solo,Phones,Total};

namespace Handoff
{
inline double Time(const Take& V)
{
    const double D=V.Clock-V.TransferStart;
    return V.Passing() && D>=0. ? D:-1.;
}
inline bool Source(const Take& V){return V.TransferFrom;}
inline double Ramp(double T,double A,double B)
{
    const double K=std::clamp((T-A)/(B-A),0.,1.);
    return K*K*(3.-2.*K);
}
inline float Grip(const Take& V,bool Friend)
{
    const double D=Time(V);
    if (Friend==Source(V)) return float(Ramp(D,Take::ReachDelay,.68)*(1.-Ramp(D,1.38,1.98)));
    return float(Ramp(D,.65,1.22)*(1.-Ramp(D,1.92,2.56)));
}
// Нижняя точка амбушюр на панели, Z=101 см. Обе чашки двигаются
// как один предмет. В середине дуги его одновременно держат две руки.
inline PosadkaFirst::Point Center(const Take& V)
{
    const double D=Time(V);
    const double Lift=Ramp(D,.70,1.30)*(1.-Ramp(D,1.30,1.90));
    const double S=Source(V) ? 1.:-1.;
    const double Across=Ramp(D,.70,1.02)-2.*Ramp(D,1.02,1.58)+Ramp(D,1.58,1.90);
    return {46.-19.*Lift,4.*S*Across,106.30+28.7*Lift};
}
}

inline PosadkaFirst::Point Place(const Take& V,int Item)
{
    switch (Item)
    {
    case Phones:return Handoff::Center(V);
    case Left:
    case Right:return {47.+14.*V.Fader(Item==Right),Item==Right ? 18.:-18.,101.};
    case Card:
    case Solo:return {56.,54.,100.};
    default:return {};
    }
}
}
