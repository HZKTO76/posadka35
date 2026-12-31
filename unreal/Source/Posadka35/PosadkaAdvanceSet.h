// №52 «Шумовой порог». Верстак гаража БПАН. См UE, лица героев к +X.
// Инструмент, саб и квитанция ставятся основанием на Z=92. Световое
// кольцо и индикатор включаются одной секцией поверх панели верстака.
#pragma once
#include "PosadkaStudioSet.h"

namespace PosadkaAdvance::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaStudio::Set::Detail::Crosshead;
constexpr Finish Walnut{0x632f13,.38f,.019f},Canvas{0xe4dcc4,.81f,.001f},Blue{0x03163f,.72f,.001f},
    Stamp{0x870b05,.64f,.003f},Iron{0x273337,.41f,.59f},Gauge{0x101819,.18f,.36f},
    Cold{0xc4f0fe,.27f,.012f},Ice{0x12ffd8,.24f,.01f},Hot{0xffc05b,.26f,.011f},
    Poppy{0xff1207,.26f,.009f},Tomato{0xab1605,.35f,.03f},Brake{0x330305,.38f,.017f},
    Paint{0x0b403e,.44f,.21f},Petrol{0x051d23,.38f,.16f},BlueGrip{0x043282,.53f,.023f},
    Mat{0x0c100f,.93f,.001f},MeshWire{0x282b2c,.32f,.68f},Magnet{0x121519,.25f,.054f},
    Brick{0x682316,.95f,.002f},Mortar{0x5b4637,.98f,.001f},Floor{0x4b4d47,.82f,.006f};

// Полые ободы, в том числе вокруг акустического гриля и накидных ключей.
inline void Rim(Mesh& M,Point P,double R,double WireR,Finish F,int N=48)
{
    Drapery(M,N,10,[=](double U,double V)
    {
        const double A=U*Pi*2.,B=V*Pi*2.,D=R+WireR*std::cos(B);
        return Plus(P,{D*std::sin(A),D*std::cos(A),WireR*std::sin(B)});
    },[=](double,double V){return Shade(F,.94+.06*std::sin(2.*Pi*V));});
}

inline void Clamps(Mesh& M)
{
    for (int I=0;I<10;++I)
    {
        const auto A=Pi*(I+.5)*.2;
        Crosshead(M,{.9+16.3*std::sin(A),16.3*std::cos(A),15.21});
    }
    // Пары клемм, эластичная втулка и кабельные перемычки.
    for (double S:{-1.,1.})
    {
        const auto Y=3.7*S;
        M.Part({21.,Y,6.},Axis::Back,0.,0.,5,{{0.,2.21,-75.,Steel},{.24,2.24,4.,Trim},
            {.45,1.84,62.,Nickel},{.62,1.61,17.,S<0. ? Record:Ebony},
            {1.71,1.56,6.,S<0. ? Record:Ebony},{1.9,1.44,37.,Trim},{1.94,.89,92.,Brass}});
        Tube(M,S<0. ? Record:Rubber,.37,8,2.74,{{22.92,Y,6.},{26.76,Y,6.},{28.,S*2.,1.},{32.,S*1.,.38}});
    }
    Tube(M,Rubber,.89,10,3.,{{31.7,0.,.89},{37.,0.,.89},{43.,4.,.89}});
    Tube(M,Nickel,1.23,10,0.,{{42.85,3.9,1.25},{45.,5.39,1.25}});
}
}

