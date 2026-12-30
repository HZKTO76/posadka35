// №39 «Бронза не звенит». Лавка «Речной дом», см UE, камера с −X.
// Стол, матовое окно и витрины. Весы и предметы сделки ставятся отдельно.
#pragma once
#include "PosadkaDawnParcel.h"

namespace PosadkaAppraisal::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaDawn::Parcel::Bench::Print;
constexpr Finish Oak{0x502613,.41f,.02f},Edge{0x1d0d08,.51f,.025f},Moss{0x182519,.87f,.01f},
    Jadeite{0x045329,.17f,.13f},Lamp{0xffcc66,.19f,.01f},Smoke{0x0c1312,.19f,.04f},
    AmberGlass{0x904719,.29f,.22f},Frost{0x7c8d78,.49f,.018f},AmberLight{0xffeaba,.27f,.02f};
inline Finish Stain(Finish F,double K)
{
    const auto C=[&](int I){return unsigned(std::min(255.,((F.RGB>>I)&255u)*K))<<I;};
    return {C(16)|C(8)|C(0),F.Rough,F.Metal};
}

inline void Wood(Mesh& M,bool Upper)
{
    Noise G{1946u};
    const auto K=Mesh::Index(M.Vertices.size());
    const int N=Upper ? 74:61,W=Upper ? 165:98;
    for (int I=0;I<=N;++I) for (int J=0;J<=W;++J)
    {
        const double X=Upper ? -23.+72.*I/N:-445.+508.*I/N;
        const double Y=Upper ? -146.+292.*J/W:-336.+672.*J/W;
        const double Q=std::hypot(X-13.,Y*.17-4.);
        const double V=X+.41*std::sin(.096*Y)+.71*std::cos(Q);
        const double Fibre=.18*std::sin(3.1*V)+.11*std::cos(1.3*V-.07*Y);
        const double Fade=Upper ? std::exp(-.00033*Y*Y):.37;
        const double D=.54+.21*G.Next()+Fibre+.26*Fade;
        const double A=(I%10 ? 1.:.51)*(J%39 || Upper ? 1.:.66);
        Finish F=Upper ? Oak:Grain;
        F.Rough=float(.31+.28*Fade+.23*G.Next());
        M.Add({X,Y,Upper ? 100.:0.},Unit({.18*Fibre,.017*(G.Next()-.5),1.}),Stain(F,A*D));
        if (!I || !J) continue;
        const auto B=K+I*(W+1)+J,C=B-W-1;
        M.Indices.insert(M.Indices.end(),{C-1,B,B-1,C-1,C,B});
    }
}

inline void Counter(Mesh& M)
{
    Wood(M,true);
    Stroke(M,{13.,0.,96.74},72.,292.,6.48,Elm);
    Stroke(M,{-22.65,0.,97.26},.69,291.,1.67,Brass);
    Stroke(M,{15.,0.,47.},64.,284.,94.,Edge);
    for (int J=-2;J<=2;++J)
    {
        const double Y=55.*J;
        Shell(M,{-17.,Y,48.},Axis::Face,54.,79.,3.,2.4,Ash,4,1.17);
        Plaque(M,{-19.91,Y,48.},48.,73.,1.,2.78,Dull);
        Plaque(M,{-20.96,Y,48.},46.,71.,.56,2.76,Elm);
        Plaque(M,{-21.42,Y,48.},39.,64.,.76,2.12,Oak);
    }
    for (double H:{11.,88.,92.}) Stroke(M,{-19.,0.,H},6.,285.,2.,H==88. ? Brass:Ash);
    Shell(M,{-22.3,0.,55.},Axis::Face,81.,16.,.46,1.24,Brass);
    Print(M,{-22.81,0.,55.},U"РЕЧНОЙ ДОМ",6.7,Edge,false);
}

