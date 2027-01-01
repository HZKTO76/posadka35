// №76. Обратный путь от «Сосен» к гаражу БПАН, локальные метры UE.
// Используем те же проверенные участки №71. Дороги © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaRelayGuide.h"
#include <array>
#include <span>

namespace PosadkaSilence
{
using PosadkaRelay::Point;
using PosadkaRelay::Radius;
inline constexpr auto Route=[]
{
    auto Way=std::to_array(PosadkaRelay::Route);
    std::reverse(Way.begin(),Way.end());
    return Way;
}();
inline constexpr Point Venue=Route.back();
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}

inline PosadkaRelay::Hint Guide(double X,double Y,double FX=1.,double FY=0.)
{
    // У ворот перед гаражом обход по дуге, не срезаем через ряд.
    const double Reach=std::clamp(.30*Distance(X,Y),Radius,6.);
    const auto H=PosadkaStreetGuide::Guide(std::span<const Point>(Route),X,Y,Reach);
    const double DX=H.Ahead.X-X,DY=H.Ahead.Y-Y;
    const double Angle=DX*DX+DY*DY>1.e-8 ? std::atan2(FX*DY-FY*DX,FX*DX+FY*DY):0.;
    return {H.Ahead,H.Metres,H.OnRoute,Angle};
}
}
