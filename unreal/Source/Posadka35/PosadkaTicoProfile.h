// Сечения Tico SX в сантиметрах. В мастерской луч указателя идёт
// по тем же поверхностям, из которых PosadkaBake строит кузов.
#pragma once
#include <algorithm>
#include <cmath>
#include <numbers>

namespace PosadkaTicoProfile
{
inline constexpr double FH=101.5,RH=-132.,AZ=26.04,Opening=29.8;
inline constexpr double APost=64.,BPost=-34.,Last=-164.75,Tip=156.6,Waist=88.,Rail=132.;
inline constexpr double HatchX=-142., HeaderX=14.;

inline double Smooth(double A,double B,double X)
{
    const double T=std::clamp((X-A)/(B-A),0.,1.);
    return T*T*(3.-2.*T);
}
inline double Half(double X,double Z)
{
    const double D=std::hypot(X-(X<0 ? RH : FH),Z-AZ);
    const double Lip=1.-Smooth(Opening+.7,Opening+4.8,D);
    const double Turn=5.6*Smooth(135.,Tip,X)+2.35*Smooth(-154.,Last,X);
    return 69.+Lip-Turn-3.15*Smooth(43.,20.,Z)-2.6*Smooth(73.,Waist,Z)
        +.33*Smooth(1.7,.32,std::abs(Z-72.));
}
inline double Lid(double U)
{
    return Waist-8.4*U-8.75*U*U-1.46*std::pow(U,12.);
}
inline double RoofZ(double U,double Q)
{
    return 139.5-3.5*std::pow(2.*U-1.,4.)-4.*Q*Q;
}
inline double EndX(bool Back,double Q)
{
    return Back ? Last+1.72*(1.-Q*Q) : Tip+2.68*(1.-Q*Q)+.51*(1.-std::pow(Q,8.));
}
// Одинаковый радиус сопряжения торца крыла и проёма под заднее стекло.
inline double Shoulder(double Q)
{
    return 2.15*std::pow(Q,24.)-2.08*(1.-Q*Q);
}
inline double End(bool Back,double Q,double Z)
{
    return EndX(Back,Q)+(Back ? Shoulder(Q)*Smooth(79.,Waist,Z) : 0.);
}
inline double Relief(double Z,double V)
{
    return .49*std::sin(V*std::numbers::pi)+.33*Smooth(58.,60.2,Z)*Smooth(66.,60.5,Z);
}
inline double BumperX(bool Back,double Q,double Z)
{
    const double Bend=Back ? .42*Q*Q : 3.19*Q*Q+2.32*std::pow(Q,10.);
    const double Return=(Smooth(27.,20.,Z)*1.72+Smooth(50.,55.,Z)*1.4)*(Back ? 1.-.90*Q*Q : 1.);
    const double Rub=Smooth(41.,44.,Z)*Smooth(52.,49.8,Z);
    const double Chin=Smooth(24.5,26.,Z)*Smooth(30.,28.5,Z);
    const double Skin=(Back ? -1. : 1.)*((Back ? 166.91 : 165.27)-Bend-Return
        -(1.-.94*Q*Q)*(.88*(1.-Rub)+.38*(1.-Chin)+.73*Smooth(41.,36.,Z))+.38*(1.-Q*Q));
    // Под общим брусом расположены заводские фартуки SX. Пазы
    // номерного знака и нижняя отбортовка учитываются и у винила.
    if (Back && Z<42.)
    {
        const double Y=59.*std::abs(Q);
        const double Pocket=Smooth(27.,29.1,Z)*Smooth(42.,40.35,Z)*Smooth(30.1,26.85,Y);
        const double Tuck=Smooth(36.,20.7,Z)*(.83+1.42*Smooth(37.,58.,Y));
        const double Rib=.48*Smooth(1.46,.08,std::abs(Z-26.25));
        return Skin+Tuck+1.51*Pocket-Rib;
    }
    if (!Back && Z<36.8)
    {
        const double Lip=Smooth(25.9,23.4,Z)*Smooth(20.7,22.2,Z);
        return Skin-1.17*Smooth(36.8,26.,Z)+1.05*Lip;
    }
    return Skin;
}
}
