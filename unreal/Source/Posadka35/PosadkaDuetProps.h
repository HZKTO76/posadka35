// №41. Общая стойка друзей, два канала и звонок на громкой связи.
#pragma once
#include "PosadkaDuetStage.h"
#include "PosadkaProofProps.h"
#include "PosadkaWarmProps.h"
namespace PosadkaDuet::Props
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
using PosadkaProof::Props::Graphite;
using PosadkaProof::Props::Slate;
inline Mesh Console()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        for (double X:{30.,71.})
            M.Part({X,94.*S,0.},Axis::Top,0.,0.,7,{{0.,2.45,-60.,Wire},{2.1,2.43,4.,Wire},
                {2.6,1.91,45.,Nickel},{18.,1.91,0.,Graphite},{18.6,2.2,-44.,Steel},
                {20.,2.2,0.,Nickel},{20.4,1.91,40.,Steel},{96.,1.91,0.,Graphite}});
        Plaque(M,{50.,94.*S,17.5},3.2,43.,3.2,.7,Steel,4,Axis::Top);
    }
    Plaque(M,{50.5,0.,96.},204.,49.,3.6,2.,Graphite,6,Axis::Top);
    Plaque(M,{50.5,0.,99.6},203.2,48.7,.39,2.,Pine,6,Axis::Top);
    for (int I=0;I<154;++I)
    {
        const double Y=83.*std::sin(I*6.51);
        Pen{M,{27.+I*.3,Y,100.},true}.Line(.021,Grain,{{-11.,0.},{-3.,.053},{3.,.075},{17.,.04}});
    }
    for (double Side:{-1.,1.})
    {
        const double Y=66.*Side;
        Plaque(M,{45.,Y,100.04},29.,14.,1.3,1.13,Graphite,7,Axis::Top);
        Plaque(M,{45.,Y,101.34},28.,13.,.13,.91,Slate,6,Axis::Top);
        for (int I=-1;I<=1;++I)
        {
            const double C=Y+I*8.;
            M.Part({49.18,C,101.49},Axis::Top,0.,0.,8,{{0.,1.43,-54.,Nickel},{.16,1.37,28.,Steel},
                {1.3,1.19,4.,Graphite},{1.46,1.,70.,Wire}});
            Stroke(M,{49.5,C,102.97},.71,.13,.05,Sheet);
            Plaque(M,{44.,C,101.47},6.4,5.9,.65,.58,Wire,6,Axis::Top);
            const char32_t D[]={char32_t(U'2'+I),0};
            Pen{M,{44.,C,102.13},true}.Text(D,1.53,Sheet);
        }
        Tube(M,Wire,.29,9,1.4,{{51.,Y,100.83},{59.,Y,100.32},{63.,Y-9.,100.32},{65.,Y-5.,100.32},
            {65.,Y+9.,100.32},{71.,Y+13.,100.32},{76.,Y+13.,100.22},{79.,Y+13.,96.},{77.,Y+13.,62.}});
        for (double X:{28.,73.})
        {
            M.Part({X,99.*Side,99.92},Axis::Top,0.,0.,6,{{0.,.56,0.,Steel},{.2,.51,46.,Nickel}});
            Stroke(M,{X,99.*Side,100.13},.09,.59,.022,Graphite);
        }
    }
    return M;
}
inline Mesh Pair()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        const double Y=43.*S;
        M.Part({36.,Y,100.02},Axis::Top,0.,0.,10,{{0.,6.3,-54.,Wire},{1.1,6.,15.,Graphite},{1.7,5.4,52.,Steel},
            {2.,1.7,68.,Nickel},{4.5,1.3,11.,Graphite},{12.,.8,6.,Wire},{31.,.79,0.,Graphite},
            {32.,1.35,-50.,Nickel},{33.,1.35,0.,Steel},{33.3,.66,59.,Nickel},{44.7,.66,0.,Graphite}});
        M.Part({36.,Y,145.},Axis::Face,0.,0.,12,{{-9.,.92,-71.,Wire},{-7.,1.4,-26.,Steel},
            {2.82,1.52,-1.,Graphite},{3.5,1.88,-25.,Nickel},{4.1,1.88,0.,Wire},
            {4.8,2.45,-33.,Steel},{6.3,2.6,-9.,Nickel},{7.8,2.32,20.,Steel},{8.6,1.87,37.,Nickel},{9.14,.8,60.,Graphite}});
        for (int I=0;I<9;++I)
        {
            const double R=2.65-.038*(I-3)*(I-3);
            M.Part({36.,Y,145.},Axis::Face,0.,0.,9,{{5.+.4*I,R,0.,Wire},{5.12+.4*I,R,0.,Wire}});
        }
        Tube(M,Wire,.22,9,1.6,{{45.,Y,145.},{49.,Y,144.},{48.,Y,139.},{40.,Y,128.},{38.,Y,102.},
            {43.,Y,100.3},{75.,Y,100.3},{79.,Y,97.},{77.,Y,72.}});
    }
    return M;
}
inline Mesh Mobile()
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
    return M;
}
inline Mesh Caller()
{
    Mesh M;
    PosadkaDawn::Parcel::Bench::Print(M,{.72,0.,.871},U"МАМА",1.39,Sheet);
    for (double S:{-1.,1.})
        M.Part({-2.58,S*4.,.87},Axis::Top,0.,0.,10,{{0.,.7,0.,Ink},{.02,.69,80.,S<0 ? Jade:Vermilion}});
    return M;
}
inline Mesh Duplicate()
{
    // Та же 80-мм лента из киоска, на свободном поле подписан получатель.
    Mesh M=PosadkaWarm::Props::Slip(false,true);
    Pen P{M,{-3.59,0.,.05},true};
    P.Text(U"ХАЛ  АКС",.88,Ink);
    P.Line(.105,Ink,{{-.68,.44},{-.68,-.44},{-.17,.44},{-.17,-.44}});
    P.Line(.105,Ink,{{.427,.5},{.427,-.5}});
    P.Line(.10,Ink,{{.427,.3},{.185,.255},{.11,.11},{.11,-.11},{.185,-.255},{.427,-.3},
        {.67,-.255},{.745,-.11},{.745,.11},{.67,.255},{.427,.3}});
    return M;
}
inline std::array<Mesh,Total-2> Objects()
{
    namespace P=PosadkaProof::Props;
    return {Console(),Pair(),Mobile(),Caller(),P::Light(),P::Light(),P::Light(),P::Receipt(),P::Slip(),Duplicate()};
}
}
