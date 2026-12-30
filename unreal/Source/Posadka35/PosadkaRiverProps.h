// Камера хранения и шарнирный трап. Металл, резина и брезент в MI_1.
// +X к игроку. Дверь вращается вокруг левой петли, трап — вокруг оси Y.
#pragma once
#include "PosadkaFirstDeck.h"

namespace PosadkaRiver::Props
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Finish;
inline constexpr Finish Paint{0x244948,.48f,.23f},Edge{0x263431,.64f,.35f},
    Linen{0xb7ab8c,.70f,.01f},Blue{0x132e39,.55f,.24f},Canvas{0x393823,.93f,0.f};
inline constexpr double HingeX=31.6,HingeY=-22.7,Axle=96.;

inline void Shutter(Mesh& M,double X,double Y,double Z,int No)
{
    Shell(M,{X,Y,Z},Axis::Back,45.4,52.95,1.45,.52,No%4 ? Paint:Blue,3,.16);
    for (int J=0;J<4;++J)
    {
        const double H=Z+19.-J*2.;
        Shell(M,{X+1.4,Y-2,H},Axis::Back,23.,.78,.2,.38,Felt,2);
        Shell(M,{X+1.51,Y-2,H+.39},Axis::Back,23.7,.49,.46,.23,Edge,2);
    }
    Shell(M,{X+1.43,Y+16.7,Z},Axis::Back,6.,12.,.68,.76,Steel);
    Shell(M,{X+2.08,Y+16.7,Z+2.},Axis::Back,3.2,3.2,.85,1.6,Nickel,5);
    Shell(M,{X+2.90,Y+16.7,Z+2.},Axis::Back,.42,1.7,.1,.19,Ebony);
    for (double H:{-4.,4.})
        Shell(M,{X+2.1,Y+14.8,Z+H},Axis::Back,.67,.67,.26,.335,Nickel);
    // Эмалевый номер, красная отметка на нужной ячейке.
    Shell(M,{X+1.46,Y-14.,Z+3.},Axis::Back,10.,6.,.42,.42,No==35 ? Record:Linen);
    constexpr int Masks[]{63,6,91,79,102,109,125,7,127,111};
    for (int I=0;I<2;++I) for (int J=0;J<7;++J)
    {
        if (!(Masks[I ? No%10:No/10]&(1<<J))) continue;
        const bool Flat=J==0 || J==3 || J==6;
        const double Dx=Flat ? 0.:(J<3 ? 1.:-1.);
        constexpr double Dy[]{2.,1.,-1.,-2.,-1.,1.,0.};
        Shell(M,{X+1.87,Y-14.-(I ? 1.86:-1.86)-Dx,Z+3.+Dy[J]},Axis::Back,
              Flat ? 1.83:.42,Flat ? .42:1.82,.08,.14,No==35 ? Ivory:Panel,1,.02);
    }
    for (double H:{-16.,16.})
        Shell(M,{X+1.5,Y-22.2,Z+H-2.4},Axis::Top,1.22,1.22,4.8,.61,Trim);
}

