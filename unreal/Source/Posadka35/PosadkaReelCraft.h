// №80. Откидные кресла первого ряда. Внутри второго под подушкой
// Антон примотал салазки от студийного рэка с конвертом и диском №23.
#pragma once
#include "PosadkaReelProps.h"
#include "PosadkaReelSet.h"
#include "PosadkaHaltSet.h"

namespace PosadkaReel
{
namespace Upholstery
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::FirstDeck::Detail::Disk;
using PosadkaContract::Set::Detail::Type;
constexpr Finish Plush{0x73191b,.95f,.002f},Nap{0x611114,.98f,.001f},
    Seam{0x3d090b,.92f,.001f},Edge{0x911d16,.89f,.003f},Pewter{0x30343b,.47f,.6f},
    Brass{0xc08236,.38f,.74f},Beech{0x6e2f11,.42f,.009f},Card{0xd0ae72,.95f,.001f},
    Stamp{0x1b273e,.72f,.008f},Torn{0x956833,.91f,.005f};

inline Mesh Row()
{
    Mesh M;
    for (int J=-3;J<=4;++J)
    {
        const double Y=66.*J;
        const bool Near=J>=-1 && J<=2;
        const int N=Near ? 8:4;
        Shell(M,{-17.,Y,77.},Axis::Face,59.,70.,4.7,6.,Beech,N,1.2);
        Shell(M,{-17.1,Y,77.},Axis::Back,56.,65.6,4.6,8.,Plush,N,1.8);
        for (int I=-3;I<=3;++I)
            Shell(M,{-13.,Y+7.72*I,77.},Axis::Back,7.63,60.-.42*I*I,2.3,3.79,
                  I%2 ? Plush:Nap,N,1.52);
        for (double S:{-1.,1.})
        {
            Tube(M,Seam,.32,7,3.,{{-11.7,Y+22.*S,45.},{-11.7,Y+27.*S,49.},
                {-11.7,Y+27.*S,102.},{-11.7,Y+21.*S,107.}});
            for (double Z:{52.,95.}) Disk(M,{-21.61,Y+24.*S,Z},.69,.32,Brass,5);
        }
        Shell(M,{6.,Y,36.8},Axis::Top,56.,39.,2.8,4.3,Beech,N,.9);
        Shell(M,{6.,Y,39.35},Axis::Top,55.,41.2,5.5,5.4,Plush,N,2.43);
        Tube(M,Edge,.28,6,3.,{{-10.,Y-27.51,42.},{26.61,Y-27.51,42.},
            {26.61,Y+27.51,42.},{-10.,Y+27.51,42.}});
        if (Near)
        {
            for (int I=-20;I<=20;++I) if (std::abs(I)>=9)
                Stroke(M,{26.66,Y+I*1.09,42.6},.036,.51,.074,Seam);
            for (double S:{-1.,1.})
                Shell(M,{3.,Y+25.*S,37.2},Axis::Bottom,2.81,28.,2.7,1.,Pewter,4,.4);
        }
        const double Rail=Y-33.;
        Shell(M,{1.,Rail,.2},Axis::Top,9.,41.,1.1,2.1,Pewter,5,.4);
        Shell(M,{0.,Rail,1.2},Axis::Top,5.,19.,59.6,2.47,FramePaint,N,.8);
        for (double S:{-1.,1.})
        {
            Shell(M,{1.+S*15.,Rail,1.3},Axis::Top,2.8,2.8,.84,1.4,Steel,4);
            Tube(M,Pewter,1.28,9,4.,{{-16.,Rail,48.},{-11.,Rail,37.},{1.,Rail,30.},
                {15.,Rail,35.},{20.,Rail,62.}});
        }
        Shell(M,{5.,Rail,60.7},Axis::Top,9.2,47.6,4.31,4.3,Beech,N,1.28);
        Shell(M,{29.,Rail,62.69},Axis::Back,6.34,3.77,.34,.86,Brass,6);
        if (J==0 || J==1)
        {
            const auto A=M.Vertices.size();
            Pen{M,{}}.Text(J==0 ? U"2":U"1",2.62,Stamp);
            Yaw(M,A,{29.36,Rail,62.69},180.);
        }
    }
    return M;
}
inline Mesh DrawerBase()
{
    Mesh M;
    Shell(M,{},Axis::Bottom,13.8,15.4,.32,.7,Pewter,5,.12);
    for (double S:{-1.,1.})
    {
        Shell(M,{-9.,S*6.74,.02},Axis::Top,.36,32.9,1.82,.16,Steel,4);
        Shell(M,{-10.,S*6.4,1.61},Axis::Top,1.,30.,.28,.12,Nickel,4);
        Disk(M,{7.68,S*6.6,.9},.31,.91,Brass,5);
    }
    Shell(M,{7.35,0.,.83},Axis::Back,15.,3.2,.6,.45,Panel,4,.23);
    Tube(M,Nickel,.27,10,.86,{{7.86,-3.,.83},{9.41,-3.,.83},{9.41,3.,.83},{7.86,3.,.83}});
    for (double S:{-1.,1.}) Shell(M,{8.02,S*5.8,.85},Axis::Back,.81,.81,.15,.405,Brass);
    return M;
}
inline Mesh Letter(bool EdgePiece)
{
    Mesh M;
    const double X=EdgePiece ? 4.87:-1.63;
    Shell(M,{X,0.,.02},Axis::Top,11.7,EdgePiece ? 3.22:9.76,.23,.103,Card);
    const auto Label=EdgePiece ? U"УХОДИТЕ":U"ВМЕСТЕ";
    Type(M,{EdgePiece ? 4.93:2.12,0.,.262},Label,1.26,Stamp);
    if (EdgePiece)
    {
        for (int J=-10;J<=10;++J)
            Stroke(M,{3.292,.542*J,.265},.041,.341,.015,Torn);
    }
    else
    {
        for (double S:{-1.,1.})
        {
            Stroke(M,{-1.66,5.54*S,.263},9.23,.063,.016,Torn);
            Shell(M,{-2.39,4.85*S,.26},Axis::Top,1.9,7.8,.35,.31,Card,4);
        }
    }
    return M;
}
}

inline Set::Mesh Part(const Take&,int I)
{
    switch (I)
    {
    case Hall:return Set::Hall();
    case Booth:return Set::Booth();
    case Title:return Set::Premiere();
    case OrderCard:return Set::Frame();
    case Wanted:return Set::Notice();
    case Chairs:return Upholstery::Row();
    case Tray:return Upholstery::DrawerBase();
    case Slip:case Envelope:return Upholstery::Letter(I==Slip);
    case Phone:return PosadkaStory::Handset::Build();
    case Ticket:case StubEnd:
    {
        Set::Mesh M;
        PosadkaHalt::Set::Detail::Admit(M,I==StubEnd);
        PosadkaStarlet::Room::Craft::Yaw(M,0,{},90.);
        return M;
    }
    case Drive:
    {
        auto M=PosadkaStarlet::Find::Disk();
        for (auto& V:M.Vertices)
        {
            const float Y=V.Position[1],NY=V.Normal[1];
            V.Position[1]=V.Position[2]-5.f;V.Position[2]=-Y;
            V.Normal[1]=V.Normal[2];V.Normal[2]=-NY;
        }
        return M;
    }
    default:return {};
    }
}
}
