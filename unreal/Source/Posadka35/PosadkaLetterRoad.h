// №42. Вымышленный двор на Ворошилова. Оси UE, метры.
// Проверка обоих подъездов в Tests/LetterRoad.py.
// Дороги © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaSpotRoad.h"

namespace PosadkaMothersYard::Road
{
using PosadkaSpot::Road::Point;
inline constexpr Point Yard{-59.283578,-305.971702};
inline constexpr double Radius=2.2;
}
