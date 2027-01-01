// №86. Люк и сигнальная лента вращаются на собственных осях.
#pragma once
#include "PosadkaFirstCamera.h"

namespace PosadkaRoof
{
using PosadkaFirst::Point;
enum Prop {Base,City,Plant,Signals,Host,Lug,Cabinet,Lid,Streamer,Keycap,Total};
inline constexpr Point Hinge{95.,49.,96.},Vane{82.,19.,137.},KeyTop{44.,61.,100.};
}
