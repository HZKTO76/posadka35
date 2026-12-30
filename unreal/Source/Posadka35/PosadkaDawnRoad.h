// №28. Вымышленные места встреч на существующей дорожной сети.
// Локальные метры UE, не GPS и не адреса. Проверка в Tests/DawnRoad.py.
// Данные © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include <cmath>

namespace PosadkaDawn::Road
{
struct Point {double X,Y;};
inline constexpr double Radius=2.20;
inline constexpr Point Start{-266.537481,-772.827038};   // Стоянка Читырки у ЦРБ из №21.
inline constexpr Point Window{-955.176057,-366.228835}; // Ленинградская, перед мостом.
inline constexpr Point Motel{-515.00423,1804.27737};     // Конец дороги №22.
inline constexpr Point Foundry{-509.876051,275.393180}; // Карман на Каменной.
inline constexpr Point Lift{-242.642977,870.164014};    // Пустораменская.

inline constexpr Point Target(int Route)
{
    return Route==1 ? Window:Route==3 ? Foundry:Route==4 ? Lift:Motel;
}

inline double Distance(Point A,int Route)
{
    const auto B=Target(Route);
    return std::hypot(A.X-B.X,A.Y-B.Y);
}
}