inline Mesh Cabinet()
{
    Mesh M;
    Shell(M,{0,0,0},Axis::Top,227.,55.,10.,1.,Edge);
    Shell(M,{-30.,0,91.},Axis::Back,230.,162.,1.,.55,Edge);
    for (int I=-3;I<=2;++I)
        Shell(M,{0,46.*I+23.,10.},Axis::Top,1.,61.,162.,.28,Edge,2);
    for (int I=0;I<=3;++I)
        Shell(M,{0.,0.,9.4+54.*I},Axis::Top,231.5,61.5,1.2,.42,Trim,2);
    Shell(M,{0.,0.,172.6},Axis::Top,235.,64.,3.1,1.,Blue);
    for (int J=-1;J<=1;++J) for (int I=-2;I<=2;++I)
        if (I || J) Shutter(M,30.,46.*I,91.+54.*J,35+I-5*J);
    return M;
}
inline Mesh Hatch()
{
    Mesh M;
    Shutter(M,30.-HingeX,-HingeY,0.,35);
    return M;
}
inline Mesh Satchel(bool Packed=true)
{
    Mesh M;
    Shell(M,{8.,0.,64.62},Axis::Top,40.,24.,2.,.94,Rubber);
    M.Part({8.,0.,66.},Axis::Top,14.,6.,8,{
        {0.,5.,-76.,Welt},{2.,6.,-13.,Canvas},{10.,6.2,4.,Canvas},{13.,5.82,9.,Canvas},
        {16.,5.4,13.,Canvas},{19.,4.5,28.,Canvas},{21.,2.,63.,Canvas},{21.35,.7,85.,Canvas}});
    Shell(M,{7.7,0,87.4},Axis::Top,32.,1.4,.33,.55,Ebony);
    for (int K=-23;K<=23;++K)
        Shell(M,{7.7,0.64*K,87.7},Axis::Top,.36,.82,.15,.14,Trim,1);
    if (Packed) Shell(M,{7.7,-14.,87.82},Axis::Top,4.1,1.3,.4,.37,Nickel);
    // Потёртый кант, лямки с закрепками и ручки из свёрнутой кожи.
    Tube(M,Welt,.22,8,3.,{{20.,-14.,67.},{20.,-14.,84.},{17.,-12.,86.},
                           {17.,12.,86.},{20.,14.,84.},{20.,14.,67.}});
    for (double S:{-1.,1.})
    {
        const double X=8.+S*11.6,H=98.+2.*S;
        for (double Y:{-10.,10.})
        {
            Shell(M,{X,Y,65.},Axis::Top,3.4,1.35,18.,.43,Welt);
            for (int K=0;K<12;++K) for (double Side:{-1.,1.})
                Stroke(M,{X+.69*S,Y+Side*1.32,66.1+K*1.22},.06,.09,.69,Patina);
            Shell(M,{X+.32*S,Y,81.},Axis::Top,4.,1.,2.5,.38,Steel);
            Shell(M,{X+.78*S,Y,82.1},S>0 ? Axis::Back:Axis::Face,1.2,1.2,.26,.60,Nickel,4);
        }
        // Перед осмотром ручки откинуты в стороны от молнии.
        if (!Packed)
            Tube(M,Welt,1.18,12,3.8,{{X,-10.,82.6},{X,-10.,88.},{X+3.*S,-7.,93.},
                {X+4.*S,-3.,95.},{X+4.*S,4.,95.},{X+2.*S,8.,93.},{X,10.,87.},{X,10.,82.6}});
        else Tube(M,Welt,1.18,12,3.8,{{X,-10.,82.6},{X,-10.,88.},{X-4.*S,-7.,H-1.},
            {X-6.*S,-3.,H},{X-6.*S,4.,H},{X-3.*S,8.,H-2.},{X,10.,87.},{X,10.,82.6}});
        for (double Y:{-10.,10.})
            Shell(M,{X,Y,83.6},Axis::Top,2.69,2.69,.75,1.345,Vinyl,4);
    }
    Shell(M,{20.25,0.,75.},Axis::Back,14.,9.,.85,.69,Vinyl);
    Shell(M,{21.08,0.,75.},Axis::Back,10.,5.3,.17,.49,Linen);
    for (int K=0;K<15;++K)
        Shell(M,{21.26,-3.7+.48*K,75.},Axis::Back,.11+.09*(K%3),3.4,.07,.04,Panel,1,.01);
    return M;
}

inline Mesh Support()
{
    Mesh M;
    Tube(M,Steel,2.28,24,1.,{{0.,-73.,Axle},{0.,73.,Axle}});
    for (double S:{-1.,1.})
    {
        Tube(M,Nickel,3.6,18,1.,{{0.,S*69.,Axle},{0.,S*74.,Axle}});
        Tube(M,Trim,4.6,18,1.,{{0.,S*60.,Axle},{0.,S*69.,Axle}});
        Shell(M,{-5.,S*66.,Axle-5.},Axis::Top,7.,21.,10.,.87,Edge);
        for (double X:{-9.,-176.})
        {
            Shell(M,{X,S*67.,0.},Axis::Top,14.,28.,4.,1.,Edge);
            Shell(M,{X,S*67.,4.},Axis::Top,8.,8.,112.,.95,Steel);
            for (int I=0;I<3;++I)
                Shell(M,{X,S*67.,75.+I*12.},Axis::Top,8.4,8.4,5.,.95,Amber);
            Shell(M,{X,S*67.,116.},Axis::Top,9.,9.,2.4,.84,Edge);
        }
        Shell(M,{-92.5,S*67.,108.},Axis::Top,5.,168.,5.,.95,Edge);
    }
    return M;
}
inline Mesh Gangway()
{
    Mesh M;
    for (double Y:{-51.,0.,51.})
        Shell(M,{-99.,Y,-7.},Axis::Top,6.,204.,7.,.63,Edge);
    for (int K=0;K<15;++K)
    {
        const double X=-14.*K;
        const Finish Planks[]{Welt,FramePaint,Vinyl,Patina};
        Shell(M,{X,0.,0.},Axis::Top,118.,13.54,3.2,.65,Planks[(K*K+K/2)%4]);
        for (double Y:{-51.,51.})
            Shell(M,{X,Y,3.2},Axis::Top,1.95,1.95,.58,.975,Steel,3);
    }
    Shell(M,{0.,0.,3.2},Axis::Top,120.,12.,1.,.59,Amber);
    return M;
}
}
