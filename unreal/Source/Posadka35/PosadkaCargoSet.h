// №72. Грузовая стойка с рольгангом в ангаре «Сосен».
// Размеры в сантиметрах. Фактура, шероховатость и металл кодируются в MI_1.
#pragma once
#include "PosadkaCargoProps.h"
#include "PosadkaAirliftSet.h"
#include "PosadkaFundSet.h"

namespace PosadkaCargo::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaAirlift::Set::Detail;
using PosadkaAdvance::Set::Detail::Rim;
constexpr Finish Lining{0x221317,.95f,.018f},Cordura{0xbf3309,.89f,.013f},
    Zinc{0x536068,.43f,.51f},Slate{0x132026,.56f,.21f},Stencil{0xeac493,.84f,.012f};

inline void Bay(Mesh& M)
{
    // С обратной стороны ангара видны опоры мостового крана,
    // стеллажи с ящиками и пронумерованные секции стальной обшивки.
    const auto A=M.Vertices.size();
    Doors(M);
    Yaw(M,A,{145.,-148.,0.},0.);
    Stroke(M,{211.,0.,-5.},1012.,1150.,10.,Panel);
    Stroke(M,{211.,0.,356.},1012.,1161.,9.,Night);
    Noise R{7215};
    for (double S:{-1.,1.})
    {
        Stroke(M,{209.,S*527.,176.},998.,13.,352.,Spruce);
        for (int J=-11;J<29;++J)
            Stroke(M,{24.*J,S*518.,176.},4.,6.,352.,Sage);
        const double Y=S*154.;
        Stroke(M,{-138.,Y,180.},23.,28.,360.,Slate);
        for (double D:{-1.,1.}) Stroke(M,{-138.+D*13.,Y,177.},4.,39.,354.,Zinc);
        for (int J=0;J<9;++J)
            Stroke(M,{-122.,Y,7.+J*14.},3.1,39.,13.95,J%2 ? Trim:Ochre);
        for (int J=0;J<7;++J)
        {
            Disk(M,{-120.,Y-12.,81.+42.*J},1.7,1.49,Steel,5);
            Disk(M,{-120.,Y+12.,81.+42.*J},1.7,1.49,Steel,5);
        }
        for (double Z:{5.,76.,147.,218.})
        {
            Stroke(M,{-172.,S*278.,Z},96.,198.,8.,Zinc);
            if (Z>200.) continue;
            for (int J=0;J<3;++J)
            {
                const double U=S*(213.+J*63.),H=43.+11.*R.Next();
                Shell(M,{-133.,U,Z+4.+H*.5},Axis::Face,56.,H,84.,1.53,Grain,4,.47);
                Stroke(M,{-132.,U,Z+4.+H*.5},2.1,52.,H-4.,Shade(Birch,.72+.48*R.Next()));
                for (int I=-2;I<=2;++I)
                    Stroke(M,{-130.,U,Z+4.+H*.5+I*7.},2.42,49.6,6.84,Shade(Birch,.64+.41*R.Next()));
                for (double D:{-1.,1.})
                    Stroke(M,{-128.,U+D*21.,Z+4.+H*.5},3.1,5.,H-.31,Steel);
                Stroke(M,{-128.4,U,Z+4.+H*.5},1.53,19.,13.,Cream);
                for (int K=0;K<8;++K) Stroke(M,{-127.56,U-6.+K*1.73,Z+5.+H*.5},.49,.31+.81*R.Next(),8.,Trim);
            }
        }
        Stroke(M,{-11.,S*124.,.04},454.,5.7,.08,Ochre);
        Tube(M,Wire,1.57,9,15.,{{-145.,Y,302.},{-145.,Y,209.},{-145.,Y*.56,179.},
            {-145.,Y*.24,188.},{-145.,0.,203.}});
        const double LampY=S<0. ? -71.:96.;
        Shell(M,{66.,LampY,248.},Axis::Top,17.4,96.,8.,2.11,Panel,4,.78);
        for (double D:{-1.,1.})
        {
            Tube(M,Frost,2.21,10,0.,{{19.,LampY+D*4.,246.},{113.,LampY+D*4.,246.}});
            Tube(M,Zinc,.54,8,0.,{{66.+D*37.,LampY,253.},{66.+D*37.,LampY,351.}});
        }
    }
    // Эмалированная табличка на тросах. Надпись к оператору, лицом вдоль +X.
    const auto K=M.Vertices.size();
    Shell(M,{},Axis::Face,141.,35.,4.,1.37,Spruce,4,.48);
    Plaque(M,{-4.,0.,0.},136.,31.,.53,.87,Ochre);
    Type(M,{-4.62,0.,0.},U"ГРУЗ   02",13.75,Night,false);
    Yaw(M,K,{-112.,73.,181.},180.);
    for (double Y:{16.,130.})
        Tube(M,Zinc,.51,7,0.,{{-111.,Y,197.},{-111.,Y,353.}});
}

