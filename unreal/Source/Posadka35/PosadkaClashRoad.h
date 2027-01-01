// №92. Участок дороги 22, направление из BendSite.py, отметка 150 м.
// Профиль поперечников P35M 63, сантиметры UE. По X от −6000 до 2100.
#pragma once
#include "PosadkaClashDrive.h"

namespace PosadkaClash::Road
{
inline constexpr double X=7265.41002,Y=-112548.95938,Yaw=-87.80155621;
namespace Detail
{
struct Section {double Along,Left,Axis,Right;};
inline constexpr Section Profile[]={
    {-6055.296,-252.706,-244.867,-242.741},
    {-5558.361,-241.544,-233.640,-231.525},
    {-5061.437,-230.325,-222.410,-220.276},
    {-4564.502,-218.767,-210.835,-208.711},
    {-4067.578,-207.200,-199.263,-197.168},
    {-3570.655,-195.351,-187.435,-185.350},
    {-3073.719,-183.528,-175.626,-173.617},
    {-2576.796,-171.497,-163.643,-161.642},
    {-2079.860,-159.515,-151.702,-149.826},
    {-1582.937,-147.407,-139.659,-137.803},
    {-1086.014,-135.363,-127.692,-125.994},
    {-589.078,-123.282,-115.685,-114.029},
    {-92.155,-111.273,-103.796,-102.321},
    {404.781,-99.321,-91.918,-90.514},
    {901.704,-87.441,-80.207,-78.998},
    {1398.628,-75.716,-68.549,-67.447},
    {1895.563,-64.057,-57.114,-56.210},
    {2392.487,-52.652,-45.762,-45.007}
};
// Оба ската разбиты по диагонали от левого дальнего угла к правому ближнему.
inline double Surface(double Along,double Side)
{
    int I=0;
    while (I+2<int(std::size(Profile)) && Along>Profile[I+1].Along) ++I;
    const auto A=Profile[I],B=Profile[I+1];
    const bool Right=Side>=0.;
    const double U=(Along-A.Along)/(B.Along-A.Along),V=Side/370.+(Right ? 0.:1.);
    const double L0=Right ? A.Axis:A.Left,L1=Right ? B.Axis:B.Left;
    const double R0=Right ? A.Right:A.Axis,R1=Right ? B.Right:B.Axis;
    if (U+V<=1.) return L0+U*(L1-L0)+V*(R0-L0);
    return R1+(1.-U)*(R0-R1)+(1.-V)*(L1-R1);
}
}
inline double Height(double Along,double Side)
{
    // Углубление левой полосы перед ударом. В меше дно разбито на треугольники.
    const double DX=Along+1283.07,DY=Side+206.44;
    return Detail::Surface(Along,Side)+std::min(0.,.00157183*(DX*DX+DY*DY)-8.76384);
}
inline Drive::Vehicle Fit(Drive::Vehicle V)
{
    // Центр кузова опирается на полотно. Углубление под днищем не роняет
    // машину на 9 см. Пятна шин получают свою высоту через Height.
    constexpr double Rad=std::numbers::pi/180.;
    const double C=std::cos(V.Yaw*Rad),S=std::sin(V.Yaw*Rad);
    const auto Slope=[&](double DX,double DY)
    {
        const double Up=Detail::Surface(V.X+DX,V.Y+DY)-Detail::Surface(V.X-DX,V.Y-DY);
        return std::atan2(Up,2.*std::hypot(DX,DY))/Rad;
    };
    V.Z+=Detail::Surface(V.X,V.Y);
    V.Pitch+=Slope(115.*C,115.*S);
    V.Roll-=Slope(-73.*S,73.*C);
    return V;
}
}
