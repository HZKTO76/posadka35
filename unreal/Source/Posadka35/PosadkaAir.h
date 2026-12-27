// Пневмоподвеска. Моно PCM16 до отражений мастерской, без внешних семплов.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace PosadkaSound
{
class Pneumatic
{
public:
    static constexpr int Rate = 48000;

    void Move(bool Up, double Strength)
    {
        if (!(Strength > 0) || !std::isfinite(Strength)) return;
        // Условия из tune.js в отсчётах аудио. Смена направления открывает
        // второй клапан раньше, чем повторный шаг того же ползунка.
        if (Active.Age <= Rate * (Up == Active.Raising ? 360 : 105) / 1000) return;
        Closing = Active;
        Active = Valve{};
        Active.Age = 0;
        Active.Raising = Up;
        Active.Hold = !Closing.Done() && Closing.Raising == Up;
        if (Active.Hold)
        {
            Active.Phase = Closing.Phase;
            Active.Piston = Closing.Piston;
        }
        Active.Level = std::min(Strength, 1.);
        Active.Frequency = Up ? 1300 : 3200;
        Active.Sweep = Up ? .5 : .38;
        Active.Step = std::pow((Up ? 2600 : 1500) / Active.Frequency, 1 / (Rate * Active.Sweep));
        Active.Fall = std::pow(.0008 / .16, 1 / (Rate * (Active.Sweep - .03)));
    }

    float Sample()
    {
        if (Active.Done()) return 0;
        double Signal = Active.Sample(Noise(Seed), Noise(JetSeed));
        // Предыдущий клапан закрывается за 40 мс, сохраняя состояние фильтров.
        constexpr int Release = Rate / 25;
        if (Active.Age <= Release && !Closing.Done())
            Signal += Closing.Sample(Noise(Seed), Noise(JetSeed)) * (1. - double(Active.Age) / Release);
        return static_cast<float>(Signal * 32767);
    }

private:
    struct Valve
    {
        bool Raising = false, Hold = false;
        int Age = Rate;
        double Level = 0, Frequency = 0, Step = 0, Sweep = 0, Fall = 0, Envelope = 1;
        double Fast = 0, Slow = 0, Low = 0, Band = 0, Phase = 0, Piston = 0;

        bool Done() const { return Age >= Rate * (Raising ? 5 : 7) / 10; }

        double Sample(double Noise, double Jet)
        {
            const double T = double(Age++) / Rate;
            // Струя воздуха. При заполнении подушек слышна короткая подача,
            // при стравливании — более долгий выпуск с падением давления.
            const double Pressure = std::max(0., 1 - T / (Raising ? .4 : .7));
            Fast += (.20 + (Raising ? .35 : .325) * Pressure) * (Jet - Fast);
            Slow += .1 * (Jet - Slow);
            double Signal = (Raising ? .28 : .42) * (Fast - Slow) * Pressure * std::min(1., T / .008);
            // Полосовой шум из Snd.suspension, Q=.9, атака 30 мс,
            // экспоненциальный сдвиг частоты и затухание.
            if (T < Sweep)
            {
                const double F = 2 * std::sin(3.141592653589793 * Frequency / Rate);
                Frequency *= Step;
                Low += F * Band;
                Band += F * (Noise - Low - Band / .9);
                if (T > .03) Envelope *= Fall;
                Signal += .16 * Band / .9 * Envelope * std::min({1., T / .03, (Sweep-T) / .01});
            }
            // При непрерывной регулировке нет нового полного сброса давления.
            if (Hold) Signal *= .65 * std::min(1., T / .04);
            if (Raising)
            {
                // Компрессор. Короткий ход нагнетания и длинный обратный ход.
                // Обороты нарастают при пуске и проседают под нагрузкой.
                const double Load = std::min({1., Hold ? 1. : T / .07, (.5-T) / .14});
                Phase += (37 + 32 * Load - (Hold ? 6 : 18 * T) + 3 * Slow) / Rate;
                if (Phase >= 1) Phase -= 1;
                const double Stroke = (1 - Phase) * (1 - Phase);
                const double Pulse = Stroke * Stroke * Stroke * Stroke;
                Piston += .063 * (Pulse - 1./9 + .17 * Slow - Piston);
                Signal += .23 * Load * Piston * (Hold ? std::min(1., T / .04) : 1.);
            }
            return Level * Signal;
        }
    };

    Valve Active, Closing;
    uint32_t Seed = 35, JetSeed = 107;
    static double Noise(uint32_t& State)
    {
        State = State * 1664525u + 1013904223u;
        return double(State >> 8) / 8388608. - 1;
    }
};
}
