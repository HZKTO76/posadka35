// №86. Рулонная кровля, вентустановки, навигационные огни и шкаф управления.
#pragma once
#include "PosadkaRoofProps.h"
#include "PosadkaGraceScene.h"

namespace PosadkaRoof::Rooftop
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaPrice::Desk::Fastener;
using PosadkaWharf::Decor::Form;
using PosadkaGrace::Interior::Belt;
using PosadkaGrace::Interior::Graphite;
using PosadkaGrace::Interior::Canary;
using PosadkaGrace::Interior::Milk;
using PosadkaGrace::Interior::Warm;
constexpr Finish Zinc{0x586065,.45f,.75f},Iron{0x282d2f,.53f,.42f},Tar{0x13151a,.83f,.006f},
    Rust{0x51241b,.71f,.12f},Seal{0x0f1012,.75f,.003f},Enamel{0x233f3d,.5f,.14f},
    Light{0xff1106,.26f,.007f},Cloth{0xff4603,.72f,0.f},Grey{0x949e9f,.81f,.01f};
inline void FaceLug(Mesh& M)
{
    Yaw(M,0,{-245.,-130.,0.},0.);
    Yaw(M,0,{245.,130.,0.},34.);
}

inline Mesh Surface()
{
    Mesh M;
    PosadkaWharf::Decor::Footing(M);
    FaceLug(M);
    const auto Legs=M.Vertices.size();
    PosadkaWharf::Decor::Footing(M);
    Yaw(M,Legs,{-248.,-130.,0.},0.);
    Yaw(M,Legs,{199.,27.,0.},-114.);
    Stroke(M,{0.,0.,-16.},970.,1100.,30.,Tar);
    Noise N{8612};
    for (int J=-5;J<=5;++J)
    {
        const double Y=100.*J;
        Stroke(M,{0.,Y,-.48},948.,99.94,.96,Shade(Tar,.86+.28*N.Next()));
        Stroke(M,{0.,Y-49.76,.02},940.,1.1,.13,Seal);
        for (int I=-2;I<=2;++I)
        {
            const double X=194.*I+(J%2 ? 38.:-29.);
            Stroke(M,{X,Y,-.022},1.72,99.46,.18,Iron);
        }
    }
    for (double A:{0.,90.,180.,270.})
    {
        const auto Start=M.Vertices.size();
        Stroke(M,{465.,0.,12.},29.,958.,28.,Iron);
        Stroke(M,{465.,0.,27.},33.,965.,1.68,Zinc);
        for (int I=-3;I<=3;++I)
        {
            const double Y=129.*I;
            Tube(M,Iron,2.5,10,0.,{{457.,Y,27.},{457.,Y,104.}});
            Stroke(M,{458.,Y,28.8},12.,13.,2.6,Zinc);
        }
        for (double Z:{56.,104.}) Tube(M,Zinc,2.43,10,0.,{{457.,-457.,Z},{457.,457.,Z}});
        Yaw(M,Start,{},A);
    }
    // Выход с лестницы за спинами друзей.
    Shell(M,{-343.,72.,0.},Axis::Top,245.,184.,243.,3.1,Iron);
    Stroke(M,{-343.,72.,244.},201.,254.,5.13,Zinc);
    Stroke(M,{-250.,72.,105.},4.,112.,210.,Seal);
    Stroke(M,{-247.,72.,105.},3.,105.,204.,Enamel);
    for (int J=0;J<13;++J) Stroke(M,{-245.,72.,42.+3.17*J},1.67,72.,1.74,Zinc);
    Tube(M,Steel,1.54,12,3.,{{-246.,107.,97.},{-239.,107.,97.},{-239.,107.,127.},{-246.,107.,127.}});
    Shell(M,{-241.,96.,210.},Axis::Back,36.,13.,6.,5.7,Steel);
    Shell(M,{-235.,96.,210.},Axis::Back,31.,9.,2.,4.,Warm);
    Stroke(M,{-246.,96.,210.},11.,34.,11.,Belt);
    return M;
}

