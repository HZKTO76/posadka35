// №30. Аналоговый клубный пульт и открытая касса.
// У конверта локальный ноль под точкой касания, у пульта монтажные координаты сцены.
#pragma once
#include "PosadkaStarletCraft.h"
namespace PosadkaDelights::Set
{
using PosadkaStory::Handset::Mesh;
namespace Booth
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
constexpr Finish Graphite{0x141619,.41f,.31f},Grey{0x282f30,.44f,.24f},Orange{0xec5811,.33f,.043f},
    Copper{0xa25223,.32f,.67f},Night{0x080c0d,.56f,.042f},Yellow{0xffc049,.28f,.017f},
    Cyan{0x4ca69b,.41f,.022f},Kraft{0x96633a,.84f,.003f},Edge{0x613617,.81f,.006f},
    Pulp{0xb68152,.89f,.009f},Stamp{0x521615,.76f,.015f},Wax{0x6f0803,.36f,.022f};

inline void Dial(Mesh& M,Point P,Finish Mark)
{
    M.Part(P,Axis::Top,0.,0.,5,{{0.,.85,-80.,Bakelite},{.19,.9,1.,Bakelite},
        {.32,.76,48.,Steel},{.41,.67,21.,Graphite},{1.28,.638,3.,Grey},
        {1.44,.592,39.,Nickel},{1.47,.545,88.,Bakelite}});
    Stroke(M,Plus(P,{.237,0.,1.47}),.61,.11,.027,Mark);
    for (int J=0;J<12;++J)
    {
        const double A=J*Pi/6.;
        const Point U=Plus(P,{.642*std::cos(A),.642*std::sin(A),.42});
        Tube(M,Graphite,.055,4,0.,{U,Plus(U,{0.,0.,.82})});
    }
}
inline void Mixer(Mesh& M)
{
    const Point O{61.,-25.,104.};
    const auto Start=M.Vertices.size();
    Shell(M,{},Axis::Top,27.5,23.6,3.15,.91,Night,4,.31);
    Shell(M,{0.,0.,2.97},Axis::Top,27.8,23.83,.49,.76,Grey,4,.16);
    for (double S:{-1.,1.})
    {
        Shell(M,{0.,13.52*S,.11},Axis::Top,1.14,23.88,3.63,.43,Elm,3,.27);
        for (double T:{-1.,1.})
        {
            Plaque(M,{11.13*T,S*12.21,3.45},.59,.59,.16,.295,Nickel,4,Axis::Top);
            Stroke(M,{11.13*T,S*12.21,3.614},.09,.43,.016,Night);
        }
    }
    // Шесть аналоговых каналов. Рамки из меди, на крайних каналах
    // индикаторы клиппинга, отсчёт уровня читается сверху вниз.
    constexpr Finish Lens[]{Cyan,Light,Yellow,Orange,Record,{0x8876a8,.33f,.041f}};
    constexpr double Gain[]{.72,.43,.87,.38,.65,.77};
    for (int I=0;I<6;++I)
    {
        const double Y=(I-2.5)*3.93;
        const char32_t Label[]={char32_t(U'1'+I),0};
        const auto F=Lens[I];
        Pen{M,{10.12,Y,3.477},true}.Text(Label,.84,Porcelain,0.,.118);
        M.Part({8.07,Y,3.455},Axis::Top,0.,0.,6,{{0.,1.24,-74.,Ebony},{.15,1.27,-2.,Copper},
            {.37,1.25,12.,Copper},{.46,1.16,56.,Brass},{.47,.94,89.,Gilt},{.54,.86,23.,Night},
            {.73,.84,19.,F},{.95,.72,37.,F},{1.19,.33,69.,F},{1.23,.19,87.,F}});
        for (int J=0;J<6;++J)
            Stroke(M,{6.25,Y+(J-2.5)*.428,3.495},.31,.345,.076,J<Gain[I]*6 ? F:Night);
        const auto K=M.Vertices.size();
        Dial(M,{},F);
        Yaw(M,K,{4.13,Y,3.46},(Gain[I]-.51)*287.);
        const double X=-6.44+7.46*Gain[I];
        Stroke(M,{-2.61,Y,3.48},8.39,.33,.063,Felt);
        for (int J=0;J<=10;++J)
            Stroke(M,{1.22-J*.77,Y-1.24,3.48},.069,J%5 ? .39:.72,.054,Paper);
        Shell(M,{X,Y,3.53},Axis::Top,2.26,1.09,.92,.18,Bakelite,3,.12);
        Stroke(M,{X,Y,4.46},.14,2.22,.034,Jade);
        Stroke(M,{X,Y,4.47},.087,2.19,.034,Porcelain);
        Shell(M,{-8.46,Y,3.42},Axis::Top,2.81,1.76,.62,.33,Night,3,.16);
        Shell(M,{-8.46,Y,3.95},Axis::Top,2.28,1.23,.41,.24,I%3 ? Graphite:F,3,.16);
        Stroke(M,{-8.46,Y,4.369},.11,.61,.016,Paper);
    }
    Pen{M,{-10.55,0.,3.483},true}.Text(U"ХАРОВСК  35",1.18,Paper,.172);
    for (double S:{-1.,1.}) Stroke(M,{-10.55,S*8.76,3.491},.13,4.65,.051,Copper);
    Yaw(M,Start,O,0.);
}

inline void Till(Mesh& M)
{
    // Расчётная кассета. Открытая крышка стоит за перегородками.
    Shell(M,{93.,22.5,104.},Axis::Top,45.,18.,2.06,.76,Graphite,4,.29);
    Shell(M,{93.,22.5,105.96},Axis::Top,43.8,16.91,.65,.61,Felt,3,.16);
    Shell(M,{101.91,22.5,115.6},Axis::Face,44.5,17.56,1.21,.96,Graphite,4,.39);
    Plaque(M,{100.75,22.5,115.6},42.94,16.08,.61,.72,Brass,3);
    Plaque(M,{100.17,22.5,115.6},42.17,15.31,.38,.65,Ink,3);
    Pen{M,{99.71,22.5,117.3}}.Text(U"КАССА",4.2,Light,.13);
    Pen{M,{99.71,22.5,112.3}}.Text(U"35",2.36,Gilt);
    for (double Y:{5.,40.}) Tube(M,Brass,.77,9,0.,{{100.67,Y-3.,106.9},{100.67,Y+3.,106.9}});
    for (double X:{84.67,100.98}) Stroke(M,{X,22.5,107.69},.85,44.12,3.83,Grey);
    for (int J=0;J<=5;++J)
    {
        const double Y=.58+8.77*J;
        Stroke(M,{93.,Y,107.69},16.4,.57,3.82,J==5 || !J ? Grey:Steel);
        if (J==5) break;
        if (J<4)
        {
            const double P=Y+4.37;
            const auto K=M.Vertices.size();
            const Finish F=J%2 ? Seam:Lace;
            for (int I=0;I<7;++I)
                Shell(M,{.023*I,.046*std::sin(I),.194*I},Axis::Top,7.52,13.42,.201,.29,I%2 ? Paper:F,2);
            Stroke(M,{0.,0.,1.374},11.91,6.04,.042,J%2 ? Pine:Elm);
            Stroke(M,{0.,0.,1.4},11.44,5.66,.039,F);
            Pen{M,{1.02,0.,1.426},true}.Text(J%2 ? U"500":U"100",1.52,Ink);
            Stroke(M,{-3.65,0.,1.42},1.34,7.47,.055,Sheet);
            Yaw(M,K,{92.85,P,106.61},.97*std::sin(J*8.));
            Tube(M,Nickel,.166,6,1.1,{{99.,P-1.14,109.41},{94.,P-1.14,108.19},
                {91.,P-1.14,108.19},{91.,P+1.14,108.19},{94.,P+1.14,108.19},{99.,P+1.14,109.41}});
        }
        else for (int I=0;I<8;++I)
        {
            const double X=88.38+(I%3)*3.83+.34*std::sin(I*4.);
            const double B=Y+2.51+(I%2)*3.38;
            Plaque(M,{X,B,106.61+.21*(I/6)},2.28,2.28,.22,1.14,I%2 ? Nickel:Brass,5,Axis::Top);
        }
    }
    const auto K=M.Vertices.size();
    for (int J=0;J<3;++J)
    {
        const auto B=M.Vertices.size();
        const double Z=.086*J;
        Shell(M,{0.,0.,Z},Axis::Top,7.52,14.2,.083,.36,Paper,2);
        Pen{M,{2.,0.,Z+.087},true}.Text(U"035",1.67,Maroon);
        for (int I=0;I<6;++I) Stroke(M,{-4.5,I*.95-2.4,Z+.092},1.86,.11,.021,Maroon);
        Yaw(M,B,{J*.31,1.3*J,0.},J*6.34-6.);
    }
    Yaw(M,K,{90.,-8.3,104.},-8.);
}
}

