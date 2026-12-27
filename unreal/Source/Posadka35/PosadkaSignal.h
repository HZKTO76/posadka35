// У светофора и водителей одни часы. Направление машины не меняет фазу улицы.
#pragma once

#include <cmath>

namespace PosadkaSignal
{
enum class Color { Red, RedYellow, Yellow, Green, Off };

// Центры оснований на тротуарах, см UE. Локальная ось +X направлена к водителю.
// Сверяем со стойками signalPosts и высотами surf в tools/test/unreal-signal.mjs.
struct Post
{
    double X,Y,Z,Yaw;
    int Axis;
};
inline constexpr Post Posts[] = {
    {7169.10461,-96689.96622,-381.77880,  93.40955871,1},
    {6192.61306,-98419.71288,-376.97082, -87.80155621,1},
    {5832.79038,-97154.54757,-388.30915,-177.66775203,2},
    {7554.78734,-97949.02810,-369.00999,   3.42518385,2},
};
inline constexpr double LensX = 22.2;
inline constexpr double LensZ[] = {306.,279.,252.};

inline Color At(double Seconds, int Axis)
{
    // 1 — ул. Энергетиков, 2 — ул. Прокатова и Южная ул.
    if (Axis != 1 && Axis != 2) return Color::Off;
    double T = std::fmod(Seconds + (Axis == 2 ? 18. : 0.), 36.);
    if (T < 0.) T += 36.;
    if (T < 14.) return Color::Green;
    if (T < 17.) return Color::Yellow;
    // В Light.st из js/yard.js на самой границе 34,6 ещё горит только красный.
    return T > 34.6 ? Color::RedYellow : Color::Red;
}

inline bool Stop(double Seconds, int Axis)
{
    const Color Phase = At(Seconds, Axis);
    return Phase != Color::Green && Phase != Color::Off;
}

// Биты линз сверху вниз. Красный с жёлтым не разрешает движение.
constexpr int Lamps(Color Phase)
{
    switch (Phase)
    {
        case Color::Red: return 1;
        case Color::RedYellow: return 3;
        case Color::Yellow: return 2;
        case Color::Green: return 4;
        default: return 0;
    }
}
}
