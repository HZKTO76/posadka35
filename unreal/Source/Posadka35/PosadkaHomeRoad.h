// №34. Вымышленные остановки на дорогах Харовска, локальные метры UE.
// Ash совпадает со стоянкой у калитки №20. Проверка в Tests/HomeRoad.py.
// Данные © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaDawnRoad.h"

namespace PosadkaHome::Road
{
using PosadkaDawn::Road::Point;
inline constexpr Point Ash{217.677365,558.130513};
inline constexpr Point Roma{208.333123,620.059840};
inline constexpr double Radius=2.20;
}
