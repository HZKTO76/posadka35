// №46 «Старая смена». Грунтовая обочина Пустораменской перед переездом.
// Оси UE, метры и радианы. Heading — парковочный курс, при входе он свободный.
// Tests/SidingRoad.py. Дороги © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaLetterRoad.h"

namespace PosadkaSiding::Road
{
using PosadkaMothersYard::Road::Point;
inline constexpr Point Start=PosadkaMothersYard::Road::Yard;
inline constexpr Point Stop{67.937204,202.469057};
inline constexpr double Radius=1.3;
inline constexpr double Heading=-.003267962222675;
}
