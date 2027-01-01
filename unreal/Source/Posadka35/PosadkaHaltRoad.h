// №79. От ДК до правой обочины Пустораменской за переездом.
// Tests/HaltRoad.py, метры UE. Дороги © участники OpenStreetMap, ODbL 1.0.
// Седьмая будка — вымышленное место встречи.
#pragma once
#include "PosadkaSpotRoad.h"
#include "PosadkaStreetGuide.h"
#include <array>

namespace PosadkaHalt
{
using Node=PosadkaSpot::Road::Point;
inline constexpr Node Venue{42.335754,292.744498};
inline constexpr double Radius=2.2;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}

inline constexpr auto Route=std::to_array<Node>({
    PosadkaSpot::Road::DK,
    {47.668615,-638.371218},
    {53.309277,-662.244461},
    {54.206089,-712.392646},
    {56.868857,-740.340819},
    {57.173580,-758.502305},
    {55.691393,-760.810110},
    {53.124371,-761.776154},
    {49.900966,-760.535969},
    {48.593765,-757.593881},
    {48.830585,-755.335505},
    {52.135351,-745.509425},
    {50.517670,-603.397384},
    {48.830736,-550.955156},
    {47.085645,-528.957730},
    {46.638855,-513.377786},
    {47.602614,-508.390227},
    {42.364182,-354.421938},
    {42.400000,-326.526968},
    {47.123069,-302.911255},
    {97.717456,-238.944214},
    {110.026802,-218.513515},
    {110.342192,-216.565712},
    {97.977553,-110.238797},
    {64.637257,107.060156},
    {58.302130,161.333425},
    {58.602785,222.552228},
    {55.180711,252.059144},
    {52.244083,273.006125},
    {42.901402,287.622096},
    Venue,
});

struct Bearing {double Metres,Angle;bool OnRoute;};
inline Bearing Guide(double X,double Y,double FX=1.,double FY=0.)
{
    // Сокращаем опережение на развороте у Прокатова и у самой стоянки.
    const double Reach=std::clamp(.30*Distance(X,Y),Radius,std::clamp(3.5+.4*(Y+749.),3.5,12.));
    const std::span<const Node> Path(Route);
    auto G=PosadkaStreetGuide::Guide(Path,X,Y,Reach);
    // Обратный путь пересекает выезд от ДК. Курс машины определяет,
    // предстоит ли разворот и нужно ли добавить расстояние от его вершины.
    if (G.OnRoute && Y<-625. && Y>-750. && std::abs(FY)>.65)
    {
        constexpr std::size_t Apex=7;
        const bool Outbound=FY<0.;
        const auto Lane=Outbound ? Path.first(Apex+1):Path.subspan(Apex);
        const auto H=PosadkaStreetGuide::Guide(Lane,X,Y,Reach);
        if (H.OnRoute)
        {
            G=H;
            if (Outbound)
                for (std::size_t I=Apex+1;I<Path.size();++I)
                    G.Metres+=std::hypot(Path[I].X-Path[I-1].X,Path[I].Y-Path[I-1].Y);
        }
    }
    const double DX=G.Ahead.X-X,DY=G.Ahead.Y-Y;
    return {G.Metres,std::atan2(FX*DY-FY*DX,FX*DX+FY*DY),G.OnRoute};
}
}
