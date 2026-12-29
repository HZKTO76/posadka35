// Оба разреза в одной секции колеса до построения опоры пятки.
#pragma once
#include "PosadkaTyreCut.h"
#include "PosadkaTyreFailure.h"

namespace PosadkaTyres::Cut
{
// Резервируем память до чтения исходника, чтобы между разрезами
// не копировать собранные вершины всей боковины.
inline std::size_t CasingReserve(const Casing& Cord)
{
    return Cord.SecondTear>0. ? 2*ExtraNodes : ExtraNodes;
}

inline bool OpenCasing(Mesh& Shape,double Side,double Flange,const Casing& Cord,
                       bool Stamped,bool Print,bool Trail,bool Support)
{
    const bool First=Open(Shape,Side,Flange,Cord.Angle,Cord.Tear,Stamped,Print,Trail,Support);
    if (!(Cord.SecondTear>0.) || (!First && !Print)) return First;
    // В печати возможен промежуток между буквами на месте любой из
    // двух прорезей. На сплошной резине обязательны обе.
    const bool Second=Open(Shape,Side,Flange,Cord.SecondAngle,Cord.SecondTear,Stamped,Print,Trail,Support);
    return Print ? First || Second : Second;
}
}
