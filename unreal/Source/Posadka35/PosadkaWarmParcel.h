// №37. Посылка на столе киоска. Лицевая сторона обращена к −X,
// корпус и выдвижная корзина используют один локальный ноль в см UE.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaWarm::Parcel
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;

inline constexpr Finish Kraft{0xa25b27,.92f,0.f},Fold{0x6f3614,.98f,0.f},Label{0xe8ddca,.76f,0.f},
    Violet{0x681456,.53f,.02f},Sea{0x0d323a,.34f,.065f},Blue{0x05212b,.22f,.043f},
    Dial{0xff7a05,.15f,.01f},Water{0x8fe0ee,.18f,.006f};

inline Mesh Oven()
{
    Mesh M;
    // У транспортного короба разрезана передняя стенка. Боковые клапаны
    // откинуты в стороны, наклейка пункта выдачи осталась на правом.
    Shell(M,{},Axis::Top,32.8,34.2,.46,1.1,Kraft,4);
    for (double S:{-1.,1.})
    {
        Stroke(M,{1.5,16.16*S,12.45},30.8,.47,24.,Kraft);
        Stroke(M,{1.48,16.16*S,24.45},30.8,.16,.04,Fold);
        const auto Begin=M.Vertices.size();
        Stroke(M,{-3.56,0.,12.47},7.13,.43,23.93,Kraft);
        Stroke(M,{-3.6,0.,24.44},7.,.19,.022,Fold);
        for (int I=0;I<20;++I)
            Stroke(M,{-7.136,0.,.62+1.23*I},.024,.19,.09,Fold);
        Stroke(M,{-3.57,S*.22,7.3},7.09,.041,3.9,Violet);
        Yaw(M,Begin,{-13.9,S*16.16,0.},-S*21.);
    }
    Shell(M,{16.8,0.,17.42},Axis::Back,32.6,34.,.38,.68,Kraft);
    Stroke(M,{16.74,0.,28.8},.08,32.6,.36,Fold);
    Stroke(M,{16.73,0.,30.1},.08,32.6,1.3,Violet);
    const auto Sticker=M.Vertices.size();
    Shell(M,{-0.21,0.,19.7},Axis::Face,4.28,7.12,.1,.18,Label);
    Pen{M,{-.335,0.,21.94}}.Text(U"37",1.13,Ink);
    for (int I=0;I<19;++I)
    {
        const double Y=-1.6+I*.176;
        Stroke(M,{-.331,Y,18.38},.025,.047+.029*((I*7+I/3)%4),2.82,Ink);
    }
    Yaw(M,Sticker,{-17.22,17.44,0.},69.);
    // Ножки, кожух нагревателя, стенки направляющих и решётка выхода воздуха.
    for (double X:{-10.,11.}) for (double Y:{-10.7,10.7})
        Shell(M,{X,Y,.45},Axis::Top,3.4,2.55,.77,1.21,Rubber);
    Shell(M,{.32,0.,1.21},Axis::Top,29.1,30.5,1.71,3.39,Bakelite,7,.46);
    Shell(M,{13.,0.,8.55},Axis::Back,28.47,11.62,2.42,1.03,Ebony,4,.3);
    for (double S:{-1.,1.})
    {
        Shell(M,{.72,S*13.32,2.89},Axis::Top,2.65,27.66,11.52,1.19,Sea,6,.21);
        Shell(M,{.86,S*11.91,3.24},Axis::Top,.22,23.,.48,.1,Steel);
    }
    Shell(M,{.25,0.,14.26},Axis::Top,29.2,30.6,.68,3.55,Trim,7,.18);
    M.Part({.25,0.,0.},Axis::Top,10.1,10.8,8,{
        {14.82,3.94,-90.,Blue},{15.01,4.41,-35.,Blue},{15.68,4.53,0.,Sea},
        {25.93,4.32,3.,Sea},{27.4,3.94,26.,Sea},{28.08,3.22,57.,Sea},
        {28.39,2.06,84.,Sea},{28.41,1.69,90.,Blue}});
    for (int J=-8;J<=8;++J)
        Shell(M,{6.75,1.14*J,28.4},Axis::Top,.68,5.84,.12,.33,Ebony,4);
    // Шкала термостата, рифлёный маховик, таймер и диоды.
    Shell(M,{-14.58,0.,20.78},Axis::Face,25.7,9.22,1.05,2.75,Trim,6,.36);
    Shell(M,{-15.58,0.,20.78},Axis::Face,25.1,8.76,.25,2.46,Glass,6,.09);
    Disk(M,{-15.8,-6.61,20.75},2.66,.51,Nickel,9);
    Disk(M,{-16.27,-6.61,20.75},2.44,.67,Panel,9);
    for (int I=0;I<43;++I)
    {
        const double A=.15*I,Y=std::cos(A),Z=std::sin(A);
        Tube(M,Trim,.084,5,0.,{{-16.35,-6.61+2.41*Y,20.75+2.41*Z},{-16.81,-6.61+2.41*Y,20.75+2.41*Z}});
        if (I>24) continue;
        const double R=I%6 ? 3.25:3.,U=I*.19-.71;
        Pen{M,{-15.86,-6.61,20.75}}.Line(.1,I%6 ? Nickel:Dial,{{R*std::cos(U),R*std::sin(U)},{3.63*std::cos(U),3.63*std::sin(U)}});
    }
    Pen{M,{-16.955,-6.61,20.75}}.Line(.28,Dial,{{.35,.73},{.92,2.03}});
    Pen{M,{-15.86,4.16,21.73}}.Text(U"180",2.74,Dial);
    Disk(M,{-15.84,8.95,22.99},.37,.06,Dial);
    Disk(M,{-15.89,8.95,22.99},.21,.04,Glass);
    for (int I=0;I<5;++I) Disk(M,{-15.81,.78+1.72*I,18.44},.35,.11,I<=2 ? Water:Trim);
    return M;
}

