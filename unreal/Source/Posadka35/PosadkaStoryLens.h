// Стоящая 2114. Локальные сантиметры UE, +X вперёд, водитель со стороны −Y.
// Угол горизонтальный в градусах. Для 2,39:1 сохраняем горизонтальный охват.
#pragma once
#include <algorithm>

namespace PosadkaStory
{
enum class Shot { Establish, Wheel, Driver, Rear, Witness };
struct View { double X,Y,Z,AimX,AimY,AimZ,Fov; };

// Мягкое заполнение у лица следует за интенсивностью дневного света.
// Ночной минимум соответствует рассеянному свету приборов.
inline float FillLumens(double SunLux)
{
    return 2.4f+.008f*float(std::clamp(SunLux,0.,65000.));
}

// T — время от начала текущего плана, делённое на четыре секунды.
inline View Frame(Shot Id,double T)
{
    // Плавная остановка тележки и поворота в точке склейки. Без изменения фокусного.
    const double U=T>0. ? std::min(T,1.) : 0.;
    const double S=U*U*U*(10.+U*(-15.+6.*U));
    const auto Move=[S](double A,double B){return A+(B-A)*S;};
    switch (Id)
    {
    case Shot::Wheel:
        // Опускаемся до оси колеса. Открывается плоскость диска и кромка арки.
        return {Move(196,152),Move(-250,-262),Move(42,30),Move(132,126),-77,Move(31,30),48};
    case Shot::Driver:
        // Лицо в боковом окне перед средней стойкой, свободное место вдоль взгляда.
        return {Move(197,163),Move(-151,-161),Move(111,116),Move(-5,-12),Move(-43,-44),Move(105,107),39};
    case Shot::Witness:
    {
        // Ответный план со стороны пассажира. Общий план или фонарь
        // отделяет его от обратного ракурса на водителя.
        auto V=Frame(Shot::Driver,T);
        V.Y=-V.Y;
        V.AimY=-V.AimY;
        return V;
    }
    case Shot::Rear:
        // От угла левого фонаря к пятой двери, номер и фонарь остаются в кадре.
        return {Move(-339,-353),Move(-161,-118),Move(87,80),Move(-185,-187),-29,Move(78,81),39};
    case Shot::Establish:
    default:
        return {Move(541,462),Move(-505,-527),Move(121,106),Move(16,13),Move(-13,-14),Move(66,65),45};
    }
}
}
