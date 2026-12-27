// Стерео мастерской, кадры PCM16 LR. Используется игрой и записью ролика.
#pragma once

#include "PosadkaAir.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace PosadkaSound
{
struct RoomTone
{
    static constexpr int Rate = Pneumatic::Rate;
    static constexpr int Channels = 2;
    static constexpr const char* Names[] = {"tick.0", "tick.1", "on", "wind", "gwind"};
    static constexpr int ClipCount = 5;
    std::vector<int16_t> Clips[ClipCount];

    void Reset()
    {
        for (auto& V : Voices) V = Voice{};
        SuspensionAir = Pneumatic{};
        AirPos = GustPos = Head = Next = Alternate = 0;
        Seed = 35;
        Air = Gust = Wet = Fade = 0;
        History.fill(0);
    }

    void Suspension(bool Up, double Strength = 1) { SuspensionAir.Move(Up, Strength); }

    // 1 — листание, 2 — установка. Те же уровни и разброс скорости, что в Sound.ui.
    void Trigger(int Event)
    {
        if (Event != 1 && Event != 2) return;
        const int Id = Event == 2 ? 2 : Alternate;
        if (Event == 1) Alternate ^= 1;
        Seed = Seed * 1664525u + 1013904223u;
        Voices[Next] = Voice{Id, 0, .965 + .07 * double(Seed >> 8) / 16777216.0};
        Next = (Next + 1) % Voices.size();
    }

    void Mix(int16_t* Output, int Frames)
    {
        for (int F = 0; F < Frames; ++F)
        {
            // Ворота приглушают верх уличного шума. Две петли разной длины
            // и небольшая разница уровней дают направление со стороны ворот.
            Air += .18f * (Loop(Clips[3], AirPos) - Air);
            Gust += .075f * (Loop(Clips[4], GustPos) - Gust);
            Fade = std::min(1.f, Fade + 1.f / 4800);
            const float Outside = Fade * (.046f * Air + .073f * Gust);
            float Dry = SuspensionAir.Sample();
            for (auto& V : Voices)
            {
                if (V.Id < 0) continue;
                const auto& Data = Clips[V.Id];
                const auto I = static_cast<std::size_t>(V.Pos);
                if (I + 1 >= Data.size()) { V.Id = -1; continue; }
                const float A = Data[I], B = Data[I + 1];
                Dry += (A + (B - A) * static_cast<float>(V.Pos - I)) * (V.Id == 2 ? .55f : .5f);
                V.Pos += V.Step;
            }

            // Первые отражения от потолка и стен через 14–33 мс. После
            // повторных отражений высокие частоты затухают быстрее.
            const auto Tap = [&](int Delay) { return History[(Head + 4096 - Delay) % 4096]; };
            const float Left = .17f * Tap(683) + .10f * Tap(1537) + .08f * Tap(2467);
            const float Right = .16f * Tap(929) + .11f * Tap(1411) + .08f * Tap(2953);
            Wet += .32f * (.35f * Tap(2287) + .23f * Tap(3307) - Wet);
            History[Head] = Dry + Outside + Wet;
            Head = (Head + 1) % 4096;
            Output[2 * F] = Pcm(Dry + Outside + Left);
            Output[2 * F + 1] = Pcm(Dry + Outside * .83f + Right);
        }
    }

private:
    Pneumatic SuspensionAir;
    struct Voice { int Id = -1; double Pos = 0, Step = 1; };
    std::array<Voice, 4> Voices{};
    std::array<float, 4096> History{};
    std::size_t AirPos = 0, GustPos = 0, Head = 0, Next = 0;
    int Alternate = 0;
    uint32_t Seed = 35;
    float Air = 0, Gust = 0, Wet = 0, Fade = 0;

    static int16_t Pcm(float Sample)
    {
        return static_cast<int16_t>(std::clamp(Sample, -32767.f, 32767.f));
    }

    static float Loop(const std::vector<int16_t>& Data, std::size_t& Pos)
    {
        constexpr std::size_t Crossfade = Rate / 40;
        if (Data.size() < Crossfade * 2) return 0;
        float Value = Data[Pos];
        if (Pos >= Data.size() - Crossfade)
        {
            const auto J = Pos - (Data.size() - Crossfade);
            Value += (Data[J] - Value) * (static_cast<float>(J) / Crossfade);
        }
        if (++Pos >= Data.size()) Pos = Crossfade;
        return Value;
    }
};
}
