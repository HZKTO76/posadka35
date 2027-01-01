// №87 «Рокко, ко мне». От стоянки у «Севера» к воротам стадиона.
// Метры UE. Tests/RoccoRoad.py. Дороги © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaFundRoad.h"
#include "PosadkaGraceRoad.h"
#include "PosadkaStreetGuide.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>

namespace PosadkaRocco
{
using Node=PosadkaFund::Road::Node;
inline constexpr Node Start{PosadkaGrace::Venue.X,PosadkaGrace::Venue.Y};
// В №59 отсчёт шёл до метки стадиона. Здесь цель в самом кармане,
// в 3,85 м от старой метки, чтобы стрелка не вела обратно на полосу.
inline constexpr Node Venue=std::end(PosadkaFund::Road::ToStadium)[-1];
inline constexpr double Radius=2.2;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}

inline constexpr auto Route=[]
{
    constexpr auto& Way=PosadkaFund::Road::ToStadium;
    // Первые метры прямо по курсу остановки в №85, затем выезд на Советскую.
    constexpr int Join=33;
    static_assert(Way[Join].X==99.148508 && Way[Join].Y==-153.538905);
    std::array<Node,1+std::size(Way)-Join> Nodes{};
    Nodes[0]=Start;
    std::copy(Way+Join,std::end(Way),Nodes.begin()+1);
    return Nodes;
}();

struct Bearing {double Metres,Angle;bool OnRoute;};
inline Bearing Guide(double X,double Y,double FX=1.,double FY=0.)
{
    const double Reach=std::clamp(.3*Distance(X,Y),Radius,8.);
    const auto H=PosadkaStreetGuide::Guide(std::span<const Node>(Route),X,Y,Reach);
    const double DX=H.Ahead.X-X,DY=H.Ahead.Y-Y;
    return {H.Metres,std::atan2(FX*DY-FY*DX,FX*DX+FY*DY),H.OnRoute};
}
}
