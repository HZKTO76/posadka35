// №93. Общая переносная секция оцепления в двух местах финала.
// Центры источников перед линзами заданы сразу в координатах площадки, см UE.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaCross::Cordon
{
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
inline constexpr Point Red{862.,-227.,159.},Blue{937.,-507.,159.};

namespace Detail
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
using PosadkaStarlet::Room::Craft::Pen;
using PosadkaStarlet::Room::Craft::Plaque;
using PosadkaStarlet::Room::Craft::Yaw;

constexpr Finish Galvanized{0x686f74,.36f,.75f},Feet{0x0d0c0b,.74f,.017f},
    BlackPaint{0x101315,.41f,.4f},Orange{0xfa3903,.46f,.02f},
    TapeWhite{0xe7e6dd,.22f,.17f},TapeRed{0xc80905,.24f,.16f},
    EnamelBlue{0x092d65,.28f,.23f},LightRed{0xfc1709,.13f,.03f},
    LightBlue{0x0846ff,.14f,.03f},Rose{0xff7551,.19f,.01f},Ice{0x51b6ff,.19f,.01f};

inline void Cone(Mesh& M,Point At,double Angle)
{
    const auto Begin=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Top,36.,36.,3.38,4.,Feet,5,.61);
    // Формованная горловина с внутренним скосом и две полосы плёнки.
    M.Part({0.,0.,3.38},Axis::Top,0.,0.,12,{{0.,16.,-60.,Feet},
        {.6,15.8,34.,Feet},{1.1,14.2,64.,Orange},{2.2,13.6,12.,Orange},
        {14.7,10.65,13.,Orange},{22.6,8.79,13.,TapeWhite},{31.,6.81,13.,Orange},
        {38.4,5.06,13.,TapeWhite},{44.,3.74,13.,Orange},{45.2,3.72,2.,Orange},
        {45.81,3.42,58.,Orange},{46.,2.89,86.,Orange},{45.9,2.53,123.,Orange},
        {45.53,2.38,174.,Orange},{43.,2.42,175.,Feet},{42.,2.11,114.,Feet}});
    for (double X:{-13.8,13.8}) for (double Y:{-13.8,13.8})
        Tube(M,BlackPaint,1.1,12,0.,{{X,Y,3.38},{X,Y,3.58}});
    Yaw(M,Begin,At,Angle);
}

// Масштаб: диаметр рассеивателя 21 см. Литой кожух с отбортовкой,
// концентрические призмы, светлый центр и крепёж скобы.
inline void Beacon(Mesh& M,double Y,bool Warm)
{
    const Finish Lens=Warm ? LightRed:LightBlue,Bulb=Warm ? Rose:Ice;
    M.Part({18.,Y,159.},Axis::Face,0.,0.,14,{{0.,7.6,-81.,BlackPaint},
        {.44,9.,-51.,BlackPaint},{3.4,11.64,-27.,BlackPaint},{8.,11.91,0.,BlackPaint},
        {8.61,12.51,-32.,Galvanized},{10.,12.51,0.,BlackPaint},
        {10.66,12.12,46.,BlackPaint},{10.87,10.69,86.,BlackPaint}});
    M.Part({7.13,Y,159.},Axis::Face,0.,0.,14,{{0.,10.39,-32.,Lens},
        {.88,10.36,3.,Lens},{1.36,9.9,51.,Lens},{1.98,8.76,68.,Bulb},
        {1.68,8.54,131.,Lens},{2.42,7.18,63.,Lens},{2.21,6.97,136.,Lens},
        {2.96,5.51,64.,Bulb},{2.75,5.34,142.,Lens},{3.47,3.61,71.,Lens},
        {3.68,2.34,84.,Bulb},{3.72,1.,89.,Bulb}});
    for (int I=0;I<6;++I)
    {
        const double A=2.*Pi*I/6.;
        Tube(M,Nickel,.39,8,0.,{{7.16,Y+11.32*std::cos(A),159.+11.32*std::sin(A)},
            {6.77,Y+11.32*std::cos(A),159.+11.32*std::sin(A)}});
    }
    Tube(M,Galvanized,1.02,12,2.88,{{12.,Y-13.,159.},{12.,Y-13.,144.},
        {12.,Y+13.,144.},{12.,Y+13.,159.}});
    Tube(M,Steel,1.52,14,0.,{{12.,Y-14.3,159.},{12.,Y+14.3,159.}});
    // Петля с запасом провода для регулировки наклона.
    Tube(M,Feet,.47,9,5.,{{18.,Y,156.},{24.,Y,155.},{24.,Y,136.},{12.,Y,133.}});
}