inline Mesh Woofer()
{
    using namespace Detail;
    Mesh M;
    // Плоский автомобильный саб в карпете. Отдельная лицевая рама,
    // подвес динамика, утопленный диффузор и пылезащитный колпачок.
    Shell(M,{},Axis::Top,42.,42.,12.8,1.15,Mat,6,.52);
    Shell(M,{0.,0.,12.6},Axis::Top,41.94,41.94,.9,1.14,Magnet,6,.24);
    for (double S:{-1.,1.})
    {
        Shell(M,{0.,20.7*S,2.},Axis::Top,.85,37.,8.87,.38,Iron,4,.19);
        for (double D:{-1.,1.})
        {
            Crosshead(M,{D*18.9,S*19.,13.49});
            Plaque(M,{0.,S*19.83,13.49},.57,33.46,.19,.26,Tomato,4,Axis::Top);
        }
    }
    Type(M,{-19.,0.,13.515},U"БПАН   35",1.51,Canvas);
    Type(M,{-21.02,0.,8.4},U"САБ",3.21,Canvas,false);
    for (int I=-10;I<=10;++I)
        Stroke(M,{-21.,I*1.14,3.58},.12,.63,2.8,Iron);
    const Point Centre{.9,0.,13.5};
    M.Part(Centre,Axis::Top,0.,0.,20,{{-.08,17.28,-74.,Iron},{.31,17.59,-27.,Steel},
        {1.41,17.57,8.,Iron},{1.72,17.23,57.,Steel},{1.74,16.91,84.,Record},
        {1.71,15.86,92.,Iron},{1.47,15.55,144.,Panel},{.34,15.09,152.,Ebony},
        {.29,14.66,85.,Rubber},{.85,14.34,42.,Rubber},{1.14,13.86,61.,Lip},
        {1.23,13.53,93.,Lip},{1.02,13.04,127.,Rubber},{.56,12.61,131.,Foam},
        {.11,5.37,93.,Magnet},{.25,4.8,65.,Ebony},{.84,4.35,38.,Trim},
        {1.13,3.76,63.,Lip},{1.58,2.47,76.,Lip},{1.66,1.01,88.,Magnet}});
    Rim(M,{.9,0.,15.11},16.97,.26,Tomato,88);
    Rim(M,{.9,0.,15.36},15.49,.49,Wire,80);
    for (int I=-23;I<=23;++I)
    {
        const double T=I*.65,D=std::sqrt(15.36*15.36-T*T);
        Tube(M,MeshWire,.075,6,0.,{{.9-D,T,15.43},{.9+D,T,15.43}});
        Tube(M,Wire,.078,6,0.,{{.9+T,-D,15.59},{.9+T,D,15.59}});
    }
    // Четыре дуги защищают сетку от багажа.
    for (double Y:{-10.,-3.6,3.6,10.})
    {
        const double H=std::sqrt(15.78*15.78-Y*Y);
        Tube(M,Iron,.41,10,1.53,{{.9-H,Y,15.29},{1.62-H,Y,17.05},{H+.18,Y,17.05},{H+.9,Y,15.29}});
    }
    Plaque(M,{.9,0.,15.64},5.96,4.21,.33,.86,Tomato,4,Axis::Top);
    Type(M,{.9,0.,15.99},U"35",2.51,Canvas);
    Noise G{5235};
    for (int I=0;I<65;++I)
    {
        const double A=G.Next()*2.*Pi,R=16.2+G.Next()*.57;
        Pen{M,{.9,0.,15.249},true}.Line(.026,I%4 ? Trim:Steel,
            {{R*std::cos(A),R*std::sin(A)},{R*std::cos(A+.023),R*std::sin(A+.023)}});
    }
    Clamps(M);
    return M;
}

namespace Detail
{
inline void Socket(Mesh& M,double X,double Y,double R)
{
    const auto Start=M.Vertices.size();
    M.Part({X,Y,5.41},Axis::Top,0.,0.,6,{{0.,R*.84,-68.,Trim},{.22,R,-23.,Steel},
        {.69,R,0.,Steel},{.91,R*.94,14.,Nickel},{1.12,R*.94,-11.,Trim},
        {1.34,R,-14.,Steel},{2.78,R,.2,Nickel},{2.94,R*.93,59.,Steel},
        {3.,R*.78,84.,Nickel},{2.93,R*.69,123.,Trim},{2.,R*.69,179.,Panel}});
    // На цилиндрическом торце фрезерован шестигранник. Обе кромки
    // гнезда и стенки до дна отверстия следуют одному профилю.
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        const double A=V.Position[0]-X,B=V.Position[1]-Y,D=std::hypot(A,B);
        if (D<.65*R || D>.71*R) continue;
        const double Angle=std::atan2(B,A);
        const double Face=std::floor(Angle*3./Pi)*Pi/3.+Pi/6.;
        const double ScaleHex=std::cos(Pi/6.)/std::cos(Angle-Face);
        V.Position[0]=float(X+A*ScaleHex);
        V.Position[1]=float(Y+B*ScaleHex);
        if (ScaleHex<.997)
        {
            const double Side=-std::hypot(V.Normal[0],V.Normal[1]);
            V.Normal[0]=float(Side*std::cos(Face));
            V.Normal[1]=float(Side*std::sin(Face));
        }
    }
}

