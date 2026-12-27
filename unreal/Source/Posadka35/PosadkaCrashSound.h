// Удар по кузову. Моно PCM16, тот же поток 48 кГц, что и у двигателя.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace PosadkaSound
{
class Impact
{
public:
    static constexpr int Rate = 48000;

    void Reset()
    {
        for (auto& V : Voices) V = Voice{};
        Next = 0;
        Seed = 35;
    }

    void Hit(double SpeedMS, double HalfWidth)
    {
        if (!(SpeedMS >= 1.5 && SpeedMS < 1000 && HalfWidth > 0 && std::isfinite(HalfWidth))) return;
        Seed = Seed * 1664525u + 1013904223u;
        auto& V = Voices[Next];
        Next = (Next + 1) % 3;
        V = Voice{};
        V.Start(std::min(42., SpeedMS), HalfWidth, Seed);
    }

    // При повторном контакте не прерываем хвост предыдущего удара.
    void Mix(int16_t* Buffer, int Count)
    {
        if (!Buffer) return;
        for (int I = 0; I < Count; ++I)
        {
            if (!Voices[0].Left && !Voices[1].Left && !Voices[2].Left) return;
            double Fx = 0;
            for (auto& V : Voices) if (V.Left) Fx += V.Sample();
            // Мягкий ограничитель действует только на добавку, с учётом свободного уровня PCM.
            const int Dry = Buffer[I];
            const double Room = Fx > 0 ? 32767 - Dry : 32768 + Dry;
            if (Room > 0)
                Buffer[I] = static_cast<int16_t>(Dry + std::lround(Room * std::tanh(Fx * 32768 / Room)));
        }
    }

private:
    // Импульсная характеристика колебания листа sin(wt) exp(-t/tau).
    struct Mode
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

    struct Voice
    {
        Mode Frame[3], Panel[5], Fragments[3];
        uint32_t Random = 0;
        int Age = 0, Left = 0, FoldAt = 0, ChipAt = 0;
        double Strength = 0, Width = 0, FrameLevel = 0, Contact = 0, Rumble = 0;
        double Crack = 0, Chips = 0, Scrape = 0, Low = 0, Mid = 0, Grain = 0;
        bool Rebound = false;

        double Draw()
        {
            Random = Random * 1664525u + 1013904223u;
            return static_cast<double>(Random >> 8) / 16777216.;
        }

        void Start(double Speed, double HalfWidth, uint32_t NoiseSeed)
        {
            Random = NoiseSeed;
            Left = Rate * 3 / 2;
            Strength = std::min(1., Speed / 18.);
            // Столб оставляет локальный залом и более звонкий след, стена нагружает раму.
            Width = std::clamp((HalfWidth - .1) / .85, 0., 1.);
            const double Pitch = (1.12 - .26 * std::min(1., Speed / 14.)) * (1.06 - .21 * Width);
            FrameLevel = (.84 + .39 * Width) * std::sqrt(Strength);
            Contact = .044 + .088 * Strength + .024 * Width;
            Scrape = Speed > 4 ? Strength * (1.14 - .45 * Width) : 0;
            ChipAt = Speed > 9 ? static_cast<int>(Rate * (.03 + .045 * Draw())) : Left;
            Rebound = Speed > 15;
            Frame[0].Tune(73 * Pitch, .062, .24);
            Frame[1].Tune(143 * Pitch, .041, .17);
            Frame[2].Tune(239 * Pitch, .029, .10);
            // Неравномерный ряд резонансов металла. На каждом контакте меняется
            // место возбуждения и немного меняется частота звона.
            constexpr double Hz[] = {310, 517, 733, 1190, 2267};
            for (int I = 0; I < 5; ++I)
                Panel[I].Tune(Hz[I] * Pitch * (.92 + .16 * Draw()), .018 + .003 * I, .072 - .008 * I);
        }

        double Sample()
        {
            const double T = static_cast<double>(Age) / Rate;
            const double Noise = 2 * Draw() - 1;
            Low += .043 * (Noise - Low);
            Mid += .37 * (Noise - Mid);
            Grain += .006 * (Noise - Grain);

            // Упор бампера и нерегулярное схлопывание отдельных ячеек решётки.
            double Strike = Age == 0 ? 1. : 0.;
            double Fold = 0;
            if (Age == FoldAt && T < Contact)
            {
                Fold = Age == 0 ? .65 : (.25 + .6 * Draw()) * (1 - .65 * T / Contact);
                FoldAt += static_cast<int>(Rate * (.004 + .018 * Draw()));
                Crack = Fold;
            }
            if (Rebound && Age == Rate / 10)
            {
                Strike = .51;
                Crack = .78;
            }
            Crack *= .997;
            Rumble = .99971 * Rumble + Strike;
            double Thud = Low * (1.32 * Rumble + .38 * Crack);
            for (auto& M : Frame) Thud += M.Ring(Strike + .18 * Fold + .038 * Noise * Crack);

            // Скрежет появляется после первого хруста. Трение прерывистое.
            const double U = (T - .09) / (.07 + .34 * Strength);
            const double Rub = U > 0 && U < 1 ? Scrape * std::min(1., U * 13) * (1 - U) *
                std::min(1., .13 + 14 * std::abs(Grain)) : 0.;
            const double Friction = (Mid - Low) * (.78 * Crack * Strength + .34 * Rub);
            double Sheet = 0;
            for (auto& M : Panel) Sheet += M.Ring(Fold * Strength + .055 * Noise * (Crack * Strength + Rub));

            // Осколки и мелкие детали осыпаются дольше, чем сминается кузов.
            double Tick = 0;
            if (Age == ChipAt && T < .86)
            {
                Tick = (.22 + .78 * Draw()) * (1 - T / .86) * Strength;
                ChipAt += static_cast<int>(Rate * (.002 + (.006 + .102 * T) * Draw()));
                Chips = Tick;
                const int I = static_cast<int>(Draw() * 3);
                const double Tau = .004 + .009 * Draw();
                Fragments[I].Tune(2750 + 4420 * Draw(), Tau, .051);
            }
            Chips *= .997;
            double Rattle = .26 * Chips * (Noise - Mid);
            for (auto& M : Fragments) Rattle += M.Ring(Tick + .11 * Noise * Chips);
            ++Age;
            --Left;
            return std::min(1., Left / 480.) * (Thud * FrameLevel +
                (1.12 - .28 * Width) * Sheet + Friction + Rattle);
        }
    };

    Voice Voices[3]{};
    int Next = 0;
    uint32_t Seed = 35;
};
}
