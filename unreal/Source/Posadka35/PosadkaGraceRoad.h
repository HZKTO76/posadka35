// №85 «Барская милость». От моста к вымышленной башне у «Севера».
// Метры UE. Tests/GraceRoad.py. Дороги © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaBankYardRoad.h"
#include "PosadkaScoreGuide.h"
#include "PosadkaWharfRoad.h"

namespace PosadkaGrace
{
using Node=PosadkaWharf::Node;
inline constexpr auto Hotel=PosadkaBankYard::Road::Fork;
inline constexpr Node Venue{Hotel.X,Hotel.Y};
inline constexpr double Radius=PosadkaWharf::Radius;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}

// От того же места у Кубены сдаём назад по дуге №66. После стыка
// на Ленинградской по улице Свободы выходим на Ворошилова, затем на Советскую.
inline constexpr auto Route=[]
{
    constexpr auto Out=std::to_array<Node>({
        {-1042.826076,-385.948928},
        {-1029.021856,-385.800000},
        {-1015.720763,-378.901331},
        {-894.235750,-348.457146},
        {-860.971191,-337.176271},
        {-746.870729,-302.749090},
        {-713.076552,-293.725644},
        {-627.777763,-275.343909},
        {-616.021963,-270.167505},
        {-412.280495,-216.059556},
        {-409.266400,-217.146003},
        {-407.670690,-219.924284},
        {-398.414808,-314.239579},
        {-396.935090,-316.277880},
        {-394.861847,-317.208014},
        {-279.299683,-309.728952},
        {-169.283492,-305.961430},
        {45.719283,-303.610842},
        {48.126879,-302.032971},
        {97.755146,-238.896448},
        {110.205210,-218.220223},
        {106.719645,-186.003593},
        {100.179894,-163.616361},
        Venue,
    });
    constexpr int Back=22;
    static_assert(PosadkaScore::Route[Back-1].X==PosadkaScore::Shift.X &&
                  PosadkaScore::Route[Back-1].Y==PosadkaScore::Shift.Y);
    std::array<Node,Back+Out.size()> Points{};
    for (int I=0;I<Back;++I) Points[I]={PosadkaScore::Route[I].X,PosadkaScore::Route[I].Y};
    std::copy(Out.begin(),Out.end(),Points.begin()+Back);
    return Points;
}();
static_assert(Route.front().X==PosadkaWharf::Venue.X && Route.front().Y==PosadkaWharf::Venue.Y);

// На машине с низкой посадкой заметен стык двух участков Ворошилова.
// 60 м дают на 50 км/ч время на реакцию и снижение скорости до 22 км/ч.
inline bool ApproachSeam(double X,double Y,double FX,double FY)
{
    constexpr double Slope=.06472;
    const double Side=Y-(-312.033+Slope*(X+315.));
    return X>=-375. && X<=-310. && std::abs(Side)<=3.5 && FX+FY*Slope>.7;
}

struct Bearing {double Metres,Angle;bool OnRoute,Reverse;double BackMetres;};
inline Bearing Guide(double X,double Y,double FX=1.,double FY=0.)
{
    const auto G=PosadkaStreetGuide::Guide(std::span<const Node>(Route),X,Y,std::clamp(.3*Distance(X,Y),Radius,8.));
    const double DX=G.Ahead.X-X,DY=G.Ahead.Y-Y;
    Bearing Result{G.Metres,std::atan2(FX*DY-FY*DX,FX*DX+FY*DY),G.OnRoute,false,0.};
    if (PosadkaWharf::Distance(X,Y)<8.)
    {
        // Если водитель развернул машину при парковке, сдавать назад не нужно.
        const auto Exit=PosadkaScore::Guide(X,Y,FX,FY);
        Result.Reverse=Exit.Reverse;
        Result.BackMetres=Exit.BackMetres;
    }
    return Result;
}
}
