// №35. Вымышленные остановки на дорогах Харовска, локальные метры UE.
// Старт из двора №34, финиш у боксов №10. Проверка в Tests/DeliveryRoad.py.
// Данные © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaHomeRoad.h"

namespace PosadkaDelivery::Road
{
using PosadkaHome::Road::Point;
inline constexpr Point Start=PosadkaHome::Road::Roma;
inline constexpr Point Shop{-168.469320,72.271875};
inline constexpr Point Garage{36.,-1467.50};
inline constexpr double Radius=2.20;
}