// Пустотелая корзина. Ручка, перфорированный поддон и заказ перемещаются
// одним компонентом, геометрия шаурмы совпадает с основной.
inline Mesh Tray(Mesh Roll)
{
    Mesh M;
    Shell(M,{-1.01,0.,3.14},Axis::Top,22.75,24.5,.87,1.52,Panel,5,.18);
    for (double S:{-1.,1.})
        Shell(M,{-.65,11.14*S,3.9},Axis::Top,.63,23.34,8.71,.31,Trim,4,.14);
    Shell(M,{10.12,0.,8.22},Axis::Back,22.5,8.74,.72,.92,Panel,4);
    for (int J=-6;J<=6;++J)
    {
        Shell(M,{4.6,J*1.5,4.},Axis::Top,.76,6.1,.07,.37,Ebony,4);
        Shell(M,{-.73,J*1.5,4.},Axis::Top,.76,3.51,.07,.37,Ebony,4);
    }
    Shell(M,{-12.1,0.,8.44},Axis::Face,23.6,10.4,3.32,1.62,Sea,7,.53);
    Shell(M,{-15.38,0.,8.62},Axis::Face,22.89,8.94,.26,1.82,Blue,7);
    Shell(M,{-15.57,0.,11.16},Axis::Face,5.89,4.22,5.13,1.57,Trim,6,.39);
    Shell(M,{-15.98,0.,8.27},Axis::Face,4.4,9.65,4.88,2.15,Bakelite,6,.5);
    Shell(M,{-20.53,0.,8.41},Axis::Face,3.31,7.72,.55,1.59,Rubber,6,.27);
    for (int I=0;I<7;++I) Plaque(M,{-21.06,0.,6.2+I*.56},2.47,.24,.1,.1,Lip);
    Shell(M,{-18.34,0.,13.23},Axis::Top,2.44,2.45,.61,.62,Vermilion,5);
    Yaw(Roll,0,{-7.91,0.,4.018},90.);
    const auto K=Mesh::Index(M.Vertices.size());
    M.Vertices.insert(M.Vertices.end(),Roll.Vertices.begin(),Roll.Vertices.end());
    for (const auto I:Roll.Indices) M.Indices.push_back(I+K);
    return M;
}

