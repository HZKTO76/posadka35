// №37. Из ДК к ларьку №2. Машина остаётся в привокзальном кармане №7.
// Метры UE. Проверка в Tests/WarmRoad.py. © Участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaGate.h"
#include "PosadkaSpotRoad.h"

namespace PosadkaWarm::Road
{
using PosadkaSpot::Road::Point;
inline constexpr Point Bay{PosadkaGate::Visit::BayX,PosadkaGate::Visit::BayY};
inline constexpr double Radius=2.2;
}
