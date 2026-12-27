// Шаги ползунков из js/tune.js. В геометрии UE применяем сантиметры и радианы.
#pragma once

#include <array>
#include <algorithm>
#include <cmath>

namespace PosadkaStance
{
struct Setup
{
    // Уровень кузова в мм, наклон, расширение спереди и сзади, развал спереди и сзади.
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
    static constexpr double TrackStep=.425;
    double Track(bool Rear) const { return TrackStep*Value[Rear?3:2]; }
    double Camber(bool Rear) const { return .01*Value[Rear?5:4]; }
};

// Положение наружного края колеса относительно крыла при прямом руле, в мм.
// Положительное расстояние означает, что шина находится внутри арки.
struct ArchGuide
{
    struct Measure { int Inset=0, Offset=0, Target=0; };
    std::array<Measure,2> Axle{};
    int Clearance=0;
    bool Ready=false;

    bool Align(Setup& Draft) const
    {
        if (!Ready || !Draft.Valid()) return false;
        for (int A=0;A<2;++A) Draft.Value[2+A]=Axle[A].Target;
        return true;
    }
};
}