// Циферблат и пиктограммы набраны линиями прямо под рамкой стекла.
// В кадре экран читается со стороны −X, вырез динамика направлен к кухне.
inline Mesh Call()
{
    Mesh M;
    constexpr Finish Sky{0x082844,.14f,.02f},Ice{0xeffcff,.18f,.01f},
        Answer{0x16ba48,.18f,.01f},Hang{0xe71914,.18f,.01f};
    Shell(M,{},Axis::Top,7.66,15.8,.89,1.19,Trim,8,.26);
    Shell(M,{0.,0.,.85},Axis::Top,7.58,15.69,.09,1.17,Bakelite,8);
    Shell(M,{0.,0.,.93},Axis::Top,7.08,15.03,.06,.94,Sky,8);
    Shell(M,{7.19,0.,.985},Axis::Top,2.41,.34,.06,.17,Ebony,5);
    Shell(M,{7.19,0.,1.04},Axis::Top,1.44,.1,.02,.05,Steel);
    for (double X:{1.7,3.5}) Shell(M,{X,-3.83,.34},Axis::Top,.14,1.54,.25,.07,Nickel);
    Shell(M,{2.41,3.83,.34},Axis::Top,.14,2.27,.25,.07,Nickel);
    Shell(M,{-7.87,0.,.46},Axis::Face,1.01,.34,.074,.163,Rubber,5);
    for (double S:{-1.,1.}) for (int I=0;I<5;++I)
        Disk(M,{-7.878,S*(1.03+I*.33),.467},.085,.042,Ebony,3);

    const Pen P{M,{0.,0.,1.013},true};
    Pen{M,{4.38,0.,1.013},true}.Text(U"04 00",1.26,Ice);
    for (double X:{4.15,4.61}) Shell(M,{X,0.,.98},Axis::Top,.18,.18,.045,.09,Ice);
    for (int J=0;J<4;++J) P.Line(.11,Ice,{{-2.83+J*.18,6.76},{-2.83+J*.18,6.86+.09*J}});
    P.Line(.082,Ice,{{2.11,6.76},{2.11,7.02},{2.78,7.02},{2.78,6.76},{2.12,6.76}});
    P.Line(.09,Answer,{{2.2,6.89},{2.56,6.89}});
    Shell(M,{1.59,0.,.986},Axis::Top,2.78,2.78,.038,1.39,Jade,8);
    Shell(M,{1.84,0.,1.019},Axis::Top,.91,.91,.021,.455,Ice,6);
    Pen{M,{1.18,0.,1.043},true}.Line(.33,Ice,{{-.72,-.21},{-.61,.03},{-.32,.16},{.32,.16},{.61,.03},{.72,-.21}});
    for (double S:{-1.,1.})
    {
        Shell(M,{-4.72,S*1.95,.985},Axis::Top,1.75,1.75,.039,.875,S<0 ? Hang:Answer,8);
        const auto Start=M.Vertices.size();
        Pen{M,{0.,0.,1.043},true}.Line(.16,Ice,{{-.53,-.17},{-.46,.12},{-.22,.21},{.22,.21},{.46,.12},{.53,-.17}});
        for (double D:{-1.,1.}) Pen{M,{0.,0.,1.043},true}.Line(.22,Ice,{{D*.51,-.133},{D*.31,-.12}});
        Yaw(M,Start,{-4.72,S*1.95,0.},S<0 ? 0.:134.);
    }
    P.Line(.082,Ice,{{-.98,-6.97},{.98,-6.97}});
    return M;
}

// Тонкий гнутый лепесток с осевой бороздкой и приподнятым кончиком.
// Каждая сторона имеет свою нормаль, стебли сходятся под узлом.
inline void Petal(Mesh& M,Point P,double Angle,double Length,double Width,double Tilt,Finish FaceTint)
{
    const Point Radial{std::cos(Angle),std::sin(Angle),0.},Side{-Radial.Y,Radial.X,0.};
    const auto Surface=[&](double U,double V)
    {
        const double W=Width*(.18+.82*std::sin(U*Pi*.95));
        const auto Flat=Plus(P,Plus(Scale(Radial,U*Length),Scale(Side,V*W)));
        return Plus(Flat,{0.,0.,U*(Tilt+.43*U)+V*V*W*.39});
    };
    for (double S:{-1.,1.})
    {
        const auto K=Mesh::Index(M.Vertices.size());
        for (int J=0;J<=5;++J) for (int I=0;I<=2;++I)
        {
            const double U=J*.2,V=I-1.;
            const auto D=Minus(Surface(U+.001,V),Surface(U-.001,V));
            const auto E=Minus(Surface(U,V+.001),Surface(U,V-.001));
            M.Add(Plus(Surface(U,V),{0.,0.,S*.008}),Scale(Unit(Cross(D,E)),S),FaceTint);
            if (!I || !J) continue;
            const auto B=K+3*J+I;
            if (S>0.) M.Indices.insert(M.Indices.end(),{B-4,B,B-1,B-4,B-3,B});
            else M.Indices.insert(M.Indices.end(),{B-4,B-1,B,B-4,B,B-3});
        }
    }
}

