// №59. Рекомендованный путь. Место остановки Читырки у стадиона
// смещено от метки в карман. Последние метры отсчитываем до метки.
#pragma once
#include "PosadkaFundRoad.h"
#include "PosadkaFundRun.h"
#include "PosadkaStreetGuide.h"

namespace PosadkaFund::Road
{
inline std::span<const Node> Path(const Order& O)
{
    if (O.Trip) return ToStadium;
    if (O.Active()) return Home;
    return FromRoma;
}

inline PosadkaStreetGuide::Hint<Node> Guide(const Order& O,double X,double Y)
{
    // У боксов Читырка разворачивается на пятачке. Слишком дальняя
    // точка на встречной стороне дуги заставляет стрелку смотреть назад.
    const double Reach=O.Trip && Distance(X,Y)<20. ? 6.:12.;
    auto Hint=PosadkaStreetGuide::Guide(Path(O),X,Y,Reach);
    if (!Hint.OnRoute)
    {
        const auto Goal=O.Trip ? Stadium:Venue;
        Hint.Ahead={Goal.X,Goal.Y};
        Hint.Metres=std::hypot(Goal.X-X,Goal.Y-Y);
    }
    return Hint;
}
}