inline void Window(Mesh& M)
{
    // Пескоструйное рифлёное стекло. Вокруг латунной розетки нет
    // выреза наружу, за ней тёмная акустическая ткань.
    Stroke(M,{61.,0.,161.},4.,150.,129.,Frost);
    for (int I=-42;I<=42;++I)
        Stroke(M,{58.91,I*1.67,161.},.54,.85,121.,Stain(Frost,1.13+.09*std::sin(.47*I)));
    for (double S:{-1.,1.})
    {
        Stroke(M,{55.,S*74.,160.},10.,8.,123.,Elm);
        Stroke(M,{51.,S*73.,160.},4.,1.24,122.,Brass);
        Stroke(M,{54.,0.,161.+58.*S},8.,142.,6.,Ash);
        Stroke(M,{56.,S*52.,161.},6.,3.,111.,Elm);
    }
    Stroke(M,{54.,0.,195.},7.,144.,3.,Brass);
    M.Part({59.,0.,150.},Axis::Face,0.,0.,20,{{0.,14.71,-74.,Dull},{1.4,15.,-5.,Brass},
        {2.7,14.76,41.,Gilt},{3.7,13.1,64.,Brass},{4.,11.7,69.,Dull},{6.24,11.1,36.,Brass},
        {7.28,10.61,61.,Gilt},{7.4,9.78,85.,Brass},{5.52,8.72,167.,Dull},{5.48,8.27,93.,Felt}});
    for (int I=0;I<8;++I)
    {
        const double A=(I+.5)*Pi/4.,Y=12.9*std::cos(A),Z=150.+12.9*std::sin(A);
        Disk(M,{55.71,Y,Z},.84,1.,Brass,4);
        Stroke(M,{54.69,Y,Z},.11,1.21,.19,Wire);
    }
    for (int I=-21;I<=21;++I)
    {
        const double U=.39*I,H=std::sqrt(8.73*8.73-U*U);
        Tube(M,Trim,.068,5,0.,{{53.24,U,150.-H},{53.24,U,150.+H}});
        Tube(M,Wire,.063,5,0.,{{53.11,-H,150.+U},{53.11,H,150.+U}});
    }
    for (int I=-5;I<=5;++I)
    {
        const double H=1.61*I,W=2.*std::sqrt(9.71*9.71-H*H);
        Shell(M,{53.,0.,150.+H},Axis::Face,W,.87,2.,.32,Brass,3,.18);
    }
    for (double S:{-1.,1.}) Stroke(M,{52.,S*4.67,150.},1.46,.61,16.83,Dull);
    Plaque(M,{58.62,0.,126.},54.,9.,2.1,.87,Elm);
    Print(M,{56.45,0.,126.},U"ПРИЁМ",4.67,Porcelain,false);
}

inline void Banker(Mesh& M)
{
    M.Part({17.,83.,100.},Axis::Top,0.,0.,12,{{0.,10.,-79.,Rubber},{.86,10.33,-19.,Brass},
        {1.61,10.,51.,Brass},{2.67,7.91,56.,Pine},{3.12,7.71,19.,Dull},{3.7,6.22,68.,Brass},
        {5.2,3.2,39.,Gilt},{6.7,2.04,31.,Brass},{22.,1.83,0.,Brass},{24.,2.19,13.,Gilt},
        {26.,1.93,41.,Dull}});
    for (double S:{-1.,1.})
    {
        Tube(M,Brass,.85,12,4.,{{17.,83.,124.},{17.,83.+S*15.46,124.},
            {17.,83.+S*15.46,137.},{6.,83.+S*15.46,137.}});
        Tube(M,Gilt,1.58,11,0.,{{6.,83.+14.*S,137.},{6.,83.+16.37*S,137.}});
    }
    M.Part({6.,83.,138.},Axis::Top,7.,0.,11,{{-5.,7.14,-88.,Porcelain},{-4.,7.2,21.,Jadeite},
        {-.19,6.87,19.,Jadeite},{3.22,5.87,27.,Jadeite},{5.7,3.85,49.,Jadeite},
        {6.75,1.88,79.,Jadeite}});
    M.Part({6.,83.,133.},Axis::Bottom,6.,0.,6,{{0.,2.,-61.,Light},{1.63,1.91,31.,AmberLight},
        {2.,1.14,72.,AmberLight}});
    Tube(M,Wire,.38,7,2.8,{{18.,92.,101.},{28.,102.,100.44},{49.,111.,100.44},{62.,111.,107.}});
    for (int I=0;I<17;++I)
        M.Part({6.,96.,133.-.49*I},Axis::Bottom,0.,0.,2,{{0.,.14,-33.,Dull},{.27,.29,0.,Gilt},{.51,.14,61.,Brass}});
}