inline Mesh Sky()
{
    Mesh M=PosadkaGrace::Interior::Skyline();
    for (double A:{90.,180.,270.})
    {
        const auto Begin=M.Vertices.size();
        Drapery(M,31,32,[](double U,double V)
        {
            return Point{1890.,4400.*U-2200.,-1920.+4100.*V};
        },[](double U,double V)
        {
            const double T=V-.489;
            return Shade(Finish{0x354c77,.95f,0.f},.18+(.67+.21*std::cos(32.*U))*std::exp(-251.*T*T));
        });
        Noise N{unsigned(731.+A)};
        for (int K=-8;K<=8;++K)
        {
            const double Z=95.+92.*N.Next(),Y=190.*K+22.*N.Next(),X=1225.+145.*N.Next();
            Stroke(M,{X,Y,Z-172.},129.,163.,344.,Tar);
            Stroke(M,{X,Y,Z},138.,171.,4.,Seal);
            for (int J=0;J<18;++J) if (N.Next()>.52)
                Stroke(M,{X-64.8,Y-65.+25.*(J%6),Z-19.-26.*(J/6)},1.6,11.,12.,Shade(Warm,.28+.72*N.Next()));
        }
        Yaw(M,Begin,{},A);
    }
    return M;
}

inline Mesh Fans()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        const double X=S<0. ? 146.:-43.,Y=332.*S;
        for (double DX:{-71.,71.}) Stroke(M,{X+DX,Y,11.},18.,132.,22.,Iron);
        Shell(M,{X,Y,21.},Axis::Top,116.,203.,84.,3.,Zinc,5,.7);
        Shell(M,{X,Y,104.},Axis::Top,118.,206.,4.,1.48,Iron);
        const auto Edge=M.Vertices.size();
        for (int J=0;J<16;++J)
            Plaque(M,{0.,0.,32.+4.44*J},185.,3.31,2.46,1.12,Graphite);
        for (int J=-3;J<=3;++J) Stroke(M,{-2.62,32.*J,63.},3.,2.,79.,Steel);
        Yaw(M,Edge,{X,Y-58.*S,0.},90.*S);
        for (double D:{-48.,48.})
        {
            const double Q=X+D;
            M.Part({Q,Y,107.},Axis::Top,0.,0.,17,{{0.,41.,-68.,Iron},{3.,40.,12.,Zinc},
                {4.,36.,34.,Steel},{4.51,35.,71.,Belt}});
            for (int J=0;J<7;++J)
            {
                const auto I=M.Vertices.size();
                Shell(M,{16.1,0.,111.54},Axis::Top,9.4,32.,.47,4.1,Iron);
                Yaw(M,I,{Q,Y,0.},J*360./7.);
            }
            const auto From=M.Vertices.size();
            for (double R:{6.,14.,22.,30.,37.}) PosadkaGrace::Interior::Rim(M,R,113.34,.74,.8,Zinc);
            Yaw(M,From,{Q,Y,0.},0.);
            for (int J=-33;J<=33;J+=6)
            {
                const double V=std::sqrt(37.*37.-J*J);
                Tube(M,Steel,.43,5,0.,{{Q+J,Y-V,112.46},{Q+J,Y+V,112.46}});
            }
        }
        // Воздуховод с хомутами и спуск к кровельной проходке.
        Tube(M,Zinc,19.,22,38.,{{X+101.,Y,61.},{X+207.,Y,61.},{X+207.,Y,1.}});
        for (double D:{114.,142.,164.}) Tube(M,Iron,19.91,18,0.,{{X+D,Y,61.},{X+D+2.61,Y,61.}});
        Shell(M,{X+207.,Y,0.},Axis::Top,55.,55.,12.,6.,Seal);
    }
    return M;
}