inline void Stand(Mesh& M,double Y,bool Warm)
{
    // Три раскоса сходятся на подвижной обойме. Разворот опор
    // сохраняет зазор до разметки и камня у края тротуара моста.
    Tube(M,Galvanized,2.21,20,0.,{{12.,Y,22.},{12.,Y,117.}});
    Tube(M,Nickel,1.72,20,0.,{{12.,Y,117.},{12.,Y,144.}});
    for (double Z:{24.,60.,117.,140.})
    {
        Tube(M,BlackPaint,3.34,20,0.,{{12.,Y,Z-2.6},{12.,Y,Z+2.6}});
        Tube(M,Trim,3.51,20,0.,{{12.,Y,Z+1.},{12.,Y,Z+2.}});
        Tube(M,Galvanized,.76,10,0.,{{15.,Y,Z},{18.4,Y,Z}});
        Tube(M,Feet,1.72,14,0.,{{18.4,Y,Z},{19.8,Y,Z}});
    }
    for (int I=0;I<3;++I)
    {
        const double A=Pi*((Warm ? -105.:75.)+120.*I)/180.;
        const auto P=[&](double R,double Z){return Point{12.+R*std::cos(A),Y+R*std::sin(A),Z};};
        Tube(M,Feet,3.44,20,0.,{P(32.,0.),P(32.,2.)});
        Tube(M,Trim,2.37,16,0.,{P(32.,1.86),P(32.,4.)});
        Tube(M,Galvanized,1.58,16,0.,{P(32.,3.3),P(2.55,60.)});
        Tube(M,Trim,.93,12,0.,{P(2.5,24.),P(22.91,20.8)});
        Tube(M,BlackPaint,1.98,16,0.,{P(23.8,19.08),P(22.03,22.48)});
    }
    Beacon(M,Y,Warm);
}

inline void Rail(Mesh& M,double Span,double Z)
{
    Shell(M,{8.,0.,Z},Axis::Face,2.*Span+12.,20.,4.,1.48,Galvanized,4,.47);
    Plaque(M,{4.,0.,Z},2.*Span+10.,18.,.24,.91,TapeWhite,4);
    // Плёнка с постоянным шагом наклеена на утопленную лицевую панель.
    for (int I=-5;I<=5;++I)
    {
        const auto K=Mesh::Index(M.Vertices.size());
        const double T=26.*I;
        for (Point P:{Point{3.71,T-12.5,Z-8.65},Point{3.71,T+.5,Z-8.65},
                      Point{3.71,T+12.5,Z+8.65},Point{3.71,T-.5,Z+8.65}})
            M.Add(P,{-1.,0.,0.},TapeRed);
        M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K,K+2,K+3});
    }
    for (double Y:{-Span,Span})
    {
        Shell(M,{8.,Y,Z},Axis::Back,8.4,15.2,6.76,2.1,Trim,3,.44);
        for (double H:{Z-5.,Z+5.})
        {
            Disk(M,{3.71,Y,H},1.39,.31,Trim,4);
            Tube(M,Nickel,.95,6,0.,{{3.4,Y,H},{2.6,Y,H}});
        }
    }
}

inline void Badge(Mesh& M)
{
    Shell(M,{3.7,0.,96.},Axis::Face,75.,38.,2.3,3.4,TapeWhite,5,.37);
    Plaque(M,{1.4,0.,96.},72.,35.,.48,2.67,EnamelBlue,4);
    // ДПС, трафарет по эмали.
    const Pen Draw{M,{.86,0.,96.}};
    Draw.Line(2.55,TapeWhite,{{-26.,-9.},{-23.2,1.},{-22.4,9.},{-13.,9.},{-13.,-9.}});
    Draw.Line(2.55,TapeWhite,{{-28.,-13.},{-28.,-9.},{-10.,-9.},{-10.,-13.}});
    Draw.Line(2.55,TapeWhite,{{-5.,-10.},{-5.,9.},{7.,9.},{7.,-10.}});
    Pen{M,{.86,20.,96.}}.Text(U"С",18.,TapeWhite);
    for (double Y:{-33.,33.}) for (double Z:{83.,109.}) Disk(M,{.92,Y,Z},.82,.43,Nickel,3);
}
}

inline Mesh Fence()
{
    using namespace Detail;
    Mesh M;
    const double DX=Blue.X-Red.X,DY=Red.Y-Blue.Y;
    const double Span=.5*std::hypot(DX,DY);
    Stand(M,Span,true);
    Stand(M,-Span,false);
    for (double Z:{81.,111.}) Rail(M,Span,Z);
    Badge(M);
    Yaw(M,0,{(Red.X+Blue.X)*.5,(Red.Y+Blue.Y)*.5,0.},std::atan2(DX,DY)*180./Pi);
    Cone(M,{742.,-247.,0.},7.);
    Cone(M,{787.,-422.,0.},-14.);
    Cone(M,{862.,-587.,0.},24.);
    return M;
}
}
