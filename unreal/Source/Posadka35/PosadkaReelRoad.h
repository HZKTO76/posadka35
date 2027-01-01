// №80. От седьмой будки через переезд к ДК. Метры UE, Tests/ReelRoad.py.
// Дороги © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaHaltRoad.h"
#include "PosadkaStreetGuide.h"
#include <array>

namespace PosadkaReel
{
using Node=PosadkaSpot::Road::Point;
// Стоянка №51 и №78 со сдвигом на 20 см от потока, как в №36.
inline constexpr Node Venue{47.416027,-635.839686};
inline constexpr double Radius=PosadkaSpot::Road::Radius;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}

inline constexpr auto Route=std::to_array<Node>({
    PosadkaHalt::Venue,
    {41.065550,306.930171},
    {43.135106,309.695192},
    {46.321722,310.153594},
    {48.484323,308.897589},
    {49.637074,306.408813},
    {50.358112,292.423085},
    {52.798707,267.159462},
    {55.462136,249.927407},
    {58.701849,220.795709},
    {58.397061,159.600699},
    {64.927160,104.917153},
    {98.264415,-112.374236},
    {110.357037,-217.527656},
    {96.734248,-240.365668},
    {46.668945,-303.639356},
    {42.263161,-327.951025},
    {42.400000,-356.595265},
    {47.002586,-494.028808},
    {46.469778,-510.032323},
    {47.199938,-531.067493},
    {48.946741,-553.073758},
    {50.736267,-604.469045},
    {47.457221,-622.694814},
    Venue,
});

struct Bearing {double Metres,Angle;bool OnRoute;};
inline Bearing Guide(double X,double Y,double FX=1.,double FY=0.)
{
    // Держим стрелку на дуге разворота, затем плавно увеличиваем
    // опережение до 12 м. У ДК укорачиваем его на съезде к обочине.
    const double Reach=std::clamp(.30*Distance(X,Y),Radius,std::clamp(3.5+.4*(294.-Y),3.5,12.));
    const auto G=PosadkaStreetGuide::Guide(std::span<const Node>(Route),X,Y,Reach);
    const double DX=G.Ahead.X-X,DY=G.Ahead.Y-Y;
    return {G.Metres,std::atan2(FX*DY-FY*DX,FX*DX+FY*DY),G.OnRoute};
}
}
