// Моно PCM16. Двенадцать петель мотора из Snd.motR, коробка и шины.
// Обороты, замыкание сцепления и момент подачи закиси задаёт сама трансмиссия.
#pragma once

#include "PosadkaDynamics.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace PosadkaDrive
{
struct Motor
{
    static constexpr int Rate = 48000;
    static constexpr int Block = 256;
    static constexpr const char* Names[] = {
        "E850C", "E850L", "E1500C", "E1500L", "E2300C", "E2300L",
        "E3300C", "E3300L", "E4500C", "E4500L", "E6000C", "E6000L",
        "road", "gear.0", "gear.1"
    };
    std::vector<int16_t> Clips[15];
    std::vector<int16_t> WetTyre; // Необязательная петля wtyre из fx2.
    double Rpm = 850, Load = 0, Rolling = 0, Gain = 0;
    int Gear = 1, Shift = -1;

    void Reset()
    {
        Rpm = 850;
        Load = Rolling = Gain = 0;
        Gear = 1;
        Shift = -1;
        Sound = Voice{};
    }

    void Mix(int16_t* Out, const State& Car, bool Grounded)
    {
        constexpr double Bands[] = {850, 1500, 2300, 3300, 4500, 6000};
        constexpr double HalfPi = 1.5707963267948966;
        const auto& E = Car.Equipment;
        const double Throttle = std::abs(Car.Pedal);
        const double Speed = std::abs(Car.Forward());
        const bool Changed = Gear != Car.Gear;
        if (Changed)
        {
            Shift = Car.Gear > Gear ? 13 : 14;
            Sound.ShiftVolume = (Car.Gear < 0) != (Gear < 0) ? .26 : .34;
            Sound.ShiftPhase = 0;
            Gear = Car.Gear;
        }
        const double NewLoad = Car.Shift > 0 ? .08 * Throttle : Throttle;
        const double StartRpm = Rpm;
        Rpm += .17 * (std::clamp(Car.Rpm, 850., 6500.) - Rpm);
        Load += .15 * (NewLoad - Load);
        Rolling += .09 * ((Grounded ? std::min(Speed / 24, 1.) * .55 : 0.) - Rolling);

        int Low = 0;
        while (Low < 4 && Rpm > Bands[Low + 1]) ++Low;
        const double K = std::clamp(std::log(Rpm / Bands[Low]) / std::log(Bands[Low + 1] / Bands[Low]), 0., 1.);
        const double Coast = .8 * std::cos(Load * HalfPi), Pull = std::sin(Load * HalfPi);
        const double Volume = .40 + .42 * Load + .24 * Rpm / 6500;
        double Weight[6]{};
        Weight[Low] = std::cos(K * HalfPi) * Volume;
        Weight[Low+1] = std::sin(K * HalfPi) * Volume;
        const double RoadRate = std::clamp(.55 + Speed * .026, .55, 1.5);
        const double WetRate = std::clamp(.70 + Speed * .03, .70, 1.7);
        const double WetLevel = Rolling * Smooth(0.,1.,Car.Wetness);
        const bool WetSound = WetTyre.size()>1 && (WetLevel>0 || Sound.WetLevel>0);
        const double Filter = 1 - std::exp(-4 * HalfPi * (1500 + Rpm*.75 + Load*5200) / Rate);
        const double ShiftRate = 1 + .10 * E.Level[11];
        const double Skid = Grounded ? std::clamp((std::abs(Car.Slip)-2.2)/7,0.,1.) : 0.;
        Sound.Prepare(Car, NewLoad, Changed);

        for (int I = 0; I < Block; ++I)
        {
            const double T = (I + 1.) / Block;
            const double Spin = StartRpm + T * (Rpm - StartRpm);
            double Engine = 0;
            // Сводим соседние диапазоны без ступеньки на границе блока.
            // Все петли продолжают вращаться синхронно с коленвалом.
            for (int B = 0; B < 6; ++B)
            {
                const double W = Sound.Weights[B] + T * (Weight[B]-Sound.Weights[B]);
                if (W > 0)
                {
                    Engine += W * (Sample(B*2, Sound.Phase[B]) * Coast + Sample(B*2+1, Sound.Phase[B]) * Pull);
                }
                MovePhase(B, Spin / Bands[B]);
            }
            Sound.Filtered += Filter * (Engine - Sound.Filtered);
            double Value = Sound.Filtered + Sound.Effects(Spin, Load, Skid);
            Value += Sample(12, Sound.Phase[6]) * Rolling;
            MovePhase(6, RoadRate);
            if (WetSound)
            {
                Value += Sample(WetTyre, Sound.WetPhase) * (Sound.WetLevel + T*(WetLevel-Sound.WetLevel));
                Sound.WetPhase += WetRate;
                if (Sound.WetPhase >= double(WetTyre.size())) Sound.WetPhase -= double(WetTyre.size());
            }
            if (Shift >= 0)
            {
                Value += Sound.ShiftVolume * Sample(Shift, Sound.ShiftPhase);
                Sound.ShiftPhase += ShiftRate;
                if (Sound.ShiftPhase >= double(Clips[Shift].size())) Shift = -1;
            }
            Gain = std::min(.72, Gain + .0005);
            Out[I] = static_cast<int16_t>(std::clamp(Value * Gain, -32768., 32767.));
        }
        Sound.WetLevel = WetLevel;
        std::copy_n(Weight, 6, Sound.Weights);
    }

private:
    struct Voice
    {
        double Phase[7]{}, Weights[6]{}, Filtered = 0;
        double WetPhase = 0, WetLevel = 0;
        double ShiftPhase = 0, ShiftVolume = 0;
        double Intake = 0, Exhaust = 0, Cam = 0, Output = 0;
        double Crank = 0, Pipe = 0, Fast = 0, Slow = 0, Body = 0;
        double Rotor = 0, Other = 0, Pressure = 0, Jet = 0, Release = 0;
        double Flow = 0, Injection = 0, Spray = 0, Scrub = 0;
        int Charger = 0;
        bool Open = false;
        uint32_t Seed = 35;

        void Prepare(const State& Car, double Throttle, bool Changed)
        {
            // Индексы PERF/HAND из js/tune.js. Не озвучиваем нажатие Shift,
            // пока физика не открыла клапан и не разрешила подачу.
            const auto& L = Car.Equipment.Level;
            const Tuning M(Car.Equipment,Car.CamberFront,Car.CamberRear,Car.TrackFront,
                           Car.TrackRear,Car.Wing,Car.Canards);
            Charger = L[4];
            Intake = (.40*L[0] + .16*L[1] + .44*L[2]) / 3;
            Exhaust = (.33*L[9] + .67*L[10]) / 3;
            Cam = L[7] / 3.;
            Output = (M.Engine-1.) / .9;
            Flow = Car.Boost ? M.Nitrous : 0.;
            if (Charger>=2 && Open && (Changed || Throttle<.32))
            {
                Release = Pressure;
                Open = false;
            }
            else if (Throttle>.68) Open = true;
        }

        static double Whine(double& Angle, double Hz)
        {
            constexpr double Tau = 6.283185307179586;
            Angle += Tau * Hz / Rate;
            if (Angle >= Tau) Angle -= Tau;
            return std::sin(Angle);
        }

        double Effects(double Spin, double Load, double Skid)
        {
            Seed = Seed * 1664525u + 1013904223u;
            const double Noise = double(Seed >> 8) / 8388608. - 1;
            Fast += .56 * (Noise - Fast);
            Slow += .11 * (Noise - Slow);
            Body += .029 * (Noise - Body);
            const double Air = Fast - Slow;
            const double Speed = Spin / 6500;
            const double Demand = Load * Speed;
            Injection += .0013 * (Flow - Injection);
            Spray += .00027 * (Injection - Spray);
            Scrub += .00075 * (Skid - Scrub);

            // Четыре выпускных импульса за два оборота. У короткого коллектора
            // меньше сглаживание фронта, прямоток усиливает низ под нагрузкой.
            Crank += Spin / (120 * Rate);
            if (Crank >= 1) Crank -= 1;
            const int Cylinder = int(Crank * 4);
            const double X = Crank * 4 - Cylinder;
            const double A = (1-X)*(1-X);
            constexpr double Sequence[] = {1.04,.96,1.01,.99};
            const double Pulse = (17 * X * A * A * A - 17./56) * Sequence[Cylinder];
            Pipe += (.081 + .16*Exhaust) * (Pulse + .14*Slow - Pipe);
            const double Mix = (.24 + .76*Load) * (6000*Exhaust + 1900*Output + 1300*Cam);
            double Fx = Pipe * Mix + Filtered * (.15*Output + .075*Injection);
            Fx += Demand * (Intake*3600 + Cam*1100) * (Slow - Body);
            // Первичная струя азота слышна при открытии соленоида. После
            // выравнивания давления остаются шипение форсунок и низ выпуска.
            Fx += (1700*Injection + 5100*std::max(0., Injection-Spray)) * Air;
            Fx += 2900*Scrub * (Slow - Body);

            if (Charger == 1)
            {
                // Ременной привод следует за оборотами даже на сбросе газа.
                const double Teeth = Whine(Rotor, 11.4 * Spin / 60);
                Fx += (120 + 810*Load) * Speed * (Teeth + .19*std::sin(2*Rotor) + Air);
            }
            else if (Charger >= 2)
            {
                // Давление газов раскручивает ротор с запаздыванием. У пары
                // малых турбин меньше инерция и различаются частоты лопаток.
                const bool Twin = Charger == 3;
                Pressure += (Demand > Pressure ? (Twin ? .00017 : .000094) : .000068) * (Demand - Pressure);
                const double Blade = Whine(Rotor, 930 + 2730*Pressure + 38*Slow);
                const double Second = Twin ? Whine(Other, 1440 + 3180*Pressure + 41*Slow) : 0.;
                Fx += Pressure * (360*Blade + 225*Second + (Twin ? 2050 : 1550)*Air);
                // Сброс избытка воздуха через перепускной клапан при отпускании газа.
                Jet += .004 * (Release - Jet);
                Release *= .99974;
                Fx += Jet * (8800 * Air + 1700 * Slow);
            }
            return Fx;
        }
    };
    Voice Sound;

    double Sample(int Index, double Position) const
    {
        return Sample(Clips[Index], Position);
    }

    static double Sample(const std::vector<int16_t>& Wave, double Position)
    {
        const auto I = static_cast<std::size_t>(Position);
        const int A = Wave[I], B = Wave[I+1 < Wave.size() ? I+1 : 0];
        return A + (B - A) * (Position - I);
    }

    void MovePhase(int Band, double Step)
    {
        auto& Phase = Sound.Phase[Band];
        Phase += Step;
        const double Size = static_cast<double>(Clips[Band*2].size());
        if (Phase >= Size) Phase -= Size;
    }
};
}
