#pragma once
#include <cmath>

namespace PosadkaSound
{
// Импульсная характеристика колебания листа sin(wt) exp(-t/tau).
template<int Rate>
struct Resonator
{
    double A = 0, B = 0, Gain = 0, X = 0, Y = 0;

    void Tune(double Hz, double Tau, double Amplitude)
    {
        const double W = 6.283185307179586 * Hz / Rate;
        const double R = std::exp(-1 / (Rate * Tau));
        A = 2 * R * std::cos(W);
        B = -R * R;
        Gain = Amplitude * std::sin(W);
    }

    double Ring(double Force)
    {
        const double Value = A * X + B * Y + Gain * Force;
        Y = X;
        X = Value;
        return X;
    }
};
}
