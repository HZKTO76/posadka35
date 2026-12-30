// №20. Частный двор. В сантиметрах UE, +X из двора. Leaf() начинается
// на оси петель. В сборке прибавляем (0,-56,0) ПОСЛЕ вращения по Z.
#pragma once
#include "PosadkaFirstDeck.h"

namespace PosadkaSmoke
{
namespace Fence
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Finish;
constexpr Finish Paint{0x123128,.48f,.16f},TubePaint{0x0b211f,.56f,.17f},
    Faded{0x1b463b,.55f,.12f},Cold{0x596765,.47f,.49f},
    Rust{0x411b0c,.87f,.035f},Old{0x170f0b,.79f,.08f},
    Primer{0x694021,.79f,.015f},Stamp{0x373a36,.46f,.63f},
    Bolt{0x595d55,.39f,.72f},Worn{0x785532,.55f,.36f};

inline void Strip(Mesh& M,double Front,double Y,double Z,double W,double H,double Depth,Finish F)
{
    Shell(M,{Front-Depth,Y,Z},Axis::Back,W,H,Depth,std::min({W*.26,H*.26,.48}),F,2,.16);
}

inline void Stud(Mesh& M,double X,double Y,double Z)
{
    Shell(M,{X-.06,Y,Z},Axis::Back,1.86,1.86,.27,.93,Trim,3,.075);
    Shell(M,{X+.16,Y,Z},Axis::Back,1.19,1.19,.62,.595,Bolt,2,.12);
}

// Коррозия развивается от кромки, крепежа и сварных швов.
// Ширина скола и обнажение металла зависят от направления износа.
inline void Wear(Mesh& M,Point P,double W,double H,unsigned Seed,int Count)
{
    const auto Rand=[&](){Seed=1664525u*Seed+1013904223u;return double(Seed>>8)/16777216.;};
    for (int I=0;I<Count;++I)
    {
        const double Y=P.Y+(Rand()-.5)*W,Z=P.Z+(Rand()-.5)*H;
        const double D=P.X+.033+.003*I;
        const double A=.06+std::min(.89,W*.26)*Rand();
        const double B=.08+std::min(1.45,H*.36)*std::pow(Rand(),2.);
        const auto K=Mesh::Index(M.Vertices.size());
        const Finish F=I%4==0 ? Primer:I%3==0 ? Old:Rust;
        M.Add({D,Y,Z},{1.,0.,0.},F);
        for (int J=0;J<6;++J)
        {
            const double Angle=J*Pi/3.,R=.39+.74*Rand();
            M.Add({D,Y+A*R*std::cos(Angle),Z+B*R*std::sin(Angle)},{1.,0.,0.},F);
        }
        for (unsigned J=0;J<6;++J) M.Indices.insert(M.Indices.end(),{K,K+1+(J+1)%6,K+1+J});
    }
}

// Профлист с отгибами по обеим кромкам и более тёмным нижним поясом.
inline void Sheet(Mesh& M,double Y,double W,double Top,int Ribs,Finish F)
{
    constexpr double Low=11.;
    const double Pitch=W/Ribs;
    for (int I=0;I<Ribs;++I)
    {
        const double U=Y+Pitch*I;
        constexpr double T[]={0.,.14,.28,.72,.86,1.};
        constexpr double X[]={-5.3,-5.3,-6.52,-6.52,-5.3,-5.3};
        for (int J=0;J<5;++J)
        {
            const auto K=Mesh::Index(M.Vertices.size());
            const auto N=Unit({Pitch*(T[J+1]-T[J]),X[J]-X[J+1],0.});
            constexpr double H[]={Low,Low+4.,Low+19.};
            for (int L=0;L<=3;++L)
            {
                const double Z=L==3 ? Top:H[L];
                const double Fade=(L==0 ? .27:L==1 ? .69:1.)*(.94+.055*std::cos(1.8*I+J));
                const auto Shade=[&](int S){return unsigned(Fade*((F.RGB>>S)&255))<<S;};
                const Finish Tone{Shade(16)|Shade(8)|Shade(0),F.Rough+(L==0 ? .22f:.0f),F.Metal};
                for (int D=J;D<=J+1;++D)
                {
                    const double V=U+Pitch*T[D];
                    M.Add({X[D],V,Z},N,Tone);
                    M.Add({X[D]-.12,V,Z},Scale(N,-1.),Tone);
                }
            }
            for (auto A:{K,K+4,K+8})
                M.Indices.insert(M.Indices.end(),{
                    A,A+4,A+6,A,A+6,A+2,A+1,A+3,A+7,A+1,A+7,A+5});
        }
        if (I) for (double Z:{21.,Top-9.}) Stud(M,-5.3,U,Z);
    }
}

inline void Pillar(Mesh& M,double Y,double Width,double H)
{
    Shell(M,{-6.,Y,0.},Axis::Top,Width,11.,H,1.1,TubePaint,3,.47);
    Shell(M,{-6.,Y,H-.47},Axis::Top,Width,11.44,2.5,1.16,Cold,3,.38);
    M.Part({-6.,Y,H+1.7},Axis::Top,Width*.5-1.5,4.,4,{
        {0.,1.42,-20.,Stamp},{.45,1.49,59.,Cold},{1.5,.42,77.,Cold}});
    Strip(M,.22,Y,10.5,Width-.49,20.9,1.1,Old);
    Wear(M,{.22,Y,17.},Width-2.9,5.,unsigned(Y+250.),16);
    Wear(M,{-.5,Y-Width*.5+1.7,24.},.9,6.,unsigned(Y+190.),14);
    Wear(M,{-.5,Y,H-1.96},Width-3.9,1.22,unsigned(Y+230.),9);
}

// Две неподвижные втулки и свободный кулак между ними.
// Торцы разведены по высоте, ось общая при любом угле створки.
inline void Hinge(Mesh& M,double Z,bool Moving)
{
    if (Moving)
    {
        Shell(M,{0.,0.,Z-3.61},Axis::Top,2.72,2.72,7.22,1.36,TubePaint,7,.27);
        Strip(M,.97,4.4,Z,6.5,6.43,3.3,Paint);
        for (double D:{-1.,1.}) Stud(M,.97,5.2,Z+D*1.68);
        Wear(M,{.97,2.78,Z},1.8,5.,unsigned(Z),10);
    }
    else
    {
        for (double D:{-1.,1.})
        {
            Shell(M,{0.,-56.,Z+D*5.8-2.07},Axis::Top,2.79,2.79,4.14,1.395,Stamp,7,.23);
            Strip(M,1.03,-59.9,Z+D*5.8,6.,3.85,2.27,TubePaint);
            Stud(M,1.03,-61.,Z+D*5.8);
        }
        Shell(M,{0.,-56.,Z+7.81},Axis::Top,2.9,2.9,1.46,1.45,Bolt,7,.44);
    }
}

inline void Levers(Mesh& M,double Y,double Z)
{
    Tube(M,Nickel,1.13,12,2.,{{.58,Y,Z},{5.6,Y,Z},{5.6,Y-13.6,Z}});
    Tube(M,Worn,1.4,14,0.,{{5.6,Y-3.,Z},{5.6,Y-13.1,Z}});
    Tube(M,Steel,1.03,10,1.92,{{-8.,Y,Z},{-13.,Y,Z},{-13.,Y-13.5,Z}});
}

inline void Handle(Mesh& M)
{
    // Корпус накладного замка, рычаг, личинка и основание изнутри.
    Strip(M,-.76,106.,96.,11.2,22.,7.42,Stamp);
    Strip(M,-.38,106.,96.,10.6,21.4,.58,TubePaint);
    for (double Y:{102.1,109.9}) for (double Z:{87.25,104.75}) Stud(M,-.38,Y,Z);
    Shell(M,{-.44,106.,100.},Axis::Back,6.,6.,1.34,3.,Steel,6,.25);
    Shell(M,{-.44,106.,91.8},Axis::Back,4.35,4.35,.87,2.175,Worn,5,.23);
    Strip(M,.58,106.,91.8,.52,2.61,.32,Ebony);
    Wear(M,{-.38,104.,94.},1.08,2.8,73,18);
    Wear(M,{-.38,109.,89.},2.6,1.08,114,21);
    // Тонкая розетка под внутренним рычагом, два шлица крепления.
    Shell(M,{-8.11,106.,100.},Axis::Face,5.42,5.42,.71,2.71,Trim,4,.18);
    Shell(M,{-8.13,106.,91.8},Axis::Face,4.3,4.3,.7,2.15,Worn,4,.16);
    Strip(M,-8.71,106.,91.8,.69,2.51,.29,Ebony);
    for (double Z:{87.15,104.92})
        Shell(M,{-8.12,108.8,Z},Axis::Face,1.27,1.27,.37,.635,Nickel,2,.11);
}

inline void Lattice(Mesh& M)
{
    for (double Y:{14.,25.,36.,78.,89.,100.})
    {
        Tube(M,TubePaint,.88,10,.5,{{-4.8,Y,118.},{-4.8,Y,180.}});
        for (double Z:{127.,169.})
            Shell(M,{-4.8,Y,Z-1.21},Axis::Top,2.66,2.66,2.42,.45,Faded,2,.19);
    }
    constexpr Point O{-4.8,57.,148.};
    Tube(M,TubePaint,1.14,12,6.52,{{-4.8,57.,118.},{-4.8,37.,148.},
        {-4.8,57.,178.},{-4.8,77.,148.},{-4.8,57.,118.}});
    for (double R:{12.,8.})
    {
        // Кольца катаной полосы в центре ромба.
        for (int I=0;I<=48;++I)
        {
            const double A=I*Pi/24.;
            const auto K=Mesh::Index(M.Vertices.size());
            for (unsigned J=0;J<8;++J)
            {
                const double B=J*Pi/4.,C=std::cos(B),S=std::sin(B);
                const Point N{S,C*std::cos(A),C*std::sin(A)};
                M.Add(Plus(O,{S*.83,(R+C*.83)*std::cos(A),(R+C*.83)*std::sin(A)}),N,Paint);
            }
            if (I) for (unsigned J=0;J<8;++J)
            {
                const auto U=K+J,V=K+(J+1)%8;
                M.Indices.insert(M.Indices.end(),{U-8,V-8,V,U-8,V,U});
            }
        }
    }
    Tube(M,TubePaint,.86,10,.4,{{-4.8,57.,119.},{-4.8,57.,180.}});
}
}

