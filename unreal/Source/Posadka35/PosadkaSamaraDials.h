// Рабочие приборы «Самары». Координаты осей в сантиметрах UE.
// Положительный угол от вертикали вправо, в плоскости циферблата YZ.
#pragma once
#include "PosadkaLineup.h"
#include <algorithm>
#include <cmath>

namespace PosadkaSamaraDials
{
inline constexpr double Sweep=4.33,ReferenceRadius=5.71;
inline constexpr int Count(int Id)
{
    return PosadkaLineup::Samara(Id) ? (Id==2 ? 2 : 1) : 0;
}

struct Dial
{
    PosadkaFleet::Point Center;
    double Radius,Limit;

    double Angle(double Reading) const
    {
        return Sweep*((std::isfinite(Reading) ? std::clamp(Reading/Limit,0.,1.) : 0.)-.5);
    }
};

inline constexpr Dial Get(int Id,int Index)
{
    if (Id==2) return {{61.38,Index ? -42.04 : -29.96,88.32},5.49,Index ? 8000. : 180.};
    return {{Id==13 ? 63.38 : 61.38,-36.,Id==13 ? 90.31 : 87.31},ReferenceRadius,180.};
}
inline constexpr double Standoff=.21;
}