inline void Camera(Mesh& M,PosadkaStory::Handset::Point At,double Angle)
{
    const auto Start=M.Vertices.size();
    Shell(M,{5.,0.,6.1},Axis::Face,19.,12.,9.,1.48,Bakelite,4,.51);
    Shell(M,{5.1,0.,10.7},Axis::Face,19.18,2.6,9.36,.61,Nickel,3,.33);
    Shell(M,{5.,0.,.81},Axis::Face,18.46,1.62,9.16,.42,Trim);
    for (double S:{-1.,1.})
        M.Part({.4,6.41*S,12.},Axis::Top,0.,0.,5,{{0.,2.,-66.,Trim},{1.12,2.16,0.,Nickel},{1.4,1.94,66.,Steel}});
    Plaque(M,{-4.27,0.,10.69},7.,1.97,.33,.22,Ebony);
    Pen{M,{-4.64,0.,10.65}}.Text(U"ВОСТОК",.94,Ivory);
    M.Part({-4.,0.,5.77},Axis::Face,0.,0.,10,{{0.,4.43,-73.,Trim},{1.,4.56,0.,Nickel},
        {1.53,4.1,46.,Wire},{4.78,4.1,0.,Wire},{5.24,4.27,0.,Steel},{6.81,4.24,0.,Bakelite},
        {7.,3.84,81.,Nickel},{7.,2.91,90.,Wire},{6.39,2.76,173.,Smoke},{6.75,1.76,71.,Glass}});
    for (int I=0;I<32;++I)
    {
        const double A=I*Pi/16.,Y=4.11*std::sin(A),Z=5.77+4.11*std::cos(A);
        Tube(M,Trim,.14,5,0.,{{-5.55,Y,Z},{-8.71,Y,Z}});
    }
    Disk(M,{-4.02,-6.84,8.66},.73,.61,Vermilion,3);
    Yaw(M,Start,At,Angle);
}

inline void Case(Mesh& M,double Y,double W)
{
    Stroke(M,{61.,Y,121.},6.,W,242.,Edge);
    for (double D:{-1.,1.})
    {
        Stroke(M,{44.,Y+D*(W*.5-2.),121.},38.,4.,242.,Elm);
        Stroke(M,{25.,Y+D*(W*.5-2.),121.},3.,1.52,241.,Brass);
    }
    for (double H:{11.,51.,93.,140.,183.,228.})
    {
        Stroke(M,{44.,Y,H},38.,W,4.,Ash);
        Stroke(M,{25.,Y,H},2.,W,1.16,Dull);
    }
    Noise G{unsigned(391.+Y)};
    for (double H:{13.,53.,185.})
    {
        double U=Y-.5*W+6.;
        while (U<Y+.5*W-14.)
        {
            const double T=17.+G.Next()*15.,Size=4.+G.Next()*4.,X=34.+G.Next()*9.;
            const auto F=G.Next()>.51 ? Elm:G.Next()>.51 ? Pine:Maroon;
            Stroke(M,{X+10.,U+Size*.5,H+T*.5},20.,Size,T,F);
            for (double B:{3.,T-4.}) Stroke(M,{X,U+Size*.5,H+B},.87,Size-.36,.81,Brass);
            U+=Size+.31;
        }
    }
    for (int I=-1;I<=1;++I)
    {
        const double U=Y+I*.26*W;
        M.Part({44.,U,95.},Axis::Top,0.,0.,6,{{0.,7.,-82.,Dull},{3.,7.12,0.,Brass},{5.,6.,27.,Dull},
            {13.,8.,0.,I ? AmberGlass:Jade},{19.,6.,36.,Brass},{25.,2.,33.,Brass},{27.,3.,38.,Gilt}});
    }
    Camera(M,{43.,Y-16.,142.},17.);
    Camera(M,{44.,Y+14.,142.},-21.);
}