inline void Wrench(Mesh& M,double X,double L,double R,double Z)
{
    const double Y=.5*L;
    Rim(M,{X,-Y,Z},R,.49,Nickel,28);
    Shell(M,{X,.34*R,Z-.37},Axis::Top,L-1.1*R,1.97,.74,.68,Steel,3,.21);
    Plaque(M,{X,0.,Z+.35},L-4.8*R,1.14,.089,.46,Trim,3,Axis::Top);
    Tube(M,Nickel,.58,10,1.43*R,{{X-1.05*R,Y+1.82*R,Z},{X-1.18*R,Y-.32*R,Z},
        {X,Y-1.07*R,Z},{X+1.18*R,Y-.32*R,Z},{X+1.03*R,Y+1.82*R,Z}});
}

inline void Ratchet(Mesh& M)
{
    Tube(M,Nickel,.96,14,1.34,{{4.,-13.,6.6},{4.,-7.,6.6},{4.,-4.,6.8},{4.,13.,6.8}});
    const auto K=M.Vertices.size();
    M.Part({},Axis::Back,0.,0.,6,{{0.,1.18,-73.,Trim},{.4,1.49,-17.,BlueGrip},
        {1.16,1.56,3.,BlueGrip},{1.41,1.49,16.,Rubber},{8.75,1.38,8.,Rubber},
        {10.2,1.66,-35.,BlueGrip},{10.67,1.58,12.,BlueGrip},{10.95,1.34,46.,Panel}});
    for (int I=0;I<10;++I) Tube(M,Iron,1.53,14,0.,{{1.87+I*.67,0.,0.},{2.09+I*.67,0.,0.}});
    Yaw(M,K,{4.,5.26,6.88},90.);
    M.Part({4.,-13.,5.38},Axis::Top,0.,0.,8,{{0.,2.34,-77.,Trim},{.28,2.54,-14.,Nickel},
        {2.09,2.54,4.,Steel},{2.43,2.18,52.,Nickel},{2.48,1.87,84.,Iron},
        {2.63,1.79,26.,Iron},{2.74,1.47,63.,Panel},{2.82,.81,64.,Nickel},{3.2,.64,27.,Steel}});
    Tube(M,Bakelite,.43,10,0.,{{4.67,-11.93,8.16},{5.19,-10.81,8.16}});
}

inline void Pliers(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        Tube(M,Steel,.53,10,1.66,{{-9.+S*2.2,1.,6.76},{-9.+S*2.47,10.51,6.76},
            {-9.-S*.78,15.16,6.76},{-9.-S*.62,17.84,6.76}});
        Tube(M,Tomato,.99,10,2.32,{{-9.+S*2.19,.44,6.76},{-9.+S*2.72,4.61,6.76},
            {-9.+S*2.42,9.18,6.76},{-9.+S*1.72,10.51,6.76}});
        for (int I=0;I<6;++I)
            Stroke(M,{-9.+S*.61,16.+I*.33,6.76},1.11,.16,1.14,Nickel);
    }
    M.Part({-9.,13.,5.5},Axis::Top,0.,0.,6,{{0.,1.77,-49.,Trim},{1.86,1.87,3.,Steel},
        {2.06,1.62,56.,Nickel},{2.12,.59,74.,Trim},{2.19,.51,31.,Steel}});
}

