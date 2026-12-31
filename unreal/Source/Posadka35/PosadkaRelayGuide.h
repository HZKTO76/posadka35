// №71. Из гаража БПАН к проходной «Сосен». Метры UE, Tests/RelayRoad.py.
// Дороги © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaAirliftGuide.h"

namespace PosadkaRelay
{
using PosadkaSpot::Road::Point;
inline constexpr Point Venue=PosadkaAirlift::Field;
inline constexpr double Radius=PosadkaAirlift::Radius;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}

inline constexpr Point Route[]={
    PosadkaSpot::Road::Garage,
    {29.330000,-1467.500000},
    {28.392951,-1467.116968},
    {27.762152,-1466.693094},
    {27.053450,-1465.970242},
    {26.642128,-1465.331188},
    {26.277693,-1464.386750},
    {26.153127,-1463.637044},
    {26.192570,-1462.625501},
    {26.375135,-1461.887771},
    {26.683032,-1461.192951},
    {27.106906,-1460.562152},
    {27.633877,-1460.014542},
    {28.247933,-1459.566758},
    {28.930418,-1459.232407},
    {29.910778,-1458.980079},
    {30.922903,-1458.960639},
    {31.670000,-1459.100000},
    {37.418143,-1459.100000},
    {37.912977,-1458.941339},
    {84.501480,-1453.710003},
    {85.231614,-1453.875690},
    {153.410173,-1457.244979},
    {153.925654,-1457.106514},
    {300.041564,-1447.525143},
    {329.828575,-1445.212895},
    {362.647647,-1442.101286},
    {386.409129,-1441.166286},
    {387.119512,-1441.380281},
    {392.546704,-1442.024185},
    {395.453979,-1442.163599},
    {395.883344,-1442.060663},
    {416.609234,-1441.471301},
    {416.923756,-1441.367624},
    {422.665415,-1440.793459},
    {452.421348,-1436.437650},
    {485.243624,-1432.253560},
    {558.598929,-1423.433362},
    {559.227549,-1423.130272},
    {583.752448,-1416.342360},
    {584.449087,-1416.383837},
    Venue
};

struct Hint
{
    Point Ahead;
    double Metres;
    bool OnRoute;
    double Angle;
};

inline Hint Guide(double X,double Y,double FX=1.,double FY=0.)
{
    // В первом ряду виден разворот налево, перед проходной
    // сокращаем опережение до радиуса остановки. Угол в радианах.
    const double Reach=std::clamp(.30*Distance(X,Y),Radius,6.);
    const auto H=PosadkaStreetGuide::Guide(Route,X,Y,Reach);
    const double DX=H.Ahead.X-X,DY=H.Ahead.Y-Y;
    const double Angle=DX*DX+DY*DY>1.e-8 ? std::atan2(FX*DY-FY*DX,FX*DX+FY*DY):0.;
    return {H.Ahead,H.Metres,H.OnRoute,Angle};
}
}