inline Mesh Desk()
{
    Mesh M;
    Booth::Mixer(M);
    Booth::Till(M);
    return M;
}

inline Mesh Packet()
{
    using namespace Booth;
    Mesh M;
    Shell(M,{2.2,0.,0.},Axis::Top,18.,12.,.768,.49,Edge,4,.22);
    for (int I=0;I<5;++I)
        Shell(M,{2.2,0.,.18+.12*I},Axis::Top,18.,12.,.061,.49,Kraft,3,.03);
    Shell(M,{2.2,0.,.75},Axis::Top,18.,12.,.1,.49,Kraft,5,.046);
    // Сложенный клапан держит палец на высоте 1 см. Штамп и
    // вдавленная печать остаются ниже этой плоскости.
    Shell(M,{-.96,2.57,.84},Axis::Top,12.14,5.48,.16,.39,Kraft,4,.063);
    const Pen Crease{M,{0.,0.,.862},true};
    for (double S:{-1.,1.})
    {
        Crease.Line(.048,Edge,{{S*8.76,-3.51},{S*5.31,2.36},{S*3.31,7.83}});
        Crease.Line(.046,Pulp,{{S*8.71,-3.51},{S*5.26,2.36},{S*3.26,7.83}});
    }
    Crease.Line(.086,Edge,{{-8.78,7.7},{-5.1,2.33},{-.6,2.08},{5.1,2.33},{8.78,7.7}});
    const auto K=M.Vertices.size();
    const Pen D{M,{0.,0.,0.86},true};
    D.Text(U"ЛЕРА",2.32,Stamp,.06,.135);
    D.Line(.094,Stamp,{{-5.,-1.74},{-5.,1.74},{5.,1.74},{5.,-1.74},{-5.,-1.74}});
    Yaw(M,K,{5.58,1.64,0.},176.);
    // Вдавленная звезда на тиснёной сургучной печати, в стороне от пальца.
    const Point P{2.18,-5.88,.84};
    M.Part(P,Axis::Top,0.,0.,8,{{-.05,1.79,-78.,Stamp},{.019,1.93,-16.,Wax},
        {.077,1.76,32.,Wax},{.078,1.61,88.,Maroon},{.152,1.51,28.,Wax},
        {.16,1.42,71.,Vermilion},{.07,1.32,132.,Maroon},{.063,1.19,91.,Wax}});
    Pen{M,Plus(P,{0.,0.,.076}),true}.Star(1.09,Gilt);
    return M;
}
}