inline void Lid(Mesh& M)
{
    const auto K=M.Vertices.size();
    Shell(M,{13.9,0.,0.},Axis::Top,42.,28.,2.47,1.56,Paint,4,.51);
    Plaque(M,{13.9,0.,2.34},39.93,25.86,.54,1.,Mat,3,Axis::Top);
    for (int I=0;I<4;++I)
    {
        const double D=1.12+.18*I;
        Wrench(M,4.93+5.74*I,20.+2.6*I,D,3.48);
        Type(M,{4.93+5.74*I,0.,3.955},I==0 ? U"10":I==1 ? U"13":I==2 ? U"17":U"21",.87,Canvas);
    }
    for (double S:{-1.,1.})
        Tube(M,Petrol,.41,8,1.68,{{1.47,6.8*S,2.63},{2.77,6.8*S,4.61},
            {25.03,6.8*S,4.61},{26.51,6.8*S,2.64}});
    // Откинутая крышка опирается на заднюю грань. Нормали вращаем вместе с ней.
    constexpr double Angle=.207;
    for (auto J=K;J<M.Vertices.size();++J)
    {
        auto& Vert=M.Vertices[J];
        for (auto* P:{Vert.Position,Vert.Normal})
        {
            const double X=P[0],Z=P[2];
            P[0]=float(X*std::cos(Angle)-Z*std::sin(Angle));
            P[2]=float(Z*std::cos(Angle)+X*std::sin(Angle));
        }
        Vert.Position[0]+=18.4f;
        Vert.Position[2]+=3.f;
    }
}
}

inline Mesh Kit()
{
    using namespace Detail;
    Mesh M;
    Shell(M,{},Axis::Top,42.,36.,5.44,1.76,Paint,5,.53);
    Plaque(M,{0.,0.,5.32},40.68,34.65,.19,1.42,Mat,4,Axis::Top);
    for (double S:{-1.,1.})
    {
        Shell(M,{0.,S*20.29,4.81},Axis::Top,1.29,33.21,2.19,.63,Petrol,3,.22);
        Shell(M,{S*17.27,0.,4.81},Axis::Top,40.21,1.28,2.19,.63,Petrol,3,.21);
        Tube(M,Steel,.83,10,0.,{{18.11,12.*S,4.52},{18.11,17.*S,4.52}});
        for (double X:{-18.71,18.21})
            Shell(M,{X,11.86*S,2.32},Axis::Top,4.36,1.68,2.77,.41,Trim,3,.12);
        Shell(M,{-18.88,7.93*S,1.84},Axis::Top,2.21,2.32,4.91,.64,Iron,3,.28);
    }
    Shell(M,{-20.,0.,4.99},Axis::Top,17.42,2.76,2.01,.95,Bakelite,4,.32);
    for (double X:{-3.,8.61}) Stroke(M,{X,0.,5.96},.71,38.87,1.2,Paint);
    for (int I=0;I<9;++I)
    {
        const double Y=(I-4)*4.18;
        Socket(M,13.36,Y,1.06+.087*I);
        constexpr std::u32string_view Sizes[]{U"8",U"10",U"11",U"12",U"13",U"14",U"15",U"17",U"19"};
        Type(M,{10.44,Y,5.55},Sizes[I],1.04,Canvas);
    }
    Ratchet(M);
    Pliers(M);
    for (double D:{-1.,1.})
    {
        const double X=-9.+D*3.29;
        Tube(M,Nickel,.33,10,0.,{{X,-16.24,6.55},{X,-9.,6.55}});
        Stroke(M,{X,-16.73,6.55},.86,1.12,.17,Trim);
        if (D>0.) Stroke(M,{X,-16.73,6.55},.17,1.12,.86,Trim);
        Tube(M,D<0. ? BlueGrip:Tomato,1.36,14,0.,{{X,-10.91,6.87},{X,-1.61,6.87}});
        for (int I=0;I<4;++I)
            Tube(M,Iron,1.4,14,0.,{{X,-9.8+I*2.,6.87},{X,-9.42+I*2.,6.87}});
    }
    Lid(M);
    return M;
}

