// №93. Девять секунд после решения. Ось +X от входа к оцеплению.
// Момент звука, вспышка и реакция актёра заданы в одном времени сцены.
#pragma once
#include "PosadkaStairsPose.h"
#include "PosadkaStairsCaptain.h"

namespace PosadkaStairs
{
inline PosadkaFirst::Shot Camera(const PosadkaSummit::Take& V)
{
    const double T=V.StairsTime()+1.e-6;
    const bool Surrender=V.Pick==1,Alone=V.Pick==2;
    // На звук упавшего диска отвечает доводчик. На общем плане сверху
    // в конце диск остаётся между друзьями.
    if (T<1.32)
    {
        const double D=PosadkaSummit::Smooth((T-.47)/.53);
        return {{131.-13.*T,-64.,96.-43.*D},{40.,41.-36.*D,115.-109.*D},48.,1070};
    }
    if (T<2.63)
        return {{184.,-75.,151.},{374.,4.,140.},56.,1071};
    if (T<3.95)
    {
        const double U=PosadkaSummit::Smooth((T-2.63)/1.32);
        if (Alone) return {{277.+69.*U,-282.,118.},{47.+44.*U,0.,110.},60.,1072};
        return {{296.+98.*U,-135.,151.},{66.+57.*U,0.,127.},61.,1073};
    }
    if (T<4.77)
        return {{213.,-113.,149.},{353.,-8.,149.},43.,1074};
    if (T<5.72)
    {
        if (Alone) return {{155.,-14.,109.},{0.,-48.,121.},55.,1075};
        if (Surrender) return {{276.,-171.,146.},{116.,-13.,126.},65.,1076};
        return {{260.,22.,144.},{100.,-44.,153.},51.,1077};
    }
    if (Alone)
    {
        if (T<7.39) return {{270.,-265.,76.},{67.,6.,76.},68.,1078};
        return {{136.,24.,112.},{0.,-48.,127.},48.,1079};
    }
    if (T<6.78) return {{214.,-77.,144.},{355.,-14.,149.},49.,1080};
    return {{236.-14.*(T-6.4),-26.,264.+22.*(T-6.4)},{96.,0.,15.},74.,1081};
}

inline bool ItemVisible(const PosadkaSummit::Take& V,int Index)
{
    if (!V.AtStairs()) return false;
    return Index==2 ? Officer::Armed(V):Armed(V,Index==1);
}
template<class Prop>
inline Prop Item(const PosadkaSummit::Take& V,int Index)
{
    if (!ItemVisible(V,Index)) return {};
    const auto P=Index==2 ? Officer::Grip(V):Grip(V,Index==1);
    return {{P.X,P.Y,P.Z},P.Yaw,Index==2 ? Officer::Tilt(V):Tilt(V,Index==1),
            Index==2 ? 0.:Roll(V,Index==1)};
}

// Короткая засветка на кисти и ближайших поверхностях. На каждом
// выстреле используется один и тот же источник, между выстрелами он выключен.
inline double LightStart(const PosadkaSummit::Take& V)
{
    if (!V.AtStairs()) return -1.;
    const double T=V.StairsTime()+1.e-6;
    if (T>=6.2 && V.Pick!=2) return 6.2;
    if (T>=5.35 && V.Pick==3) return 5.35;
    return T>=4.6 ? 4.6:-1.;
}
inline float Pulse(const PosadkaSummit::Take& V)
{
    const double At=LightStart(V);
    if (At<0.) return 0.f;
    const double Age=V.StairsTime()-At;
    // При пропуске кадров показываем начало импульса ровно один раз.
    if (Age+1.e-6<V.StairsStep) return 1.f;
    return float(1.-PosadkaSummit::Smooth(Age/.064));
}
inline PosadkaFirst::Point Flare(const PosadkaSummit::Take& V)
{
    if (!Pulse(V)) return {};
    if (LightStart(V)!=5.35) return Officer::Muzzle(V);
    const auto H=Grip(V,true);
    const double P=Tilt(V,true)*.01745329252,Y=H.Yaw*.01745329252;
    const double D=19.*std::cos(P)-5.75*std::sin(P);
    return {H.X+D*std::cos(Y),H.Y+D*std::sin(Y),H.Z+19.*std::sin(P)+5.75*std::cos(P)};
}
}
