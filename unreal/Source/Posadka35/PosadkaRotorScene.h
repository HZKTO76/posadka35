// №88. Съёмочная площадка в масштабе игры. Географическая привязка и высоты
// в PosadkaRotorGuide. Дальние силуэты и причал условные.
#pragma once
#include "PosadkaRotorStage.h"
#include "PosadkaRotorCraft.h"
#include "PosadkaRoccoDog.h"
#include "PosadkaBackwaterSet.h"

namespace PosadkaRotor
{
namespace Location
{
using namespace PosadkaBackwater::Set::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
constexpr Finish WhiteLine{0xc3cbbe,.77f,.012f},Sod{0x2f502f,.92f,.006f},LampGold{0xf8c564,.21f,.15f},
    Rust{0x692f20,.8f,.19f},IceBlue{0x7299ad,.32f,.52f};
inline Mesh Field()
{
    Mesh M;
    Noise Grain{88817};
    Drapery(M,184,220,[](double U,double V)
    {
        const double X=(V-.5)*10800.,Y=(U-.5)*6900.;
        return Point{X,Y,-.81+.006*std::hypot(X,Y)*std::sin(.008*X)*std::cos(.004*Y)};
    },[&](double U,double V)
    {
        return Shade(Sod,.67+.23*Grain.Next()+.15*std::cos(V*64.)+.06*std::cos(U*119.+V*17.));
    });
    // Центральный круг поля, временные конусы вне радиуса главного винта.
    for (int I=0;I<144;++I)
    {
        const double A=I*2.*Pi/144.,B=(I+1)*2.*Pi/144.;
        Tube(M,WhiteLine,5.3,6,0.,{{915.*std::cos(A),915.*std::sin(A),.2},{915.*std::cos(B),915.*std::sin(B),.2}});
    }
    Stroke(M,{0.,0.,0.},10.,6230.,.57,WhiteLine);
    for (int I=0;I<12;++I)
    {
        const double A=I*Pi/6.;
        const Point P{1035.*std::cos(A),1035.*std::sin(A),.4};
        M.Part(P,Axis::Top,0.,0.,16,{{0.,16.,0.,Dark},{3.,14.,0.,Red},{14.,10.,0.,Red},
            {21.,8.,0.,WhiteLine},{32.,4.,0.,Red},{34.,3.,0.,LampGold}});
    }
    for (double Y:{-3290.,3290.})
    {
        for (int K=-7;K<=7;++K)
        {
            const double X=K*718.;
            Stroke(M,{X,Y,82.},715.,14.,166.,Paint);
            Stroke(M,{X,Y,168.},715.,19.,8.,Zinc);
            for (int L=-4;L<=4;++L) Stroke(M,{X+L*79.,Y,81.},8.,21.,162.,Zinc);
        }
        for (double X:{-1810.,1810.})
        {
            Tube(M,Trim,12.,12,0.,{{X,Y,-4.},{X,Y,1064.}});
            for (int K=-2;K<=2;++K) for (int J=0;J<2;++J)
            {
                Stroke(M,{X+K*61.,Y,965.+J*61.},60.,34.,60.,Panel);
                Stroke(M,{X+K*61.,Y-std::copysign(18.,Y),965.+J*61.},55.,4.,55.,WhiteLine);
            }
        }
    }
    return M;
}
inline Mesh Rooftops()
{
    Mesh M;
    Noise Seed{83621};
    Stroke(M,{25200.,0.,-149.},55700.,21200.,34.,Paint);
    for (int K=0;K<30;++K)
    {
        const double X=6600.+1448.*K;
        for (double Side:{-1.,1.})
        {
            const double Y=Side*(1280.+Seed.Next()*3118.);
            const double H=350.+Seed.Next()*545.;
            Stroke(M,{X,Y,.5*H-65.},902.,722.,H+133.,Shade(Paint,.57+.39*Seed.Next()));
            for (int J=-2;J<=2;++J)
                Stroke(M,{X+J*164.,Y-361.*Side,H-104.},82.,8.,99.,Seed.Next()<.33 ? Porch:Glass);
            for (int J=0;J<=10;++J)
            {
                const double Width=898.-J*81.;
                Stroke(M,{X,Y,H+22.*J},Width,770.,23.,Shade(K%3 ? Zinc:Rust,.93+.07*Seed.Next()));
            }
            Tube(M,Panel,22.,8,0.,{{X+128.,Y-79.,H+54.},{X+128.,Y-79.,H+305.}});
        }
    }
    return M;
}
inline Mesh Boat()
{
    Mesh M;
    constexpr Finish BlueHull{0x264861,.4f,.46f};
    // Скуловые обводы с подъёмом носа. Полуширина к транцу 89 см.
    for (double Side:{-1.,1.})
    {
        Drapery(M,48,18,[&](double U,double V)
        {
            const double S=Side<0 ? 1.-U:U;
            const double B=1.-std::pow(std::max(0.,S),4.7);
            return Point{411.*S-203.,Side*B*(52.+38.*std::sin(V*1.6)),
                -43.+135.*V+24.*std::pow(S,3.)};
        },[&](double,double V){return V>.82 && V<.93 ? WhiteLine:BlueHull;});
        Tube(M,Zinc,2.3,9,6.,{{-142.,Side*62.,88.},{-142.,Side*62.,145.},{83.,Side*62.,145.},{92.,Side*56.,88.}});
        for (int I=-1;I<=1;++I)
            Tube(M,Rubber,10.,12,0.,{{I*83.,Side*92.,46.},{I*83.,Side*92.,93.}});
    }
    Stroke(M,{-198.,0.,24.},11.,170.,137.,BlueHull);
    Shell(M,{-38.,0.,84.},Axis::Top,332.,161.,14.,14.,WhiteLine,6,3.);
    Shell(M,{17.,0.,121.},Axis::Top,143.,109.,65.,13.,BlueHull,6,3.);
    Shell(M,{17.,0.,169.},Axis::Top,135.,102.,51.,9.,Glass,6,3.);
    Shell(M,{16.,0.,197.},Axis::Top,148.,118.,9.,5.,WhiteLine,5,2.);
    for (double X:{-47.,11.,80.}) Stroke(M,{X,0.,165.},6.,106.,61.,WhiteLine);
    // Кабель к топовому огню, черепичные рёбра крыши и спасательный круг на корме.
    for (int K=-3;K<=3;++K) Stroke(M,{12.,K*14.,202.},117.,2.3,3.,Zinc);
    for (int K=0;K<36;++K)
    {
        const auto At=[](double U){return Point{-132.+33.*std::cos(U),4.+33.*std::sin(U),101.};};
        Tube(M,K%9<2 ? WhiteLine:Red,6.,10,0.,{At(K*Pi/18.),At((K+1)*Pi/18.)});
    }
    Tube(M,Zinc,1.4,8,3.,{{-142.,0.,99.},{-75.,32.,151.},{-39.,1.,263.}});
    Tube(M,Trim,3.1,9,0.,{{-39.,1.,192.},{-39.,1.,278.}});
    Shell(M,{-39.,1.,278.},Axis::Top,21.,11.,8.,3.,LampGold,5,2.);
    return M;
}
// На гребнях при зависании виден след струи от винта. Буйки стоят
// в мировых координатах, а пятно под кабиной следует за пилотом.
inline Mesh Ripple()
{
    Mesh M;
    Drapery(M,184,184,[](double U,double V)
    {
        const double X=3700.*(V-.5),Y=3700.*(U-.5),R=std::hypot(X,Y);
        const double A=R*.19+.91*std::sin(X*.063)+.71*std::sin(Y*.08);
        const double H=std::exp(-std::pow((R-481.)/287.,2));
        const double Z=1.1*std::sin(.048*X+.032*Y+.4*std::cos(.093*X))+1.9*std::sin(.061*Y-.018*X+.72*std::sin(X*.036));
        return Point{X,Y,10.+(Z+2.57*H*std::sin(A))*std::clamp((1550.-R)/400.,0.,1.)
                           -std::max(0.,R-1420.)*.056};
    },[](double U,double V)
    {
        const double X=3700.*(V-.5),Y=3700.*(U-.5),R=std::hypot(X,Y);
        const double H=std::exp(-std::pow((R-481.)/287.,2));
        return Shade(Lake,1.+std::min(1.,H*2.)*(.14*std::sin(.09*X-.043*Y)+std::max(0.,.1+.46*std::sin(R*.19+std::cos(X*.049)))));
    });
    return M;
}
inline Mesh Channel()
{
    Mesh M;
    for (double X:{310.,882.}) for (double Y:{-189.,189.})
    {
        const auto F=Y<0. ? Red:LampGold;
        M.Part({X,Y,0.},Axis::Top,0.,0.,32,{{-18.,19.,0.,Dark},{5.,30.,0.,F},{32.,19.,0.,F},
            {36.,14.,0.,WhiteLine},{47.,13.,0.,WhiteLine},{67.,11.,0.,F},{72.,7.,0.,WhiteLine}});
        Tube(M,Trim,1.81,12,0.,{{X,Y,68.},{X,Y,98.}});
        Tube(M,LampGold,4.,12,0.,{{X,Y,95.},{X,Y,101.}});
    }
    return M;
}
}
inline PosadkaStory::Handset::Mesh Part(int I)
{
    if (I<Craft::Total) return Craft::Part(I);
    if (I>=DogBase) return Hound::Build(I-DogBase);
    if (I==Pitch) return Location::Field();
    if (I==City) return Location::Rooftops();
    if (I==Launch) return Location::Boat();
    if (I==Buoys) return Location::Channel();
    if (I==Spray) return Location::Ripple();
    PosadkaStory::Handset::Mesh M;
    namespace Set=PosadkaBackwater::Set::Detail;
    if (I==Water) Set::Water(M);
    if (I==Bank) Set::Shore(M,false);
    if (I==Sky) Set::SkyWall(M);
    return M;
}
}
