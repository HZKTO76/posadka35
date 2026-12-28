// Радиальный ход повреждённой покрышки. Сжатие в долях радиуса,
// скорость в долях радиуса в секунду. Отдельно от необратимого разрыва.
#pragma once

#include "PosadkaTyreFailure.h"
#include <algorithm>
#include <cmath>

namespace PosadkaTyres
{
struct RadialResponse
{
    double Stroke=-1.,Rate=0.;

    // До первого шага после разрыва сохраняется опора при прежнем
    // давлении. Повторный удар не сбрасывает уже накопленный ход.
    double Position(double Initial,double Target) const
    {
        return std::min(Stroke<0. ? Initial : Stroke,Target);
    }

    void Advance(double Dt,double Before,double Target,double Pressure)
    {
        // Сжимающаяся боковина и неподрессоренная масса. Оценка
        // жёсткости из Casing::Strike, приведённая масса колеса 32 кг.
        // Точное решение при постоянной цели и критическом демпфировании.
        // Сквозь закраину уходить нельзя даже после смены размера диска.
        const double Gap=Target-Before;
        if (Gap<=1.e-6) { Stroke=Target; Rate=0.; return; }
        const double Omega=std::sqrt(Casing::RadialStiffness(Pressure)/32.);
        const double Decay=std::exp(-Omega*Dt);
        const double Bend=Omega*Gap-Rate;
        const double Remain=(Gap+Bend*Dt)*Decay;
        if (Remain<=1.e-6) { Stroke=Target; Rate=0.; return; }
        Stroke=std::max(Before,Target-Remain);
        Rate=std::max(0.,(Rate+Omega*Bend*Dt)*Decay);
    }
};
}