inline Mesh Bouquet()
{
    Mesh M;
    constexpr Finish Stem{0x1c4812,.66f,.01f},Leaf{0x417822,.57f,.01f},
        White{0xfff6da,.71f,0.f},Gold{0xffa80e,.58f,.01f};
    constexpr Point Tips[]={{-8.,2.38,1.91},{-11.94,-.27,2.32},{-6.9,-1.43,2.33},
                            {-12.14,4.22,2.69},{-9.93,-4.92,1.53}};
    Noise Generator{37043};
    int J=0;
    for (const auto& P:Tips)
    {
        const double F=J*.22;
        Tube(M,Stem,.117,7,1.7,{{10.+F,1.25-F,.13},{1.,.73-F,.36},{-3.,.7*P.Y,.45},P});
        Petal(M,{-2.,.62*P.Y,.68},Pi+.31*P.Y,4.8,.83,.15,Leaf);
        for (int I=0;I<17;++I)
            Petal(M,P,Pi*(2.*I/17.+F),1.74+.39*Generator.Next(),.25,
                -.62+.54*Generator.Next(),I%4 ? White:Label);
        Shell(M,{P.X,P.Y,P.Z-.08},Axis::Top,1.22,1.22,.4,.61,Gold,5,.15);
        for (int I=0;I<12;++I)
        {
            const double A=I*Pi/6.;
            Shell(M,{P.X+.39*std::cos(A),P.Y+.39*std::sin(A),P.Z+.28},Axis::Top,.166,.166,.126,.083,Amber,2);
        }
        ++J;
    }
    // Вощёный шпагат, узел и концы ленты.
    for (const double X:{.7,1.04,1.38})
        Shell(M,{X,.31,.44},Axis::Back,1.41,.88,.32,.426,Kraft,4);
    Shell(M,{1.06,.35,.78},Axis::Top,.64,.67,.38,.31,Vermilion,5,.17);
    for (double S:{-1.,1.})
        Tube(M,Vermilion,.105,7,.81,{{1.06,.35,.94},{1.+S*.23,S*1.78,.15},{-.59,S*3.36,.127}});

    return M;
}

// Корпус и кольцо поднимаются вместе с пальцами. Лезвие свободно
// проворачивается относительно кольца, начало его сетки на шарнире.
inline Mesh KeyFob()
{
    Mesh M;
    Shell(M,{},Axis::Top,3.91,5.28,.91,.96,Ebony,6,.29);
    Shell(M,{0.,0.,.86},Axis::Top,3.74,5.1,.26,.92,Trim,5,.1);
    for (int I=0;I<3;++I)
        Shell(M,{(I-1)*1.22,0.,1.1},Axis::Top,2.42,.97,.23,.46,I==0 ? Vermilion:Panel,4);
    for (int I:{0,1})
    {
        const Pen P{M,{I*1.22,0.,1.346},true};
        P.Line(.07,Sheet,{{-.19,.03},{-.19,.23},{-.1,.36},{.1,.36},{.19,.23},{.19,.024+.12*I}});
        P.Line(.26,Sheet,{{-.29,-.12},{.29,-.12}});
    }
    for (int I=0;I<24;++I)
    {
        const auto At=[](int V){return Point{-3.43+1.27*std::cos(V*Pi/12.),1.27*std::sin(V*Pi/12.),.48};};
        Tube(M,Nickel,.108,6,0.,{At(I),At(I+1)});
    }
    return M;
}

inline Mesh KeyBlade()
{
    Mesh M;
    Shell(M,{-5.92,0.,0.},Axis::Top,2.76,3.28,.72,.7,Bakelite,5);
    Shell(M,{-9.24,0.,.18},Axis::Top,.84,4.3,.22,.19,Nickel,4);
    Stroke(M,{-9.25,0.,.406},3.92,.08,.042,Steel);
    for (int I=0;I<7;++I) Stroke(M,{-7.97-.47*I,.49,.29},.34,.2+.13*(I%3),.19,Trim);
    Yaw(M,0,{4.44,0.,-.46},0.);
    return M;
}
}
