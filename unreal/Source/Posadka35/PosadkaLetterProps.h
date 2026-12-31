// №42. Ворота с разъёмной петлёй и стол. Размеры в сантиметрах.
#pragma once
#include "PosadkaLetterStage.h"
#include "PosadkaWarmProps.h"
namespace PosadkaMothersYard::Props
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
constexpr Finish EnamelBlue{0x1e484e,.47f,.03f},Wear{0x795335,.75f,.02f},
    Inside{0x102925,.81f,.015f},Hinge{0x302522,.6f,.58f},News{0xe8dab6,.88f,.01f},BluePen{0x172552,.69f,.02f};
inline Mesh Gate()
{
    Mesh M;
    Noise Patina{512u};
    for (int I=0;I<9;++I)
    {
        const double Y=5.8+10.42*I,Z=138.-.0022*(Y-47.)*(Y-47.)+Patina.Next();
        Plaque(M,{4.,Y,(Z+8.)*.5},10.16,Z-8.,2.,.47,I%3 ? EnamelBlue:Inside,4);
        for (int J=0;J<10;++J)
        {
            const double Base=11.+Patina.Next()*101.;
            const double K=Patina.Next()*9.1-4.55;
            Pen{M,{1.98,Y,Base}}.Line(.046+.14*Patina.Next(),J%5 ? Inside:Wear,
                {{K,0.},{K+.08,3.5},{K-.04,4.4+Patina.Next()*9.}});
        }
        for (double H:{32.,111.})
            M.Part({1.95,Y,H},Axis::Face,0.,0.,5,{{-.1,.51,-61.,Nickel},{.15,.44,49.,Steel}});
    }
    for (double H:{32.,111.})
    {
        Stroke(M,{5.55,47.4,H},3.1,94.2,7.,Wear);
        Stroke(M,{1.66,11.2,H},.59,22.6,3.1,Hinge);
        Tube(M,Hinge,.82,10,0.,{{.1,0.,H},{1.54,2.41,H}});
        M.Part({0.,0.,H-2.97},Axis::Top,0.,0.,9,{{0.,1.24,-63.,Nickel},{.24,1.56,0.,Hinge},
            {4.15,1.56,0.,Hinge},{4.35,1.35,70.,Nickel}});
    }
    Tube(M,Wear,2.12,10,0.,{{8.67,5.,36.},{8.67,89.,107.}});
    Tube(M,Steel,.85,12,1.95,{{4.,23.,94.},{-9.,23.,94.},{-9.,39.,94.},{4.,39.,94.}});
    for (double Y:{23.,39.}) Plaque(M,{2.1,Y,94.},3.,5.,.6,.3,Hinge);
    return M;
}
inline Mesh Pin()
{
    Mesh M;
    M.Part({},Axis::Top,0.,0.,12,{{0.,.73,-58.,Steel},{.37,.83,4.,Nickel},{7.48,.83,0.,Steel},
        {7.55,1.83,-71.,Hinge},{8.15,1.83,0.,Hinge},{8.36,1.59,61.,Nickel}});
    for (auto& V:M.Vertices) V.Position[2]-=1.5f;
    return M;
}
inline Mesh Bench()
{
    Mesh M;
    for (double H:{32.,111.})
    {
        Stroke(M,{38.,28.,H},1.3,6.4,17.,Hinge);
        for (double D:{-8.14,2.58})
            M.Part({36.,34.,H+D},Axis::Top,0.,0.,11,{{-.85,1.25,-66.,Steel},{-.69,1.5,0.,Hinge},
                {.51,1.5,0.,Hinge},{.71,1.23,50.,Steel}});
        Tube(M,Hinge,.72,9,.6,{{38.,27.,H+2.58},{36.,31.,H+2.58},{36.,33.,H+2.58}});
    }
    for (double Y:{-97.,3.}) for (double X:{31.,70.})
        Stroke(M,{X,Y,48.6},5.,5.,97.2,Ash);
    for (int I=0;I<5;++I)
    {
        const double X=30.9+I*9.8;
        Plaque(M,{X,-47.,96.9},114.,9.72,3.1,.58,I%2 ? Ash:Elm,5,Axis::Top);
        for (int J=0;J<14;++J)
            Pen{M,{X-4.+.58*J,-71.+2.31*J,100.015},true}.Line(.035+(J%4)*.02,J%3 ? Grain:Wear,
                {{-27.,0.},{-15.,.11},{7.,.02},{20.,-.09},{37.,.03}});
        for (double Y:{-97.,3.})
            M.Part({X,Y,99.87},Axis::Top,0.,0.,6,{{0.,.46,-40.,Hinge},{.19,.411,56.,Nickel}});
    }
    for (double Y:{-75.,-1.})
    {
        const double X=56.;
        M.Part({X,Y,100.04},Axis::Top,0.,0.,16,{{0.,5.79,-71.,EnamelBlue},{.41,6.63,7.,Sheet},
            {.85,7.,16.,Porcelain},{.93,6.84,100.,Jade},{.41,5.22,105.,Sheet}});
        M.Part({X,Y,100.47},Axis::Top,0.,0.,15,{{0.,2.7,-60.,Porcelain},{.57,3.4,-8.,Sheet},
            {7.84,4.33,-5.,Porcelain},{8.2,4.34,0.,Jade},{8.38,4.1,96.,Lace},
            {8.12,3.96,175.,Porcelain},{7.33,3.89,149.,Wear},{7.3,3.7,86.,Bottle}});
        Tube(M,Porcelain,.57,10,1.14,{{X+3.41,Y,102.8},{X+6.9,Y,102.6},{X+6.9,Y,107.3},{X+3.93,Y,107.1}});
    }
    return M;
}
inline Mesh Envelope()
{
    Mesh M;
    Plaque(M,{},22.,11.4,.18,.08,Paper,3,Axis::Top);
    Plaque(M,{0.,0.,.18},21.76,11.28,.07,.08,News,3,Axis::Top);
    Pen P{M,{0.,0.,.27},true};
    P.Line(.045,BluePen,{{-9.2,-1.1},{6.8,-1.1}});
    P.Line(.045,BluePen,{{-9.2,-3.6},{6.8,-3.6}});
    Pen{M,{.02,-1.3,.281},true}.Text(U"ХАРОВСК",1.62,BluePen,.14);
    for (int I=0;I<6;++I)
    {
        const double A=I*1.14-9.5;
        P.Line(.045,Vermilion,{{A,3.7},{A+1.,3.7},{A+1.,2.15},{A,2.15},{A,3.7}});
    }
    Plaque(M,{3.47,8.12,.26},3.6,3.41,.041,.08,Jade,3,Axis::Top);
    Pen{M,{3.49,8.14,.32},true}.Star(1.17,Paper);
    for (int I=0;I<13;++I)
    {
        const double Y=-8.3+I*.92;
        P.Line(.068,BluePen,{{Y,-3.11},{Y+.36,-2.41-std::sin(I*4.)*.32},{Y+.38,-3.12},{Y+.98,-2.84}});
    }
    return M;
}
inline Mesh Postmark()
{
    Mesh M;
    Pen{M,{-2.12,8.13,.288},true}.Text(U"035",1.37,Maroon);
    Pen{M,{0.,0.,.29},true}.Line(.101,Maroon,{{5.31,-3.6},{5.31,-.56},{10.53,-.56},{10.53,-3.6},{5.31,-3.6}});
    return M;
}
inline Mesh Second()
{
    Mesh M;
    M.Part({0.,-3.,0.},Axis::Top,1.35,1.23,7,{{0.,1.,-60.,Hinge},{.32,1.,5.,EnamelBlue},
        {.85,1.,0.,EnamelBlue},{1.,.9,71.,Jade}});
    Pen{M,{0.,-3.,1.04},true}.Text(U"2",2.7,News);
    Stroke(M,{0.,1.87,.34},1.8,6.,.56,Nickel);
    Stroke(M,{.47,2.24,.63},.29,5.3,.02,Steel);
    for (int I=0;I<5;++I) Stroke(M,{-1.,I*.77+1.,.35},.33+(I%3)*.26,.51,.48,Steel);
    return M;
}
inline std::array<Mesh,Total-1> Objects(){return {Bench(),Gate(),Pin(),Envelope(),Second(),Postmark()};}
}