inline void Conveyor(Mesh& M)
{
    // Оцинкованные ролики между двумя обрезиненными площадками.
    for (double S:{-1.,1.})
    {
        const double Y=S*31.;
        Stroke(M,{127.,Y,91.},184.,6.,12.,Spruce);
        for (double X:{49.,133.,202.})
        {
            Shell(M,{X,Y,0.},Axis::Top,8.,8.,86.,.67,Slate,4,.41);
            Shell(M,{X,Y,0.},Axis::Top,12.,12.,3.1,.91,Rubber,4,.37);
            Stroke(M,{X,Y,80.},11.3,9.12,7.,Zinc);
        }
        Shell(M,{79.,S*54.,94.04},Axis::Top,51.,88.,5.75,1.38,Sage,5,.55);
        Shell(M,{79.,S*54.,99.56},Axis::Top,50.,87.,.44,1.33,Weave,4,.17);
        for (int K=0;K<14;++K) Stroke(M,{81.+2.7*K,S*46.,100.039},.23,29.,.08,Trim);
        for (double D:{-1.,1.}) Crosshead(M,{37.,Y+S*(23.+D*19.),100.});
    }
    for (int J=0;J<24;++J)
    {
        const double X=39.+7.53*J;
        Tube(M,J%3 ? Zinc:Foil,3.42,16,0.,{{X,-28.,96.58},{X,28.,96.58}});
        for (double S:{-1.,1.})
            Tube(M,Rubber,3.48,16,0.,{{X,S*24.,96.58},{X,S*27.1,96.58}});
    }
    // Жёлтый рассеиватель виден в той же плоскости, что и кнопка на рации.
    Shell(M,{87.,-68.,100.},Axis::Top,14.,14.,3.,1.17,Steel,4,.57);
    Tube(M,Trim,2.51,11,0.,{{87.,-68.,102.},{87.,-68.,125.}});
    M.Part({87.,-68.,122.},Axis::Top,0.,0.,12,{{0.,3.58,-51.,Rubber},{1.19,6.4,-56.,Zinc},
        {4.21,6.4,0.,Panel},{4.63,5.6,51.,Nickel},{5.,5.5,36.,RedInk},{13.,5.4,0.,RedInk},
        {15.,3.9,43.,RedInk},{16.,2.,65.,RedInk}});
    for (int I=0;I<8;++I)
    {
        const double T=I*Pi*.25;
        Tube(M,Zinc,.19,5,1.13,{{87.+5.97*std::cos(T),-68.+5.97*std::sin(T),125.},
            {87.+5.97*std::cos(T),-68.+5.97*std::sin(T),137.},{87.,-68.,140.}});
    }
}

inline void Receiver(Mesh& M)
{
    Shell(M,{},Axis::Top,9.87,18.71,3.73,1.37,Rubber,6,.64);
    Shell(M,{0.,0.,3.58},Axis::Top,9.43,18.1,.56,1.19,Panel,5,.19);
    Plaque(M,{.27,0.,4.11},7.28,4.76,.29,.47,Bank,4,Axis::Top);
    Type(M,{.29,0.,4.43},U"35",2.41,Ice);
    for (int J=0;J<8;++J) Stroke(M,{3.39+.58*J,0.,4.25},.22,6.84,.25,Zinc);
    for (int K=0;K<3;++K) for (int J=-1;J<=1;++J)
        Shell(M,{-3.51-K*1.77,J*2.43,4.11},Axis::Top,1.98,1.37,.44,.41,
            !K && J<0 ? Rose:Foil,3,.15);
    for (int J=0;J<5;++J) Disk(M,{10.+.63*J,2.,1.9},1.35,.61,J==0 ? Brass:Trim,5);
    Tube(M,Trim,.72,8,0.,{{11.,2.,1.9},{22.,2.,1.9}});
}

inline void FlightCase(Mesh& M)
{
    // Две кассеты с выручкой. Те же условные купюры, что у героев в гараже.
    Shell(M,{},Axis::Top,46.,34.,1.04,1.14,Slate,5,.28);
    Shell(M,{0.,0.,1.},Axis::Top,44.,32.,.19,.72,Lining,4,.042);
    for (double S:{-1.,1.})
    {
        Shell(M,{0.,22.26*S,.83},Axis::Top,1.46,33.54,9.98,.61,Slate,4,.23);
        Shell(M,{16.3*S,0.,.81},Axis::Top,45.4,1.38,10.,.61,Slate,4,.23);
        Shell(M,{0.,22.27*S,10.54},Axis::Top,1.45,33.66,.46,.43,Nickel,4,.14);
        Shell(M,{16.31*S,0.,10.54},Axis::Top,45.31,1.36,.46,.41,Nickel,4,.14);
        for (int J=0;J<4;++J)
            PosadkaFund::Set::Detail::Bundle(M,{-10.71+J*7.16,9.79*S,8.93-.45*J},J+(S<0.?4:0));
        Tube(M,Zinc,.57,9,0.,{{17.,S*6.,11.},{17.,S*17.,11.}});
        for (int J=0;J<5;++J) Tube(M,Steel,.62,9,0.,{{17.,S*(7.+J*2.),11.},{17.,S*(7.83+J*2.),11.}});
        Plaque(M,{-17.,S*15.,7.6},6.8,6.31,1.,.51,Nickel,4);
        Tube(M,Steel,.41,9,1.1,{{-17.,S*7.,6.49},{-20.62,S*7.,6.49},{-20.62,S*5.,6.49}});
        for (double D:{-1.,1.}) Disk(M,{-17.94,S*15.+D*2.61,5.41},.34,.16,Slate,4);
    }
    Tube(M,Rubber,.94,10,0.,{{-20.62,-5.,6.49},{-20.62,5.,6.49}});
    Stroke(M,{0.,0.,5.2},30.71,.87,8.21,Lining);
    Stroke(M,{0.,19.75,4.51},30.71,3.17,6.81,Lining);
    Stroke(M,{0.,-19.75,4.51},30.71,3.17,6.81,Lining);
}