namespace Detail
{
inline void Intercom(Mesh& M)
{
    // Алюминиевая панель с бакелитовой клавишей и двумя шкалами пиков.
    Shell(M,{62.,0.,92.},Axis::Top,17.4,44.,6.16,1.5,Petrol,5,.57);
    Shell(M,{62.,0.,98.04},Axis::Top,16.87,43.41,.42,1.28,Steel,3,.15);
    Plaque(M,{62.,0.,98.44},16.09,42.67,.16,.94,Iron,4,Axis::Top);
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
        Crosshead(M,{62.+19.92*S,6.85*D,98.6});
    M.Part({49.,0.,98.57},Axis::Top,0.,0.,16,{{0.,5.46,-77.,Rubber},{.49,5.52,1.,Steel},
        {.79,5.21,57.,Nickel},{.82,4.96,92.,Nickel},{.68,4.83,144.,Brake},
        {.67,4.31,93.,Brake},{.8,4.24,27.,Panel},{.86,3.76,81.,Panel},{.45,3.44,173.,Rubber},
        {.37,3.11,87.,Rubber}});
    M.Part({49.,0.,98.93},Axis::Top,0.,0.,15,{{0.,2.91,-75.,Record},{.39,3.15,-4.,Record},
        {2.21,3.17,4.,Tomato},{2.49,3.01,49.,Tomato},{2.57,2.83,84.,Tomato}});
    Plaque(M,{61.,0.,98.58},14.34,7.65,.38,.75,Magnet,4,Axis::Top);
    Plaque(M,{72.,0.,98.58},14.62,6.61,.38,.62,Glass,4,Axis::Top);
    for (int I=-6;I<=6;++I)
    {
        for (double S:{-1.,1.})
            Stroke(M,{61.87+S*.84,double(I),98.96},1.31,.74,.08,I<3 ? Paint:Brake);
        Pen{M,{60.,double(I),98.99},true}.Line(.09,Canvas,{{0.,-.12},{0.,I%3==0 ? -.74:-.41}});
    }
    for (double Y:{-6.28,-.86})
        Pen{M,{58.34,Y,98.99},true}.Line(.103,Canvas,{{-.29,0.},{.29,0.}});
    Type(M,{58.34,-5.,98.99},U"20",.83,Canvas);
    Type(M,{58.34,0.,98.99},U"6",.83,Canvas);
    Type(M,{58.34,5.,98.99},U"0",.83,Canvas);
    Type(M,{67.,0.,98.62},U"УРОВЕНЬ",1.47,Canvas);
    for (int I=-6;I<=6;++I) Stroke(M,{79.,double(I),98.61},3.71,.52,.05,Ebony);
    for (double S:{-1.,1.})
    {
        M.Part({84.,4.*S,95.63},Axis::Back,0.,0.,5,{{0.,1.58,-71.,Steel},{.51,1.63,0.,Nickel},
            {.72,1.26,54.,Panel},{3.71,1.16,3.,Rubber},{4.02,.67,51.,Trim}});
        Tube(M,S<0. ? Rubber:Record,.39,7,3.4,{{87.92,4.*S,95.63},{91.,4.*S,95.63},
            {96.,S*4.,92.43},{105.,S*5.,92.43},{117.,S*3.,92.43}});
        Tube(M,Nickel,.86,9,0.,{{117.,S*3.,92.86},{119.67,S*3.,92.86}});
    }
}

inline void Surface(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double Y=81.*S;
        Shell(M,{79.,Y,3.},Axis::Top,10.,72.,82.,.82,Paint,3,.54);
        Shell(M,{79.,Y,0.},Axis::Top,13.,74.,3.46,1.36,Rubber);
        Stroke(M,{79.,Y,84.},78.,13.,4.,Steel);
        for (double X:{46.,112.}) for (double H:{8.,77.})
        {
            Tube(M,Iron,1.54,6,0.,{{X,Y-5.41,H},{X,Y+5.41,H}});
            Tube(M,Nickel,1.11,6,0.,{{X,Y-5.74,H},{X,Y+5.74,H}});
        }
    }
    Stroke(M,{113.,0.,60.},7.,153.,49.,Petrol);
    Tube(M,Steel,2.55,11,0.,{{51.,-77.,24.},{51.,77.,24.}});
    for (int I=-3;I<=3;++I)
    {
        Stroke(M,{116.78,I*21.,60.},1.32,18.21,43.,Paint);
        for (double H:{43.,77.}) Disk(M,{109.6,I*21.,H},1.56,.72,Steel,3);
    }
    Shell(M,{79.,0.,85.61},Axis::Top,184.,86.,6.31,1.55,Grain,4,.41);
    Shell(M,{79.,0.,87.01},Axis::Top,184.,86.,.94,1.54,Trim,4,.16);
    // Наборная дубовая плита. Плашки имеют разные волокна и оттенок лака.
    Noise G{5201};
    for (int I=0;I<10;++I)
    {
        const double Tint=.73+.32*G.Next();
        Drapery(M,41,6,[I](double U,double V)
        {
            return Point{36.63+8.47*(I+V),181.8*(U-.5),92.};
        },[&](double U,double V)
        {
            auto F=Walnut;
            F.Rough=float(.45+.11*G.Next());
            const double Dye=Tint+.081*G.Next()+.096*std::sin(13.*V+2.47*std::sin(U*9.+I));
            return Shade(F,V<.01 ? .52*Dye:Dye);
        });
    }
    for (int I=0;I<107;++I)
    {
        const double X=57.+58.*G.Next(),Y=(I%2 ? 1.:-1.)*(59.+22.*G.Next());
        Pen{M,{X,Y,92.014},true}.Line(.028+.09*G.Next(),I%3 ? Grain:Scratch,
            {{-4.,.17},{-1.,.07},{2.32,0.},{5.*G.Next()+3.,.21}});
    }
}
}