inline Mesh Beacons()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        const double X=S<0. ? 307.:350.,Y=S<0. ? -186.:214.,Z=S<0. ? 201.:185.;
        Shell(M,{X,Y,0.},Axis::Top,38.,38.,12.,4.,Iron);
        for (double D:{-1.,1.}) for (double T:{-1.,1.}) Fastener(M,X+D*14.,Y+T*14.,12.01,2.);
        Tube(M,Zinc,4.42,14,0.,{{X,Y,12.},{X,Y,Z-8.}});
        M.Part({X,Y,Z-14.},Axis::Top,0.,0.,13,{{0.,5.,-69.,Iron},{3.,9.,-6.,Zinc},
            {5.,9.,0.,Graphite},{6.,7.11,36.,Iron},{16.,6.89,3.,Light},{20.,5.71,53.,Light},
            {21.,4.1,77.,Light}});
        const auto From=M.Vertices.size();
        for (int I=0;I<6;++I) PosadkaGrace::Interior::Rim(M,7.17,Z-7.+1.86*I,.34,.84,Light);
        Yaw(M,From,{X,Y,0.},0.);
        Tube(M,Seal,.93,7,2.,{{X-4.,Y,Z-13.},{X-5.,Y,18.},{X-28.,Y,1.},{X-42.,S*366.,1.}});
        for (int I=0;I<5;++I)
            Tube(M,Steel,6.,13,0.,{{X,Y,24.+I*29.},{X,Y,26.+I*29.}});
    }
    return M;
}
inline void Shelf(Mesh& M)
{
    // Под откидной полкой два кронштейна. Телефон лежит экраном вверх.
    for (double X:{39.,64.})
        Tube(M,Zinc,1.39,8,1.84,{{X,87.,54.},{X,117.,92.},{X,117.,94.}});
    Shell(M,{52.,109.,93.},Axis::Top,42.,33.,2.,1.55,Iron,5,.66);
    Shell(M,{52.,109.,95.},Axis::Top,40.,31.,.16,1.19,Seal);
    constexpr double X=51.,Y=102.,Z=95.16;
    for (double DX:{-5.71,3.65})
        Shell(M,{X+DX,Y,Z},Axis::Top,6.13,1.9,.145,.68,Belt,6,.052);
    constexpr Finish Screen{0x032329,.18f,.002f};
    Shell(M,{X,Y,Z+.848},Axis::Top,6.24,12.83,.034,.84,Screen,8,.014);
    Type(M,{X+3.56,Y,Z+.91},U"РОМА",.96,Milk);
    Type(M,{X+2.17,Y,Z+.91},U"СВЯЗЬ",.59,Grey);
    for (int J=0;J<4;++J)
        Stroke(M,{X+5.18+.056*J,Y+1.73+.21*J,Z+.90},.21+.112*J,.113,.022,Milk);
    Shell(M,{X-4.55,Y,Z+.89},Axis::Top,1.43,1.43,.025,.71,Light,8,.01);
    Pen{M,{X-4.55,Y,Z+.94},true}.Line(.18,Milk,{{-.42,-.08},{-.37,.12},{.37,.12},{.42,-.08}});
    Shell(M,{X-.94,Y,Z+.89},Axis::Top,2.11,2.11,.032,1.04,Milk,12,.015);
    Pen Sound{M,{X-.94,Y,Z+.94},true};
    Sound.Line(.31,Enamel,{{-.59,0.},{-.12,0.}});
    Sound.Line(.16,Enamel,{{-.41,0.},{-.13,.39}});
    Sound.Line(.16,Enamel,{{-.13,.39},{-.13,-.39}});
    Sound.Line(.16,Enamel,{{-.13,-.39},{-.41,0.}});
    for (double W:{.11,.41}) Sound.Line(.112,Enamel,{{W,.45},{W+.21,.19},{W+.21,-.19},{W,-.45}});
    // Нарезка на бородке, кнопки брелока и кольцо между ними.
    const auto K=M.Vertices.size();
    PosadkaGrace::Interior::Rim(M,1.64,.51,.16,.22,Nickel);
    Shell(M,{-4.1,0.,0.},Axis::Top,3.33,5.35,1.1,1.59,Belt,7,.39);
    for (double DX:{-5.42,-4.2})
        Shell(M,{DX,0.,1.09},Axis::Top,1.08,.81,.11,.39,Nickel,5);
    Type(M,{-2.95,0.,1.13},U"2114",.57,Milk);
    Shell(M,{2.72,0.,.01},Axis::Top,2.78,3.2,.75,1.039,Graphite,7,.28);
    Shell(M,{5.88,0.,.021},Axis::Top,.74,3.66,.31,.115,Steel);
    Stroke(M,{5.85,.19,.349},3.24,.16,.052,Trim);
    for (int I=0;I<6;++I) Stroke(M,{4.47+.53*I,-.41,.167},.32,.36+.14*std::sin(I*4.),.21,Nickel);
    Yaw(M,K,{51.,119.,Z},21.);
}