inline void ShellTop(Mesh& M)
{
    // Местный ноль — ось петли. Надпись и рёбра гнутся вместе с крышкой.
    Shell(M,{-17.,0.,0.},Axis::Top,45.92,33.94,.56,1.24,Nickel,5,.19);
    Shell(M,{-17.,0.,.41},Axis::Top,45.74,33.76,2.86,1.45,Slate,5,.67);
    for (int J=-2;J<=2;++J)
    {
        const double Y=8.31*J;
        Shell(M,{-17.,Y,3.19},Axis::Top,1.68,26.,.38,.74,Zinc,4,.17);
    }
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
        Crosshead(M,{-17.+S*14.,D*20.,3.27});
    // Резиновые упоры над замками. Левый верхний упор принимает нажим руки.
    for (double S:{-1.,1.})
        M.Part({-33.,16.*S,3.18},Axis::Top,0.,0.,14,{{0.,.78,-48.,Rubber},
            {.27,.78,19.,Rubber},{.39,.48,28.,Rubber},{1.19,.45,12.,Rubber},{1.30,.31,68.,Rubber}});
    Plaque(M,{-17.,0.,3.48},20.4,10.,.21,.68,Sage,4,Axis::Top);
    Type(M,{-15.,0.,3.73},U"СОСНЫ",2.2,Cream);
    Type(M,{-19.11,0.,3.73},U"ГРУЗ  02",1.69,WarmWhite);
    // Подкладка из тёмного войлока внутри крышки.
    Stroke(M,{-17.,0.,-.057},30.46,41.62,.15,Lining);
    for (int J=-7;J<=7;++J)
        Tube(M,Leather,.31,6,0.,{{-31.,2.64*J,.094},{-3.,2.64*J,.094}});
}

inline void Belt(Mesh& M)
{
    // Катушка буксировочной ленты на боку и прошитый свободный хвост.
    M.Part({},Axis::Top,0.,0.,13,{{0.,9.1,0.,Cordura},{.29,9.3,17.,Cordura},
        {5.,9.3,0.,Cordura},{5.31,9.,33.,Cordura},{5.41,3.,88.,Cordura},{4.7,2.87,146.,Weave}});
    for (int K=0;K<11;++K)
        Rim(M,{0.,0.,5.42},3.+.56*K,.092,K%2 ? RedInk:Ochre,48);
    Shell(M,{-12.,0.,.033},Axis::Top,7.5,10.,.52,.53,Cordura,4,.17);
    for (double S:{-1.,1.}) for (int J=0;J<16;++J)
        Stroke(M,{-7.3-.57*J,3.25*S,.592},.36,.13,.082,Cream);
    Tube(M,Nickel,.49,8,1.48,{{-15.,0.,.8},{-15.,4.,.8},{-20.,4.,.8},{-20.,-4.,.8},{-15.,-4.,.8},{-15.,0.,.8}});
    Stroke(M,{0.,0.,5.65},6.,19.3,.39,Bank);
    for (double S:{-1.,1.}) Stroke(M,{0.,9.54*S,2.89},6.,.41,5.62,Bank);
    Type(M,{0.,0.,5.91},U"БПАН",3.71,WarmWhite);
}
}

inline Mesh Piece(const Take&,int I)
{
    using namespace Detail;
    Mesh M;
    switch (I)
    {
    case Hangar:Bay(M);break;
    case Station:Conveyor(M);break;
    case Radio:Receiver(M);break;
    case Trunk:FlightCase(M);break;
    case Cover:ShellTop(M);break;
    case LockL:case LockR:
        Shell(M,{0.,0.,-4.13},Axis::Top,4.91,2.21,4.24,.73,Zinc,4,.25);
        Shell(M,{0.,0.,0.},Axis::Top,6.21,3.56,1.05,.77,Brass,4,.26);
        for (int J=-2;J<=2;++J) Stroke(M,{0.,J*1.07,1.09},2.31,.29,.12,Steel);
        break;
    case Webbing:Belt(M);break;
    case Alert:
        M.Part({},Axis::Top,0.,0.,12,{{.92,5.62,-63.,Rose},{8.88,5.6,1.,Caution},
            {11.03,4.14,40.,Lemon},{12.12,2.21,58.,WarmWhite}});
        break;
    default:break;
    }
    return M;
}
}
