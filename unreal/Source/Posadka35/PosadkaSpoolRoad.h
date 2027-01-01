// №78. От стоянки «Севера» по Советской к студии в ДК. Метры UE.
// Дороги © участники OpenStreetMap, ODbL 1.0. Общий с №51 подъезд
// проходит по ул. Энергетиков и огибает шов покрытия у Y = −519 м.
#pragma once
#include "PosadkaBankYardRoad.h"
#include "PosadkaStudioRun.h"
#include <array>

namespace PosadkaSpool
{
using PosadkaStudio::Venue,PosadkaStudio::Radius,PosadkaStudio::Distance;
using Node=PosadkaStudio::Road::Node;
inline constexpr auto Route=[]
{
    constexpr auto Start=PosadkaBankYard::Road::Fork;
    constexpr Node Out[]={
        {Start.X,Start.Y},
        {99.280643,-154.684078},
        {100.261900,-141.496911},
        {96.525447,-110.303917},
        {98.166732,-107.534289},
        {101.008192,-106.628431},
        {103.767152,-107.760958},
        {105.179241,-110.654167},
        {104.990389,-113.281920},
        {99.647578,-124.094932},
        {99.569039,-125.279988},
    };
    constexpr auto& Way=PosadkaStudio::Road::Route;
    constexpr std::size_t Join=12;
    static_assert(Way[Join].X==110.257976 && Way[Join].Y==-218.030249);
    std::array<Node,std::size(Out)+std::size(Way)-Join> Path{};
    std::copy(std::begin(Out),std::end(Out),Path.begin());
    std::copy(std::begin(Way)+Join,std::end(Way),Path.begin()+std::size(Out));
    return Path;
}();
struct Bearing {double Metres,Angle;bool OnRoute;};
inline Bearing Guide(double X,double Y,double FX=1.,double FY=0.)
{
    // Обычное опережение на 12 м в середине разворота проведёт стрелку
    // через встречную полосу. У стоянки смотрим только до следующей дуги.
    const double Reach=Y>-175. ? 3.5:std::clamp(.30*Distance(X,Y),Radius,12.);
    const std::span<const Node> Path(Route);
    auto G=PosadkaStreetGuide::Guide(Path,X,Y,Reach);
    // Обе полосы на подъезде к перекрёстку находятся в одном коридоре
    // поиска. Не переносим водителя на обратный участок при смещении на метр.
    if (G.OnRoute && Y>-163. && Y<-115. && std::abs(FY)>.65)
    {
        constexpr std::size_t Apex=5;
        const bool Outbound=FY>0.;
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
