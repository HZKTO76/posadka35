// №87. Площадка у стадиона, см UE. Пёс движется независимо от стационарного ограждения.
#pragma once
#include "PosadkaRoccoStage.h"
#include "PosadkaRoccoDog.h"
#include "PosadkaRoofCraft.h"

namespace PosadkaRocco
{
namespace Field
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Mesh;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaContract::Set::Detail::Type;
constexpr Finish Blue{0x0e3f56,.49f,.24f},Galv{0x535d5f,.52f,.5f},Rubber{0x151616,.87f,.014f},
    TrackBed{0x542824,.91f,.008f},Chalk{0xcbbca4,.94f,0.f},Puddle{0x22181a,.28f,.02f},
    Cone{0xcb310a,.52f,.008f},Timber{0x7a5030,.87f,.03f};
inline Mesh TrackLane()
{
    Mesh M;
    Noise N{8713};
    Stroke(M,{0.,0.,-5.4},2320.,2300.,10.,Rubber);
    Drapery(M,136,113,[](double U,double V)
    {
        const double X=U*1280.-640.,Y=535.-V*1070.;
        const double Z=.066*std::sin(X*1.43+Y)*std::cos(Y*1.7-X*.19);
        return Point{X,Y,Z-.08};
    },[&](double U,double V)
    {
        const double T=535.-V*1070.,X=U*1280.-640.;
        const double Band=std::exp(-std::pow((T-34.+X*.09)/41.,2));
        auto F=Shade(TrackBed,.63+.29*N.Next()+.14*Band);
        return F;
    });
    for (int I=-4;I<=4;++I)
    {
        const double Y=122.*I-38.;
        Stroke(M,{0.,Y,.018},1279.,4.82,.031,Chalk);
        for (int J=0;J<13;++J)
            Stroke(M,{N.Next()*1110.-555.,Y-2.+3.9*N.Next(),.04},.65+4.9*N.Next(),.63,.01,TrackBed);
    }
    for (int K=0;K<130;++K)
    {
        const double X=N.Next()*816.-408.,Y=N.Next()*320.-160.;
        if (std::abs(Y+38.)<5. || std::abs(Y-84.)<5.) continue;
        Shell(M,{X,Y,.011},Axis::Top,1.+2.1*N.Next(),.51+.42*N.Next(),.04,.22,
              K%3==0 ? Puddle:Shade(TrackBed,.73+N.Next()*.34),3,.01);
    }
    return M;
}
inline Mesh Fence()
{
    Mesh M;
    for (int I=-3;I<=3; ++I)
    {
        const double X=I*177.;
        Tube(M,Blue,3.15,14,0.,{{X,196.,0.},{X,196.,192.}});
        Tube(M,Galv,3.41,14,0.,{{X,196.,189.},{X,196.,193.}});
        Shell(M,{X,196.,1.},Axis::Top,15.,15.,1.86,1.2,Galv,4,.45);
        for (double DX:{-5.,5.}) for (double DY:{-5.,5.})
            Tube(M,Galv,.92,6,0.,{{X+DX,196.+DY,1.9},{X+DX,196.+DY,3.1}});
    }
    for (double Z:{12.,112.,180.})
        Tube(M,Blue,1.85,11,0.,{{-540.,192.,Z},{540.,192.,Z}});
    for (int I=-102;I<=102;++I)
    {
        const double X=5.2*I;
        Tube(M,Galv,.21,5,0.,{{X,193.8,10.},{X,193.8,182.}});
    }
    for (int I=0;I<14;++I)
    {
        const double Z=14.+12.8*I;
        Tube(M,Galv,.18,5,0.,{{-533.,194.1,Z},{533.,194.1,Z}});
    }
    // Знак на стойках, с кантом и винтами.
    const auto Sign=M.Vertices.size();
    Plaque(M,{0.,0.,0.},237.,51.,1.22,3.,Chalk);
    Plaque(M,{-1.25,0.,0.},233.,47.,1.1,2.5,Blue);
    Type(M,{-2.42,0.,7.},U"ХАРОВСК",15.,Chalk,false);
    Type(M,{-2.42,0.,-12.},U"ПОКАЗ  35",7.,Chalk,false);
    for (double Y:{-111.,111.}) for (double Z:{-19.,19.})
        Tube(M,Galv,.84,7,0.,{{-2.39,Y,Z},{-2.96,Y,Z}});
    Yaw(M,Sign,{140.,189.,141.},90.);
    for (int I=-1;I<=1;++I)
    {
        const double X=345.*I;
        for (double DX:{-110.,110.})
        {
            Tube(M,Galv,2.5,12,6.,{{X+DX,361.,1.},{X+DX,361.,42.},{X+DX,401.,42.},{X+DX,417.,86.}});
            Tube(M,Galv,2.3,12,0.,{{X+DX,397.,0.},{X+DX,397.,43.}});
        }
        for (int K=0;K<4;++K)
            Shell(M,{X,363.+11.*K,45.},Axis::Top,322.,10.,3.7,1.54,Timber,4,.61);
        for (int K=0;K<2;++K)
            Stroke(M,{X,405.+K*4.,62.+K*14.},322.,3.2,12.,Timber);
    }
    return M;
}
inline Mesh Equipment()
{
    Mesh M;
    for (const auto A:{Point{338.,111.,0.},Point{368.,-129.,0.},Point{-147.,138.,0.},Point{-203.,-147.,0.}})
    {
        const auto Begin=M.Vertices.size();
        Shell(M,{0.,0.,1.2},Axis::Top,31.,31.,2.3,2.9,Rubber,6,.41);
        M.Part({0.,0.,2.3},Axis::Top,0.,0.,12,{{0.,12.,-25.,Cone},{.65,11.76,14.,Cone},
            {12.1,9.13,13.,Cone},{12.16,9.13,13.,Chalk},{17.39,7.93,13.,Chalk},{17.46,7.91,13.,Cone},
            {26.3,5.88,13.,Cone},{26.34,5.88,13.,Chalk},{30.97,4.82,13.,Chalk},{31.06,4.79,13.,Cone},
            {37.98,3.19,13.,Cone},{38.7,2.72,62.,Cone},{38.76,2.24,84.,Rubber}});
        Yaw(M,Begin,A,A.Y*.4);
    }
    // Две стойки и съёмные перекладины для барьерного бега.
    for (double Y:{-88.,73.})
    {
        Shell(M,{424.,Y,1.4},Axis::Top,67.,8.,2.71,.91,Blue);
        Tube(M,Chalk,2.55,16,0.,{{424.,Y,2.},{424.,Y,101.}});
        for (int J=0;J<6;++J)
            Tube(M,Cone,2.7,16,0.,{{424.,Y,16.*J+10.},{424.,Y,16.*J+13.}});
    }
    for (double Z:{38.,76.})
    {
        Tube(M,Chalk,2.37,15,0.,{{420.,-96.,Z},{420.,82.,Z}});
        for (int J=0;J<7;++J)
            Tube(M,Cone,2.41,15,0.,{{420.,-93.+25.*J,Z},{420.,-83.+25.*J,Z}});
    }
    return M;
}
}
inline PosadkaStory::Handset::Mesh Part(int I)
{
    if (I==0) return Field::TrackLane();
    if (I==1) return Field::Fence();
    if (I==2) return Field::Equipment();
    if (I==3) return PosadkaRoof::Rooftop::Sky();
    return Dog::Build(I-DogBase);
}
}
