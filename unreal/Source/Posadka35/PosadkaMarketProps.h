// Торговый стол, второй экземпляр оценки и вещи, принесённые с вокзала.
#pragma once
#include "PosadkaMarketStage.h"
#include "PosadkaWarmProps.h"

namespace PosadkaMarket::Props
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
inline Mesh Bench()
{
    Mesh M;
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
    {
        const double X=S*13.,Y=D*40.;
        M.Part({X,Y,0.},Axis::Top,.8,.8,5,{{0.,1.4,-87.,Ink},{3.,1.4,0.,Ink},
            {3.25,1.22,45.,Jade},{10.,1.18,0.,Pine},{99.,1.18,0.,Jade},
            {100.,1.39,-29.,Bottle},{108.,1.4,0.,Pine}});
        Plaque(M,{X,Y,108.},6.,6.,.92,.78,Brass,4,Axis::Top);
    }
    for (double S:{-1.,1.})
        Plaque(M,{0.,S*40.,27.},2.8,27.,4.,.52,Pine,4,Axis::Top);
    Plaque(M,{0.,0.,108.92},94.,39.,1.08,1.,Pine,6,Axis::Top);
    for (int I=0;I<4;++I)
    {
        const double X=-14.7+I*9.8;
        Plaque(M,{X,0.,110.},95.,9.76,2.,.37,I%2 ? Elm:Ash,6,Axis::Top);
        for (int J=0;J<21;++J)
        {
            const double A=I*41.+J*17.,U=std::sin(A)*31.,V=std::cos(A)*4.17;
            Pen{M,{X+V,U,112.01},true}.Line(.026+.028*std::abs(std::cos(3*A)),J%3 ? Grain:Scratch,
                {{-6.-8.*std::abs(std::sin(A*.12)),0.},{1.,.11*std::sin(3.*A)},{7.+5.*std::abs(std::cos(A)),.02}});
        }
        for (double Y:{-44.,44.})
        {
            M.Part({X,Y,112.},Axis::Top,0.,0.,6,{{-.04,.45,-45.,Dull},{.02,.45,0.,Brass},{.095,.36,61.,Brass}});
            Pen{M,{X,Y,112.103},true}.Line(.09,Grain,{{-.25,-.11},{.25,.11}});
        }
    }
    return M;
}
inline Mesh Stamp()
{
    Mesh M;
    constexpr Finish Blue{0x162e5a,.68f,.02f};
    Plaque(M,{},14.7,19.,.09,.18,Sheet,3,Axis::Top);
    Plaque(M,{-.05,.13,.09},14.7,19.,.06,.18,Paper,3,Axis::Top);
    Pen{M,{6.3,0.,.17},true}.Text(U"АКТ  3714",1.12,Ink);
    Pen P{M,{0.,0.,.17},true};
    P.Line(.045,Ink,{{-5.82,4.57},{5.8,4.57},{5.8,-2.7},{-5.82,-2.7},{-5.82,4.57}});
    for (int I=0;I<5;++I) P.Line(.036,Ink,{{-5.8,3.4-I*1.25},{5.8,3.4-I*1.25}});
    P.Line(.04,Ink,{{1.41,4.58},{1.41,-2.7}});
    P.Line(.095,Blue,{{-6.,-5.1},{-4.51,-5.54},{-4.1,-5.12},{-4.95,-6.64},{-2.6,-5.11},{-3.6,-6.87},{-.63,-6.71}});
    for (double R:{2.4,2.12})
    {
        Pen Seal{M,{-5.46,3.38,.18},true};
        for (int I=0;I<58;++I)
        {
            const double A=2.*Pi*I/58.,B=2.*Pi*(I+1)/58.;
            Seal.Line(.086,Blue,{{R*std::cos(A),R*std::sin(A)},{R*std::cos(B),R*std::sin(B)}});
        }
        if (R<2.2) Seal.Text(U"Х 14",.81,Blue);
    }
    return M;
}
inline std::array<Mesh,Total-1> Objects()
{
    return {Bench(),PosadkaWarm::Props::Slip(true,false),PosadkaWarm::Props::Deck(),
        Stamp(),PosadkaWarm::Props::Slip(false,true)};
}
}