inline Mesh Bench()
{
    Mesh M;
    Detail::Surface(M);Detail::Intercom(M);
    return M;
}

inline Mesh Live()
{
    using namespace Detail;
    Mesh M;
    Rim(M,{49.,0.,99.27},4.55,.227,Ice,60);
    for (int I=-6;I<=0;++I) for (double S:{-1.,1.})
        Stroke(M,{61.87+.84*S,double(I),99.03},1.27,.72,.09,I ? Ice:Hot);
    Plaque(M,{72.,0.,98.93},14.21,6.18,.12,.44,Poppy,4,Axis::Top);
    const Pen E{M,{72.,-4.61,99.07},true};
    E.Line(.46,Canvas,{{-.91,1.},{-.53,1.47},{.41,1.47},{.93,1.01},{.93,-1.},
        {.44,-1.47},{-.51,-1.47},{-.94,-1.}});
    E.Line(.46,Canvas,{{-.45,0.},{.93,0.}});
    Type(M,{72.,1.49,99.07},U"ФИР",3.13,Canvas);
    return M;
}

inline Mesh Slip()
{
    using namespace Detail;
    Mesh M;
    Shell(M,{},Axis::Top,22.,13.,.085,.21,Canvas,3,.021);
    const Pen Print{M,{0.,0.,.097},true};
    Print.Line(.104,Stamp,{{-10.4,-5.92},{-10.4,5.92},{10.4,5.92},{10.4,-5.92},{-10.45,-5.92}});
    for (double S:{-1.,1.})
    {
        Pen{M,{4.22,7.82*S,.097},true}.Star(.71,Stamp);
        Print.Line(.071,Blue,{{-10.4,2.65*S},{10.4,2.65*S}});
    }
    Type(M,{4.29,0.,.099},U"БПАН",1.75,Stamp);
    Type(M,{0.,0.,.099},U"АВАНС",3.33,Blue);
    Type(M,{-4.15,0.,.099},U"ХАРОВСК  35",1.21,Stamp);
    return M;
}

