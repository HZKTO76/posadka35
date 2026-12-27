// Дождь над улицей, капли на асфальте, крыше и лобовом стекле. PCM16 LR, без сэмплов.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace PosadkaRainAudio
{
struct Shower
{
    static constexpr int Rate = 48000;
    static constexpr int Channels = 2;

    void Reset() { *this = Shower{}; }

    // Заполняет, а не суммирует с мотором. Переходы привязаны к времени звука,
    // поэтому один и тот же поток можно запрашивать буферами произвольной длины.
    void Render(int16_t* Stereo, int Frames, double Rain, double Kmh, bool InCar)
    {
        if (!Stereo || Frames <= 0) return;
        const float Target = std::isfinite(Rain) ? float(std::clamp(Rain, 0., 1.)) : 0.f;
        const float Travel = std::isfinite(Kmh) ? float(std::min(std::abs(Kmh) / 105., 1.)) : 0.f;
        if (Level == 0) Cabin = InCar ? 1.f : 0.f;
        for (int F = 0; F < Frames; ++F)
        {
            if (Target == 0 && Level < .00001f)
            {
                if (Level > 0) Reset();
                std::fill_n(Stereo, std::size_t(Frames - F) * Channels, int16_t{});
                return;
            }
            Level += (Target - Level) * (Target > Level ? .00022f : .00012f);
            Cabin += ((InCar ? 1.f : 0.f) - Cabin) * .00032f;
            Speed += (Travel - Speed) * .00014f;
            if (!InCar && Cabin < 1e-6f) Cabin = 0;
            if (Travel == 0 && Speed < 1e-6f) Speed = 0;
            if (--GustTime <= 0)
            {
                GustTime = 8500 + int(Random() * 34000);
                GustTarget = .83f + .34f * Random();
            }
            Gust += (GustTarget - Gust) * .00019f;

            // Плотный дальний дождь и раздельные ближние удары. Скорость
            // увеличивает поток на лобовое стекло, но не на горизонтальную крышу.
            const float Flow = Level * Gust;
            if (Random() * Rate < Flow * (218.f + 116.f * Speed * Cabin)) Strike();
            float Left = 0, Right = 0;
            for (int I = 0; I < Active;)
            {
                Drop& D = Drops[I];
                const float Pulse = D.Sample(Noise());
                Left += Pulse * D.Left;
                Right += Pulse * D.Right;
                if (D.Amp < .0005f) D = Drops[--Active];
                else ++I;
            }

            // Разница первых отражений в салоне (2–8 мс) и от фасадов (13–38 мс).
            // В хвост отражений уходят только локальные события.
            const auto Tap = [&](int Delay) { return Echo[(Head + 2048 - Delay) & 2047]; };
            Echo[Head] = .5f * (Left + Right);
            Left += (1 - Cabin) * (.16f * Tap(619) + .11f * Tap(1717))
                + Cabin * (.23f * Tap(109) + .16f * Tap(363));
            Right += (1 - Cabin) * (.15f * Tap(983) + .12f * Tap(1811))
                + Cabin * (.22f * Tap(157) + .18f * Tap(293));
            Head = (Head + 1) & 2047;
            const float Common = .45f * Noise();
            const float Bed = Flow * (2450.f + 600.f * Level);
            const float Near = 5700.f * std::sqrt(Level);
            *Stereo++ = Ears[0].Sample(Common + Noise(), Bed, Near * Left, Cabin, Speed);
            *Stereo++ = Ears[1].Sample(Common + Noise(), Bed, Near * Right, Cabin, Speed);
        }
    }

private:
    struct Ear
    {
        float Fine = 0, Spray = 0, Mid = 0, Low = 0, Bass = 0, Window = 0, Dc = 0;
        float Panel = 0, Velocity = 0;

        int16_t Sample(float Input, float Bed, float Close, float Cabin, float Speed)
        {
            // Параллельные полосы брызг, шелеста и низкого гула набегающей воды.
            Fine += .70f * (Input - Fine);
            Spray += .46f * (Fine - Spray);
            Mid += .16f * (Spray - Mid);
            Low += .036f * (Mid - Low);
            Bass += .008f * (Low - Bass);
            const float Hiss = .29f * (Fine - Spray) + .72f * (Spray - Mid);
            const float Street = Hiss + 1.48f * (Mid - Low) + 2.35f * (Low - Bass);
            Window += .13f * (Street - Window);
            const float Inside = .10f * Hiss + .83f * Window
                + Speed * (.34f * Hiss + .9f * (Mid - Low) + 1.65f * (Low - Bass));
            // Общий низкий отклик тонкого листа крыши около 210 Гц.
            Velocity += .0275f * (Close - Panel - .42f * Velocity);
            Panel += .0275f * Velocity;
            if (std::abs(Panel) + std::abs(Velocity) < 1e-12f) Panel = Velocity = 0;
            const float Value = Bed * (Street + Cabin * (Inside - Street)) + Close + .68f * Cabin * Velocity;
            Dc += .003f * (Value - Dc);
            return static_cast<int16_t>(std::clamp(Value - Dc, -32767.f, 32767.f));
        }
    };

    struct Drop
    {
        float Left, Right, Amp, Decay, Cut, Tone, Cos, Sin;
        float Filter = 0, X = 1, Y = 0, Attack = 0;

        float Sample(float Input)
        {
            // Рассыпавшаяся капля и короткий затухающий отклик поверхности.
            Filter += Cut * (Input - Filter);
            Attack += .24f * (1.f - Attack);
            const float Pulse = Attack * Amp * (Filter + Y * Tone);
            const float Next = X * Cos - Y * Sin;
            Y = Y * Cos + X * Sin;
            X = Next;
            Amp *= Decay;
            Tone *= Decay;
            return Pulse;
        }
    };

    std::array<Ear, 2> Ears{};
    std::array<Drop, 24> Drops{};
    std::array<float, 2048> Echo{};
    int Active = 0, Head = 0, GustTime = 0;
    uint32_t Seed = 0x35a21e7u;
    float Level = 0, Speed = 0, Cabin = 0, Gust = 1, GustTarget = 1;

    float Random()
    {
        Seed ^= Seed << 13;
        Seed ^= Seed >> 17;
        Seed ^= Seed << 5;
        return float(Seed >> 8) * (1.f / 16777216.f);
    }
    float Noise() { return 2.f * Random() - 1.f; }

    void Strike()
    {
        if (Active == int(Drops.size())) return;
        const float Pan = Noise() * .96f;
        const float Size = Random();
        const float Mass = Size * Size * Size;
        const bool Body = Random() < Cabin;
        const bool Roof = Body && Random() * (218.f + 116.f * Speed) < 138.f;
        const float Hertz = Roof ? 340.f + 610.f * Random() : Body ? 980.f + 1470.f * Random() : 2100.f + 4400.f * Random();
        const float Phase = Hertz * (1.f - .32f * Mass) * (6.2831853f / Rate);
        const float Seconds = (.0011f + .0037f * Mass + .0018f * Random()) * (Roof ? 1.72f : 1.f);
        const float Amp = (.12f + .86f * Mass) * (.54f + .46f * Random());
        const float Cut = (Roof ? .18f : Body ? .35f : .48f) + .29f * Random();
        const float Tone = Roof ? .21f : Body ? .23f : .18f;
        Drops[Active++] = Drop{std::sqrt(1 - Pan), std::sqrt(1 + Pan), Amp,
            std::exp(-1.f / (Rate * Seconds)), Cut, Tone, std::cos(Phase), std::sin(Phase)};
    }
};
}