inline PosadkaStory::Handset::Mesh Posts()
{
    using namespace Fence;
    Mesh M;
    for (double S:{-1.,1.})
    {
        Pillar(M,S*63.,11.,191.);
        Pillar(M,S*165.,9.,137.);
        Sheet(M,S<0. ? -161.:68.,93.,S<0. ? 132.3:130.,9,S<0. ? Faded:Paint);
        for (double Z:{21.,121.})
            Strip(M,-6.6,S*114.,Z,94.,5.4,3.8,TubePaint);
        Strip(M,-4.83,S*114.,S<0. ? 132.4:130.1,94.,2.,3.21,Cold);
        Wear(M,{-5.3,S*114.5,16.},.8,4.,S<0. ? 57:127,9);
    }
    for (double Z:{32.,149.}) Hinge(M,Z,false);
    Strip(M,.44,62.7,96.,7.89,22.7,1.52,Stamp);
    for (double Z:{88.,104.}) Stud(M,.44,62.7,Z);
    // Ответная планка за притвором. Нет перекладины поперёк прохода.
    Strip(M,-9.14,57.9,96.,8.61,21.,1.52,Steel);
    Wear(M,{.44,60.24,98.},1.3,8.6,244,15);
    return M;
}

inline PosadkaStory::Handset::Mesh Grip()
{
    PosadkaStory::Handset::Mesh M;
    Fence::Levers(M,0.,0.);
    return M;
}