namespace Detail
{
inline void Garage(Mesh& M)
{
    Noise G{5202};
    Stroke(M,{100.,0.,-4.2},700.,480.,8.,Floor);
    for (int J=0;J<5;++J) for (int I=0;I<7;++I)
    {
        const double X=-250.+100.*I,Y=-240.+96.*J;
        Drapery(M,9,9,[=](double U,double V){return Point{X+100.*V,Y+96.*U,0.};},
            [&](double U,double V)
            {
                const bool Track=std::abs(std::abs(Y+96.*U)-73.)<10.21 && X>58.;
                const bool SeamLine=U==0. || U==1. || V==0. || V==1.;
                auto F=Floor;
                F.Rough=float(.92-.13*G.Next()-(Track ? .23:0.));
                return Shade(F,(SeamLine ? .73:1.)*(Track ? .44:1.)*(.72+.32*G.Next()));
            });
    }
    Stroke(M,{100.,0.,321.},700.,490.,10.,Iron);
    for (double S:{-1.,1.})
    {
        Stroke(M,{100.,S*245.,158.},700.,10.,316.,Mortar);
        Stroke(M,{100.,S*238.,49.},700.,5.,98.,Paint);
        for (double H:{9.,94.,286.}) Stroke(M,{100.,S*235.,H},700.,8.,6.,Iron);
    }
    for (int I=0;I<6;++I)
    {
        const double X=-201.+116.*I;
        Stroke(M,{X,0.,306.},5.,480.,18.,Trim);
        for (double H:{296.,315.}) Stroke(M,{X,0.,H},18.,478.,2.,Steel);
        for (double Y:{-230.,230.})
        {
            if (I!=1) Stroke(M,{X,Y,150.},11.,12.,300.,Iron);
            Tube(M,Trim,2.81,8,0.,{{X,Y,239.},{X,.72*Y,304.}});
        }
    }
    Stroke(M,{456.,0.,158.},12.,480.,316.,Iron);
    for (int J=-15;J<=15;++J)
        Stroke(M,{448.,J*14.74,146.},7.,13.4,289.,Shade(Paint,.77+.33*G.Next()));
    for (double S:{-1.,1.})
    {
        Stroke(M,{443.,S*4.,144.},8.,6.72,288.,Steel);
        Tube(M,Trim,1.86,9,6.,{{440.,S*18.,124.},{429.,S*18.,124.},{429.,S*18.,89.},{440.,S*18.,89.}});
        for (double H:{24.,157.,271.})
        {
            Stroke(M,{442.,S*116.,H},6.,216.,7.,Iron);
            Tube(M,Steel,3.4,10,0.,{{440.,S*224.,H-7.},{440.,S*224.,H+7.}});
        }
    }
    // Ряды красного кирпича. Внизу — следы нескольких слоёв масляной краски.
    Stroke(M,{-255.,0.,158.},10.,480.,316.,Mortar);
    for (int I=0;I<32;++I) for (int J=-9;J<=9;++J)
    {
        const double Y=J*25.+(I%2 ? -6.25:6.25),H=4.94+I*9.86;
        if (H<204. && std::abs(Y+128.)<44.) continue;
        Stroke(M,{-249.77+.27*G.Next(),Y,H},2.19,24.27,9.13,Shade(I<10 ? Paint:Brick,.56+.64*G.Next()));
    }
    const auto Start=M.Vertices.size();
    Shell(M,{249.,128.,105.},Axis::Face,106.,210.,6.6,1.91,Trim,3,.41);
    Shell(M,{242.65,128.,102.},Axis::Face,96.,204.,3.31,1.1,Petrol,3,.23);
    for (double Z:{44.,153.}) Plaque(M,{239.46,128.,Z},82.,72.,1.16,1.73,Paint);
    Type(M,{238.13,128.,157.},U"35",32.,Canvas,false);
    Type(M,{238.1,128.,182.},U"БОКС",8.,Canvas,false);
    for (int I=0;I<7;++I) Stroke(M,{238.16,104.+8.*I,62.},.74,4.4,14.,Wire);
    Tube(M,Steel,1.31,9,4.87,{{239.5,92.,109.},{230.,92.,109.},{230.,92.,84.},{239.5,92.,84.}});
    for (double H:{36.,112.,175.}) Tube(M,Nickel,1.96,9,0.,{{240.,176.,H},{240.,176.,H+14.}});
    Yaw(M,Start,{},180.);
    PosadkaContract::Set::Detail::Window(M);
    PosadkaContract::Set::Detail::Heater(M);
}

inline void Shop(Mesh& M)
{
    const auto Work=M.Vertices.size();
    PosadkaContract::Set::Detail::Bench(M);
    Yaw(M,Work,{-34.,8.,0.},0.);
    const auto Grip=M.Vertices.size();
    Shell(M,{249.,-72.,142.},Axis::Face,231.,87.,8.,2.41,Petrol,4,.46);
    Plaque(M,{241.2,-72.,142.},226.,82.,1.61,1.54,Iron);
    for (int I=-5;I<30;++I) for (int J=0;J<12;++J)
        Pen{M,{239.55,-6.15*I,107.+6.13*J}}.Line(.92,Ebony,{{-.29,0.},{.29,0.}});
    for (double Y:{-178.,34.}) for (double H:{105.,176.}) Disk(M,{239.71,Y,H},1.06,.81,Nickel,3);
    const auto W=M.Vertices.size();
    PosadkaContract::Set::Detail::Spanners(M);
    Yaw(M,W,{36.,-2.,0.},0.);
    for (int I=0;I<5;++I)
        PosadkaContract::Set::Detail::Ring(M,{235.,-138.,145.},19.+1.86*I,.88,I==4 ? Record:Rubber);
    Tube(M,Trim,1.13,9,4.1,{{241.,-138.,171.},{228.,-138.,171.},{228.,-138.,176.}});
    Tube(M,Record,.88,8,8.,{{235.,-164.,145.},{235.,-165.,114.},{224.,-145.,108.}});
    Tube(M,Brass,1.68,10,0.,{{224.,-145.,108.},{219.,-135.,106.}});
    // Вывеска клуба с объёмными буквами и красной последней буквой.
    Shell(M,{249.,0.,214.},Axis::Face,140.,52.,5.91,3.6,Steel,5,.76);
    Plaque(M,{243.28,0.,214.},136.,48.,1.07,2.11,Petrol);
    for (int I=0;I<2;++I)
    {
        Type(M,{242.13-.73*I,-12.9,219.+.72*I},U"БПА",26.,I ? Canvas:Iron,false);
        Type(M,{242.13-.73*I,37.,219.+.72*I},U"Н",26.,I ? Poppy:Iron,false);
    }
    Type(M,{242.13,0.,197.},U"ХАРОВСК",8.21,Hot,false);
    for (double S:{-1.,1.}) Pen{M,{242.13,S*58.,217.}}.Star(6.87,Poppy);
    Tube(M,Iron,1.1,8,5.,{{244.,0.,240.},{244.,0.,257.},{245.,-200.,257.},{245.,-200.,87.}});
    Yaw(M,Grip,{},180.);
}

inline void Lights(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double Y=72.*S;
        Shell(M,{65.,Y,271.},Axis::Top,22.,114.,7.61,1.33,Paint,4,.51);
        Shell(M,{65.,Y,271.38},Axis::Bottom,21.53,113.,1.02,1.26,Nickel);
        for (double D:{-1.,1.})
        {
            Tube(M,Steel,.62,8,0.,{{65.+D*41.,Y,278.},{65.+D*41.,Y,316.}});
            Tube(M,Cold,1.49,14,0.,{{11.,Y+5.*D,268.64},{119.,Y+5.*D,268.64}});
            for (double T:{-1.,1.}) Stroke(M,{65.+54.73*T,Y+5.*D,269.},3.17,5.13,5.14,Trim);
        }
        Tube(M,Wire,.73,7,16.,{{65.,Y,278.},{65.,Y,298.},{65.,S*148.,284.},{65.,S*239.,295.}});
    }
    M.Part({-247.,-127.,226.},Axis::Back,0.,0.,9,{{0.,9.43,-67.,Trim},{4.61,9.54,-16.,Steel},
        {7.58,8.9,33.,Hot},{11.81,6.12,59.,Light},{13.,3.72,77.,Light}});
    for (double Z:{222.,226.,230.})
        Tube(M,Wire,.46,8,6.,{{-242.,-137.,Z},{-232.,-137.,Z},{-232.,-117.,Z},{-242.,-117.,Z}});
}
}

inline Mesh Room()
{
    Mesh M;
    Detail::Garage(M);
    Detail::Shop(M);
    Detail::Lights(M);
    return M;
}
}