// Памятные вещи старого речного агентства. Линия на плане — ручная
// виньетка с причалами, в соседней рамке латунная модель буксира.
inline void Collection(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double Y=116.*S;
        Shell(M,{63.,Y,163.},Axis::Face,67.,91.,6.,2.21,Elm,4,.69);
        Plaque(M,{57.,Y,163.},62.,86.,1.,1.3,Brass);
        Plaque(M,{56.01,Y,163.},60.,84.,.63,.61,S<0. ? Paper:Pine);
        Print(M,{55.13,Y,195.},S<0. ? U"КУБЕНА":U"ХАРОВСК",5.37,S<0. ? Edge:Silk,false);
        for (double V:{-1.,1.}) for (double D:{-1.,1.})
        {
            Disk(M,{57.08,Y+V*31.5,163.+D*43.24},.87,.54,Brass,3);
            Stroke(M,{56.53,Y+V*31.5,163.+D*43.24},.09,.94,.18,Wire);
        }
    }
    const Pen P{M,{54.98,-116.,160.}};
    P.Line(3.62,Jade,{{-8.,-32.},{-7.,-19.},{1.,-14.},{-1.,-5.},{9.,3.},{8.,8.},
        {-9.,10.},{-12.,13.},{-9.,23.},{3.,27.}});
    P.Line(1.04,Jade,{{-23.,-27.},{-13.,-18.},{-8.,-20.}});
    P.Line(.52,Elm,{{-18.,18.},{-1.,16.},{9.,11.},{11.,-7.},{-5.,-13.},{-11.,-7.}});
    for (int I=-3;I<=3;++I)
        Stroke(M,{55.22,-116.+7.*I,157.},.14,.11,55.,Scratch);
    Pen{M,{54.61,-97.,178.}}.Star(5.3,Maroon);
    Print(M,{54.69,-100.,143.},U"ПОРТ",3.41,Elm,false);
    for (int I=0;I<6;++I)
        Stroke(M,{54.89,116.,141.+1.17*I},1.61,28.+3.31*I,1.41,Brass);
    Stroke(M,{54.,116.,149.},3.,49.,3.,Gilt);
    Stroke(M,{54.,118.,154.},3.27,29.,7.,Brass);
    Stroke(M,{54.,111.,161.},3.47,11.,6.,Gilt);
    Stroke(M,{54.,111.,164.},3.7,14.,1.41,Brass);
    Stroke(M,{54.,122.,164.},3.6,4.73,14.,AmberGlass);
    Stroke(M,{54.,122.,171.},3.66,5.41,2.,Gilt);
    Tube(M,Brass,.47,7,0.,{{54.,98.,150.},{54.,98.,177.}});
    Pen{M,{53.,116.,160.}}.Line(.46,Gilt,{{-24.,-10.},{-18.,14.},{8.,-2.},{23.,-10.}});
    for (int I=0;I<6;++I) Disk(M,{52.4,107.+4.1*I,155.},1.32,.41,Glass,4);
    for (int K=0;K<7;++K)
    {
        const double Y=110.+19.*std::sin(2.74*K);
        Pen{M,{55.17,Y,138.-1.68*K}}.Line(.48,Silk,{{-4.,0.},{0.,.7},{3.,-.17},{6.,.33}});
    }

    // Ниша под стеклом для передачи предметов. Ни одна деталь не
    // выходит за X=49. Над ней табличка и перфорированный динамик.
    Shell(M,{59.,0.,111.},Axis::Face,61.,15.,6.4,1.36,Brass,3,.41);
    Plaque(M,{52.61,0.,111.},57.,11.,.81,.87,Felt);
    Stroke(M,{51.26,0.,106.81},3.51,56.,2.,Dull);
    Stroke(M,{51.42,0.,115.17},1.42,55.,1.,Gilt);
    Plaque(M,{58.62,0.,207.},101.,16.,3.45,.76,Pine);
    Print(M,{55.,0.,207.},U"РЕЧНОЙ ДОМ",8.6,Porcelain,false);
    // Пара журналов, обрез страниц и резинки. У старого аппарата
    // крышка лежит рядом, ремешок спущен на прилавок.
    for (int I=0;I<3;++I)
    {
        const auto K=M.Vertices.size();
        const auto Cover=I==2 ? Grain:I ? Maroon:Pine;
        Shell(M,{0.,0.,0.},Axis::Top,24.,33.,.65,.81,Cover,3,.16);
        Shell(M,{0.,0.,.62},Axis::Top,23.42,31.41,4.11,.31,Paper,2,.14);
        Shell(M,{0.,0.,4.61},Axis::Top,24.,33.,.65,.81,Cover,3,.16);
        Shell(M,{0.,-11.,0.},Axis::Top,3.,33.,5.26,1.3,Cover,3,.27);
        for (double D:{-1.,1.}) Stroke(M,{0.,D*6.71,5.27},33.12,1.43,.14,Rubber);
        Yaw(M,K,{16.+I*1.31,117.-I*1.71,100.+5.26*I},9.*I-6.);
    }
    M.Part({5.,-107.,100.},Axis::Top,0.,0.,9,{{0.,5.,-81.,Wire},{1.,5.1,28.,Bakelite},
        {1.36,4.72,71.,Wire},{1.34,4.,112.,Ebony}});
    Tube(M,Elm,.71,9,6.,{{17.,-92.,105.},{18.,-114.,100.91},{-5.,-114.,100.81},
        {-9.,-79.,100.91},{15.,-73.,105.}});
    // Потёртые полукольца от кружки на клиентской стороне.
    for (int I=0;I<44;++I)
    {
        if (I%11<3) continue;
        const double T=.143*I;
        Pen{M,{-9.,83.,100.018},true}.Line(.33+.28*std::cos(5.*T),Grain,
            {{5.61*std::sin(T),5.61*std::cos(T)},{5.61*std::sin(T+.144),5.61*std::cos(T+.144)}});
    }
}

