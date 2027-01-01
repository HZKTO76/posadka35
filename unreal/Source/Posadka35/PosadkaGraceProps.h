// №85. Только бобины заданы относительно своих осей. Жёлтый скотч
// у нулевого угла смотрит в сторону −X на неподвижный латунный указатель.
#pragma once
#include "PosadkaFirstCamera.h"

namespace PosadkaGrace
{
using PosadkaFirst::Point;
enum Prop { Suite,City,Gallery,Table,Lamps,Host,Deck,Supply,Takeup,Keycap,Total };
inline constexpr Point KeyTop{44.,61.,100.},SupplyHub{72.,29.,100.},
    TakeupHub{72.,61.,100.},CueMark{58.5,61.,103.};
inline constexpr double SupplyRadius=9.7,TakeupRadius=8.1;
}