inline Mesh Case()
{
    Mesh M=PosadkaStory::Handset::Build();
    for (auto& V:M.Vertices)
    {
        for (auto* P:{V.Position,V.Normal})
        {
            const float X=P[0];
            P[0]=-P[1];P[1]=P[2];P[2]=-X;
        }
        V.Position[0]+=51.f;V.Position[1]+=102.f;V.Position[2]+=95.59f;
    }
    Shelf(M);
    // Под люком видны ряды автоматов, изоляторы и кабельные вводы.
    for (double Y:{14.,84.}) for (double X:{41.,90.})
        Shell(M,{X,Y,0.},Axis::Top,11.,11.,6.1,2.3,Belt);
    Shell(M,{65.5,49.,6.},Axis::Top,81.,60.,76.,1.44,Iron,4,.5);
    for (double X:{54.,94.}) Stroke(M,{X,49.,88.},2.6,80.,12.,Enamel);
    for (double Y:{10.,88.}) Stroke(M,{74.,Y,88.21},41.,2.,12.42,Enamel);
    for (int J=0;J<13;++J)
    {
        const double Y=19.+5.*J;
        Shell(M,{73.,Y,82.},Axis::Top,4.86,14.6,6.,.47,Grey);
        Stroke(M,{74.5,Y,88.52},1.68,3.76,1.32,J%4 ? Graphite:Vermilion);
        for (double X:{67.,79.}) Fastener(M,X,Y,88.01,.71);
        Tube(M,J%3 ? Seal:Rust,.57,7,2.,{{80.,Y,84.},{84.,Y,84.},{89.,Y,84.},{89.,Y,81.}});
    }
    for (double Y:{12.,86.})
    {
        Tube(M,Seal,.45,8,0.,{{53.6,Y,94.48},{93.3,Y,94.48}});
        Stroke(M,{74.,Y,93.93},40.,4.,.42,Graphite);
    }
    for (double Y:{22.,76.})
    {
        Tube(M,Steel,.69,10,0.,{{95.,Y-7.,96.},{95.,Y+7.,96.}});
        for (double S:{-1.,1.}) Tube(M,Nickel,1.14,10,0.,
            {{95.,Y+S*4.27,96.},{95.,Y+S*7.14,96.}});
        Stroke(M,{95.74,Y,92.8},1.71,13.94,5.64,Iron);
    }
    // Опорная планка, углублённый замок, маркировка и скошенный дождевой козырёк.
    Shell(M,{44.,49.,81.99},Axis::Top,82.,17.68,17.07,1.22,Enamel,6,.79);
    Shell(M,{44.,61.,99.05},Axis::Top,8.64,8.64,.115,1.,Zinc,6,.041);
    Shell(M,{44.,61.,99.15},Axis::Top,8.29,8.29,.1,.97,Belt,6,.031);
    Type(M,{49.79,61.,99.09},U"ЗАМОК",1.85,Milk);
    for (double Y:{12.,29.,49.,76.,86.})
        for (double X:{38.,50.}) Fastener(M,X,Y,99.07,.68);
    for (int J=0;J<8;++J)
        Shell(M,{43.,15.+1.69*J,99.05},Axis::Top,.76,6.91,.18,.38,Seal,4,.06);
    M.Part({44.,42.,99.04},Axis::Top,0.,0.,11,{{0.,3.07,-77.,Seal},{.21,3.13,3.,Iron},
        {.47,2.98,47.,Zinc},{.53,2.56,62.,Steel},{.75,2.16,36.,Seal},{.88,1.97,51.,Brass}});
    Stroke(M,{44.,42.,99.95},2.24,.63,.11,Belt);
    for (double Y:{12.,86.})
        for (double Z:{19.,73.}) Plaque(M,{35.51,Y,Z},4.6,6.94,.78,.62,Zinc);
    for (int J=0;J<9;++J)
        Plaque(M,{35.55,49.,21.+J*2.67},45.,1.71,1.44,.86,Seal);
    Type(M,{35.43,49.,62.},U"ВЕНТИЛЯЦИЯ",4.76,Grey,false);
    // Сгиб трубки проходит вне сектора крышки.
    Tube(M,Zinc,1.24,13,3.,{{93.,19.,74.},{99.,19.,74.},{99.,19.,137.},{82.75,19.,137.}});
    for (double Z:{78.,103.,119.})
        Tube(M,Iron,1.73,12,0.,{{99.,19.,Z},{99.,19.,Z+1.74}});
    Form(M,{82.,19.,137.},1.61,1.61,1.61,Brass,0.,0.,0.,11);
    return M;
}