inline PosadkaStory::Handset::Mesh Leaf(bool WithLevers=true)
{
    using namespace Fence;
    Mesh M;
    for (double Y:{5.1,109.1}) Strip(M,-2.,Y,95.,5.4,178.,5.4,TubePaint);
    for (double Z:{8.75,118.,181.25})
        Strip(M,-2.05,57.1,Z,99.,5.5,5.3,Paint);
    Sheet(M,7.7,98.8,115.55,10,Faded);
    for (double Z:{21.,106.5}) Strip(M,-6.58,57.,Z,99.,4.,2.81,TubePaint);
    for (double Y:{8.61,105.6}) Strip(M,-4.1,Y,63.,2.5,105.,2.54,Paint);
    for (double Z:{32.,149.}) Hinge(M,Z,true);
    Lattice(M);
    Handle(M);
    if (WithLevers) Levers(M,106.,100.);
    for (double Y:{5.,109.})
    {
        Wear(M,{-2.,Y,11.},3.,6.,unsigned(Y),34);
        Wear(M,{-2.,Y,119.},2.,2.9,unsigned(Y+17.),14);
        for (double Z:{10.,180.,117.}) Stud(M,-2.,Y,Z);
    }
    Wear(M,{-2.05,16.,9.25},14.,1.74,49,38);
    Wear(M,{-2.05,51.,7.73},28.,.91,51,24);
    Wear(M,{-2.05,80.,9.3},4.3,2.3,52,13);
    Wear(M,{-2.05,95.,8.92},18.,2.47,59,43);
    // Нахлёст угловых швов на торцах профиля. Плавно меняется шаг капель.
    for (double Y:{7.8,106.4}) for (double Z:{8.75,118.,181.25})
    {
        for (int I=-3;I<=3;++I)
        {
            const double D=.098*std::sin(Y+.8*Z+1.61*I);
            Shell(M,{-2.19,Y+D,Z+.61*I},Axis::Back,1.37,.78,.48+.58*D,.32,
                I<0 && Z<50. ? Rust:Paint,2,.17);
        }
    }
    Wear(M,{-2.05,37.,119.},34.,.41,188,11);
    return M;
}
}
