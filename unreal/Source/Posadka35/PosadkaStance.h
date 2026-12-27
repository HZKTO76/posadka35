// Шаги ползунков из js/tune.js. В геометрии UE применяем сантиметры и радианы.
#pragma once

#include <array>
#include <algorithm>
#include <cmath>

namespace PosadkaStance
{
struct Setup
{
    // Просвет в мм, наклон, расширение спереди и сзади, развал спереди и сзади.
    std::array<int,6> Value{170,0,0,0,0,0};
    bool operator==(const Setup&) const = default;
    bool Valid() const
    {
        if (Value[0]<50 || Value[0]>170 || Value[1]<-10 || Value[1]>10) return false;
        for (int I=2; I<6; ++I) if (Value[I]<0 || Value[I]>20) return false;
        return true;
    }
    double Drop() const { return (170-Value[0])*.1; }
    double Pitch() const { return -.0024*Value[1]; }
    double Track(bool Rear) const { return .425*Value[Rear?3:2]; }
    double Camber(bool Rear) const { return .01*Value[Rear?5:4]; }
};
}