inline Mesh Panel()
{
    Mesh M;
    Shell(M,{-21.,0.,-1.},Axis::Top,77.7,41.96,1.91,1.23,Enamel,6,.53);
    for (double Y:{-27.,27.})
    {
        Tube(M,Steel,1.14,12,0.,{{0.,Y-4.19,0.},{0.,Y+4.19,0.}});
        Shell(M,{-4.,Y,.88},Axis::Top,8.18,8.12,.36,.52,Zinc);
        for (double S:{-1.,1.}) Fastener(M,-5.78,Y+S*2.47,1.25,.69);
    }
    // Выштамповки, съёмная табличка, загнутый край, следы от пальцев.
    for (int J=0;J<6;++J)
    {
        const double X=-34.+J*5.17;
        for (double Y:{-28.,28.}) Shell(M,{X,Y,.86},Axis::Top,16.5,2.7,.94,1.32,Enamel,5,.44);
    }
    Shell(M,{-17.,0.,.89},Axis::Top,33.,15.,.19,.91,Zinc,5,.08);
    for (double Y:{-15.,15.}) for (double X:{-23.,-11.}) Fastener(M,X,Y,1.09,.45);
    Type(M,{-14.4,0.,1.105},U"ВУ 35",3.6,Graphite);
    Type(M,{-20.,0.,1.105},U"380 В",3.28,Maroon);
    for (double Y:{-9.,9.})
    {
        Shell(M,{-35.,Y,.88},Axis::Top,4.82,7.,.45,.76,Iron);
        for (double X:{-37.32,-32.73}) Fastener(M,X,Y,1.34,.52);
    }
    Tube(M,Steel,1.09,12,3.,{{-35.,-9.,1.27},{-35.,-9.,6.6},{-35.,9.,6.6},{-35.,9.,1.27}});
    Tube(M,Belt,1.38,12,0.,{{-35.,-5.6,6.6},{-35.,5.6,6.6}});
    return M;
}

