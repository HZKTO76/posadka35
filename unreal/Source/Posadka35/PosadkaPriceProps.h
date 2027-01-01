// №84. Селектор и диктофон стоят в кабинете у окна выдачи. Координаты в сантиметрах.
#pragma once
#include "PosadkaWharfProps.h"
namespace PosadkaPrice
{
using PosadkaFirst::Point;
enum Prop { Selector=PosadkaWharf::Total,Keycap,CallLight,LiveLight,Recorder,RecordLight,Total };
inline constexpr Point KeyTop{44.,61.,100.};
inline constexpr Point Phone{46.,-42.,95.};
}
