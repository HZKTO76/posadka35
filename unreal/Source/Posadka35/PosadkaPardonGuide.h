// №90 «Звонок без сирен». От стадиона к карману на Октябрьской площади.
// Метры UE. Tests/PardonRoad.py. Дороги © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaRoccoRoad.h"
#include "PosadkaStreetGuide.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace PosadkaPardon
{
using Node=PosadkaRocco::Node;
using Bearing=PosadkaRocco::Bearing;
inline constexpr Node Start=PosadkaRocco::Venue;
// На уровне метки площади у правого края стоит дом. После него
// есть свободное место в 24 м вдоль дороги и в 3,9 м от её оси.
inline constexpr Node Venue{-233.649958,-36.440749};
inline constexpr double Radius=2.2;
inline constexpr std::array<Node,12> Route{{
    Start,
    {-429.773688,-62.711962},
    {-429.904968,-86.042876},
    {-408.940836,-211.142079},
    {-406.909858,-213.337821},
    {-404.213242,-213.875261},
    {-227.045930,-161.759704},
    {-226.049502,-160.957067},
    {-224.787889,-157.686815},
    {-228.827726,-59.750749},
    {-233.578931,-41.939733},
    Venue
}};

inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}
inline Bearing Guide(double X,double Y,double FX=1.,double FY=0.)
{
    const double Reach=std::clamp(.3*Distance(X,Y),Radius,8.);
    const auto G=PosadkaStreetGuide::Guide(std::span<const Node>(Route),X,Y,Reach);
    const double DX=G.Ahead.X-X,DY=G.Ahead.Y-Y;
    return {G.Metres,std::atan2(FX*DY-FY*DX,FX*DX+FY*DY),G.OnRoute};
}
}
