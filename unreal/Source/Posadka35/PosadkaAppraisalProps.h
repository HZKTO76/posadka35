// №39. У пружинных весов раздельные стрелка, чаша и съёмный лоток.
#pragma once
#include "PosadkaAppraisalStage.h"
#include "PosadkaMarketProps.h"
#include "PosadkaDawnParcel.h"

namespace PosadkaAppraisal::Props
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
using P=PosadkaStory::Handset::Point;
inline Mesh Frame()
{
    Mesh M;
    for (double X:{-10.,10.}) for (double Y:{-10.,10.})
        M.Part({X,Y,0.},Axis::Top,0.,0.,5,{{0.,1.71,-79.,Rubber},{.72,1.69,14.,Rubber},{1.04,1.56,66.,Steel}});
    Plaque(M,{0.,0.,1.},27.,26.,1.7,2.,Jade,6,Axis::Top);
    M.Part({0.,0.,2.66},Axis::Top,4.,5.,8,{{0.,6.,-55.,Brass},{.64,5.94,19.,Jade},
        {2.,4.9,32.,Bottle},{8.48,4.5,5.,Pine},{9.3,4.35,47.,Jade},{9.5,4.,72.,Gilt}});
    for (double Y:{-1.,1.}) for (int J=0;J<5;++J)
        Plaque(M,{-10.1,Y*8.,4.63+J*.98},3.76,.35,.4,.15,Wire);
    // Плоский циферблат и отдельный завальцованный рант.
    M.Part({-9.,0.,8.},Axis::Face,0.,0.,22,{{0.,7.1,-58.,Bottle},{5.1,7.5,0.,Jade},
        {5.58,7.48,6.,Steel},{6.2,7.32,39.,Brass},{6.4,6.89,82.,Gilt},
        {6.32,6.65,108.,Dull},{6.,6.5,169.,Silk},{5.9,6.36,103.,Porcelain}});
    Pen FaceLine{M,{-14.94,0.,8.}};
    for (int I=0;I<=60;++I)
    {
        const double R=(150.-2.*I)*Pi/180.,C=std::cos(R),S=std::sin(R),L=I%5 ? 5.64:5.07;
        FaceLine.Line(I%5 ? .046:.097,I>=34 && I<=38 ? Bottle:Ink,{{C*L,S*L},{6.07*C,6.07*S}});
        if (I%10==0)
        {
            const char32_t Digit[]={char32_t(U'0'+I/10),0};
            Pen{M,{-14.956,4.39*C,8.+4.39*S}}.Text(Digit,.62,Ink);
        }
        if (I>=34 && I<38)
        {
            const double A=R-2.*Pi/180.;
            FaceLine.Line(.31,Jade,{{6.22*C,6.22*S},{6.22*std::cos(A),6.22*std::sin(A)}});
        }
    }
    FaceLine.Line(.045,Brass,{{-4.87,-1.62},{4.87,-1.62}});
    PosadkaDawn::Parcel::Bench::Print(M,{-14.96,0.,4.42},U"КГ",1.13,Ink,false);
    for (double S:{-1.,1.}) Disk(M,{-14.93,S*4.58,5.7},.28,.26,Steel,4);
    return M;
}
inline Mesh Arrow()
{
    Mesh M;
    Stroke(M,{2.17,0.,0.},7.65,.16,.18,Vermilion);
    Stroke(M,{-.99,0.,0.},1.06,.24,.55,Maroon);
    Disk(M,{0.,.09,0.},.43,.34,Brass,6);
    return M;
}
inline Mesh Platter()
{
    Mesh M;
    M.Part({0.,0.,0.},Axis::Top,0.,0.,12,{{-5.,2.36,-90.,Steel},{-2.2,2.47,11.,Nickel},
        {-1.18,8.3,-69.,Steel},{-.43,11.25,-56.,Nickel},{-.14,11.38,18.,Steel},
        {0.,11.17,89.,Nickel},{0.,10.75,90.,Dull},{0.,10.48,90.,Steel}});
    return M;
}
inline Mesh Box()
{
    Mesh M;
    Plaque(M,{},28.,22.,1.2,1.81,Elm,6,Axis::Top);
    Plaque(M,{0.,0.,1.16},26.,20.,.25,1.16,Bottle,6,Axis::Top);
    for (double S:{-1.,1.})
    {
        Stroke(M,{S*10.43,0.,1.36},.68,27.,1.35,Brass);
        Stroke(M,{0.,S*13.52,1.36},20.,.7,1.35,Brass);
        for (double D:{-1.,1.})
            M.Part({D*9.1,S*12.4,1.35},Axis::Top,0.,0.,4,{{0.,.38,0.,Dull},{.29,.37,23.,Gilt},{.45,.24,72.,Brass}});
        Tube(M,Brass,.53,8,2.,{{-7.,S*13.6,1.37},{-7.,S*17.,3.84},{7.,S*17.,3.84},{7.,S*13.6,1.37}});
        Tube(M,Grain,.78,12,0.,{{-5.,S*17.,3.84},{5.,S*17.,3.84}});
    }
    return M;
}
inline Mesh Desk()
{
    Mesh M;
    Plaque(M,{-2.,34.,0.},38.,28.,.52,1.78,Pine,8,Axis::Top);
    Plaque(M,{-6.,-30.,0.},17.,14.,.23,.82,Elm,5,Axis::Top);
    Plaque(M,{-6.,-30.,.21},16.,13.,.14,.11,Paper,4,Axis::Top);
    Pen{M,{-6.,-30.,.356},true}.Text(U"37 14",1.93,Silk);
    Pen PenLine{M,{-6.,-30.,.357},true};
    for (double Y:{-4.,3.8}) PenLine.Line(.049,Ink,{{-6.1,Y},{6.1,Y}});
    for (int I=0;I<48;++I)
    {
        const double J=-5.6+.23*I;
        PenLine.Line(.055+.025*(I%3),Ink,{{J,-3.51},{J,-2.66}});
    }
    return M;
}
inline Mesh PaperTrace()
{
    Mesh M;
    Pen Pencilled{M,{},true};
    for (int I=0;I<115;++I)
    {
        const double U=-5.34+.09*I,V=1.92+.26*std::cos(11.*I);
        Pencilled.Line(.03,I%5 ? Scratch:Seam,{{U,-V},{U+.49,V}});
    }
    Pen{M,{0.,0.,.003},true}.Text(U"37 14",1.93,Ink);
    return M;
}
inline Mesh Phone()
{
    Mesh M=PosadkaStory::Handset::Build();
    for (auto& V:M.Vertices)
    {
        for (auto* A:{V.Position,V.Normal})
        {
            const float X=A[0];A[0]=A[2];A[2]=-X;
        }
        V.Position[2]+=.445f;
    }
    constexpr Finish Call{0x43816a,.17f,.02f};
    PosadkaDawn::Parcel::Bench::Print(M,{.98,0.,.871},U"КАСПЕР",1.12,Sheet);
    Pen{M,{-1.24,0.,.869},true}.Text(U"35",.59,Call);
    for (double S:{-1.,1.})
        M.Part({-2.58,S*4.,.87},Axis::Top,0.,0.,10,{{0.,.7,0.,Ink},{.02,.69,80.,S<0 ? Call:Vermilion}});
    return M;
}
inline std::array<Mesh,Total-1> Objects()
{
    return {Frame(),Arrow(),Platter(),Box(),PosadkaStarlet::Find::Statuette(),Desk(),PaperTrace(),
            PosadkaMarket::Props::Stamp(),PosadkaWarm::Props::Deck(),Phone()};
}
}