inline Mesh Flag()
{
    Mesh M;
    // Две стороны стропы с оранжевой и светоотражающей разметкой.
    for (double S:{-1.,1.})
        Drapery(M,16,51,[=](double U,double V)
        {
            const double W=S*(U-.5),P=V*12.+W*1.44;
            return Point{.41+V*33.6, W*(1.1+6.2*std::min(1.,V*4.)),
                S*.071+V*(1.51*std::sin(P)+1.08*W*std::cos(7.*V))};
        },[](double U,double V)
        {
            const bool Band=(V>.61 && V<.77) || (V>.86 && V<.94);
            return Shade(U<.09 || U>.91 ? Canary:Band ? Milk:Cloth,.91+.091*std::cos(50.*U));
        });
    return M;
}
// В профиль отделяем от Гоши шерстяной шапкой, стёганой курткой
// и жестом в перчатке. Ступни остаются на общей кровле.
inline Mesh Partner()
{
    Mesh M;
    constexpr Finish Coat{0x580e08,.63f,.004f},Wool{0xa38e6d,.96f,.002f},
        Skin{0x482219,.82f,.002f},Stubble{0x180e0a,.79f,.002f};
    Form(M,{0.,0.,83.},13.,19.,13.,Graphite);
    Drapery(M,64,73,[](double U,double V)
    {
        const double A=-2.*Pi*U,B=std::pow(std::abs(std::sin(19.*V+.23*std::sin(4.*A))),.45);
        const double R=17.2+1.74*B+3.3*V+.35*std::sin(8.*A+29.*V)+.6*std::sin(9.*A);
        return Point{R*.72*std::cos(A)-3.*V,R*std::sin(A),83.+V*65.};
    },[=](double U,double V){return Shade(V<.074 ? Tar:Coat,.84+.061*std::sin(29.*V+24.*U));});
    Form(M,{-3.,0.,144.4},15.1,23.4,9.78,Coat,0.,0.,.022,26);
    Form(M,{3.,0.,150.},13.,18.,11.9,Shade(Coat,.67),0.,0.,.036);
    Tube(M,Seal,1.1,7,3.,{{-13.1,0.,83.},{-16.13,0.,119.},{-19.,0.,140.},{-15.,0.,152.}});
    Tube(M,Zinc,.41,7,3.,{{-14.,0.,83.},{-17.1,0.,119.},{-20.,0.,140.},{-16.,0.,152.}});
    for (double S:{-1.,1.})
    {
        Tube(M,Belt,.65,7,0.,{{-14.,S*9.,98.},{-11.,S*14.,111.}});
        Form(M,{-2.,S*21.4,131.7},8.,8.,20.6,Coat,3.,-2.*S,.049,25);
    }
    Form(M,{-10.,22.,108.},7.,7.66,16.,Shade(Coat,.78),6.61,7.,.039);
    Form(M,{-14.,16.,102.},5.6,4.65,5.6,Seal,-2.,2.);
    // Рука прерывает собеседника.
    Form(M,{-16.,-23.,123.},14.31,7.33,9.,Coat,-7.2,1.,.041);
    Form(M,{-27.3,-22.,128.},8.6,6.7,7.6,Coat,-3.,2.,.031);
    Form(M,{-32.,-21.,133.},5.61,5.91,5.11,Seal,-2.,1.3);
    Form(M,{-36.,-20.,137.},4.2,4.31,5.81,Graphite,-2.,.54,.011);
    for (int J=0;J<3;++J)
        Form(M,{-39.,-22.+J*2.21,139.},2.07,1.41,3.21,Seal,1.12,.13,0.,14);
    Form(M,{-40.,-17.3,143.},2.4,1.26,5.4,Graphite,-3.3,.5);
    Form(M,{-36.,-15.8,138.},1.76,1.23,3.32,Belt,-1.65,.44);
    Form(M,{-5.,0.,156.},7.8,7.7,10.4,Stubble);
    Form(M,{-6.8,0.,169.},10.79,8.6,12.94,Skin,.18,0.,.002,32);
    Form(M,{-10.1,0.,162.},8.31,7.56,7.45,Stubble,.72,0.,.013);
    Form(M,{-17.,0.,167.52},2.67,1.86,3.34,Skin,1.12);
    Form(M,{-18.29,0.,162.32},1.03,2.58,.7,Belt);
    for (double S:{-1.,1.})
    {
        Form(M,{-14.,S*3.94,166.7},3.89,3.24,3.66,Skin);
        Form(M,{-16.,S*3.47,169.},1.48,1.75,1.25,Stubble);
        Form(M,{-17.,S*3.47,170.1},1.13,2.78,.77,Tar,.3,-.47*S);
        Form(M,{-5.,8.43*S,166.5},1.85,1.19,3.43,Skin);
    }
    Form(M,{-6.,0.,178.},11.13,10.,9.24,Wool,2.,0.,.013,31);
    Drapery(M,144,10,[](double U,double V)
    {
        const double A=-U*2.*Pi,R=10.41+.09*std::sin(54.*A)+.23*std::sin(3.142*V);
        return Point{-6.57+1.1*R*std::cos(A),R*std::sin(A),171.7+V*5.26-1.05*std::cos(A)};
    },[=](double U,double V){return Shade(Wool,.82+.15*std::sin(108.*Pi*U)+.05*V);});
    Yaw(M,0,{199.,27.,0.},-114.);
    return M;
}
}
