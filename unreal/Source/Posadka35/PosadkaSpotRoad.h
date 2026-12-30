// №36. От магазина или боксов №35 на стоянку у ДК, локальные метры UE.
// Проверка в Tests/SpotRoad.py. Данные © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaDeliveryRoad.h"

namespace PosadkaSpot::Road
{
using PosadkaDelivery::Road::Point, PosadkaDelivery::Road::Shop, PosadkaDelivery::Road::Garage;
inline constexpr Point DK{47.615984,-635.835536};
inline constexpr double Radius=2.2;
}