inline void Hall(Mesh& M)
{
    Wood(M,false);
    Stroke(M,{-191.,0.,297.},508.,672.,10.,Plaster);
    for (double X:{68.,-450.}) Stroke(M,{X,0.,146.},10.,672.,292.,Moss);
    for (double D:{-1.,1.})
    {
        Stroke(M,{-191.,341.*D,146.},508.,10.,292.,Moss);
        for (double Y:{197.,277.}) Case(M,Y*D,79.);
        for (double H:{76.,253.,279.}) Stroke(M,{56.,D*168.,H},14.,336.,11.,Elm);
        for (int I=0;I<7;++I)
        {
            const auto Start=M.Vertices.size();
            Stroke(M,{328.,0.,57.},16.,69.,114.,Elm);
            Stroke(M,{319.,0.,57.},3.,55.,96.,Oak);
            Shell(M,{333.,0.,175.},Axis::Face,61.,78.,8.,3.,Brass);
            Plaque(M,{325.,0.,175.},55.,72.,1.6,2.,Silk);
            Plaque(M,{323.,0.,175.},48.,65.,1.6,2.,Stain(Moss,.6+.24*I));
            Pen{M,{321.,0.,175.}}.Star(13.,Dull);
            Yaw(M,Start,{-403.+I*69.,0.,0.},90.*D);
        }
        Tube(M,Brass,1.66,9,4.,{{58.,D*192.,224.},{18.,D*192.,224.},{18.,D*192.,217.}});
        M.Part({18.,D*192.,218.},Axis::Bottom,0.,0.,8,{{0.,3.,-51.,Dull},{6.,10.,-30.,Brass},
            {7.1,10.,32.,Gilt},{7.2,5.,72.,Light},{12.,4.21,27.,Lamp},{13.,2.,64.,Lamp}});
    }
    for (int I=-2;I<=2;++I)
    {
        const auto K=M.Vertices.size();
        if (I%2)
        {
            Stroke(M,{55.,0.,120.},13.,115.,240.,Elm);
            for (double S:{-1.,1.})
            {
                Stroke(M,{42.,S*28.,119.},9.,54.,226.,Ash);
                for (double H:{59.,170.})
                {
                    Stroke(M,{36.,S*28.,H},6.,47.,99.,Dull);
                    Stroke(M,{34.,S*28.,H},4.,44.,96.,Edge);
                }
                Disk(M,{37.,S*7.,117.},3.37,5.,Brass,5);
            }
        }
        else Case(M,0.,115.);
        Yaw(M,K,{-382.,I*116.,0.},180.);
    }
    for (int I=-2;I<=2;++I) Stroke(M,{-202.+I*101.,0.,285.},18.,671.,14.,Elm);
}
}

inline Mesh Stage()
{
    Mesh M;
    M.Vertices.reserve(132000);
    M.Indices.reserve(465000);
    Detail::Hall(M);
    Detail::Window(M);
    Detail::Counter(M);
    Detail::Banker(M);
    Detail::Collection(M);
    Detail::Camera(M,{17.,-83.,100.},14.);
    return M;
}
}
