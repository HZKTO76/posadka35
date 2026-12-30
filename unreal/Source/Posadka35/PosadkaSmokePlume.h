// №20. Аналитическое поле в сантиметрах относительно окна в P35M.
// +X от стекла к улице, +Z вверх. Повторный запуск начинается с той же фазы.
#pragma once
#include "PosadkaDownpour.h"
#include <array>
#include <cmath>
#include <cstdint>

namespace PosadkaSmoke::Plume
{
using PosadkaRain::Point;
using PosadkaRain::Kind;
using PosadkaWeather::Smooth;
inline constexpr Point Origin{21428.1261,54670.3725,205.};
inline constexpr double Yaw=.220593;
inline constexpr int Jets=9,Puffs=14,Embers=13,Count=1+Jets*2+Puffs+Embers;

inline Point Relative(Point Eye)
{
    const double C=std::cos(Yaw),S=std::sin(Yaw);
    const Point P=Eye-Origin;
    return {P.X*C+P.Y*S,P.Y*C-P.X*S,P.Z};
}

struct Tint
{
    double R,G,B,Opacity;
    bool operator==(const Tint&) const=default;
};

struct Wisp
{
    Point At,Across,Along;
    Kind Mask;
    double Energy;
    Tint Low,High;
    double Taper;
    Point Corner(int J) const
    {
        const double K=J>=2 ? 1.:-1.;
        return At+Along*K+Across*((J==1 || J==2 ? 1.:-1.)*(1.-Taper*K));
    }
};

struct Field
{
    std::array<Wisp,Count> Sprites;
    double Lumens;
};

inline double Time(double Seconds,double Dt)
{
    return Dt>0. && std::isfinite(Dt) ? Seconds+Dt:Seconds;
}

inline Field Sample(double Seconds,Point Eye,double SunLux)
{
    Field Out{};
    const double Light=.88+.094*std::sin(9.2*Seconds)+.072*std::sin(14.3*Seconds+.93)
                      +.058*std::cos(23.6*Seconds)+.034*std::cos(38.7*Seconds+.71);
    const double Day=std::clamp(SunLux/65000.,0.,1.);
    const double Heat=(58.+8200.*Day)*Light;
    Out.Lumens=2950.*Light;
    const double Range=std::sqrt(Eye.Squared());
    int N=0;
    const auto Add=[&](Point Centre,Point Side,Point Up,Kind Shape,double Energy,Tint A,Tint B,double Taper=0.)
    {
        // Развёрнутый к камере дым не должен заходить за стену.
        const double Span=std::abs(Side.X)+std::abs(Up.X);
        if (Span>Centre.X+16.)
        {
            const double Flatten=(Centre.X+16.)/Span;
            Side.X*=Flatten;
            Up.X*=Flatten;
        }
        const double Opacity=1.-Smooth(4000.,5200.,Range);
        A.Opacity*=Opacity;
        B.Opacity*=Opacity;
        Out.Sprites[N++]={Centre,Side,Up,Shape,Energy,A,B,Taper};
    };
    // Тёплое рассеяние со стороны комнаты остаётся в пределах рамы.
    // По city_9 стекло на 25 см позади точки маршрута, а край наличника
    // detail_9 на 14,2 см. Начало горения между ними с учётом DepthFade.
    Add({-16.,2.,-5.},{0.,61.,0.},{0.,0.,73.},Kind::Haze,Heat*.69,
        {1.,.29,.019,.87},{1.,.053,.004,.34});
    // Разные длины циклов. Вспышка плавно гаснет перед новым выбросом.
    for (int I=0;I<Jets;++I)
    {
        const double F=1.21+.17*std::sin(2.38*I);
        const double Angle=F*Seconds+I*.61803399;
        const double A=Angle-std::floor(Angle);
        const double Life=Smooth(0.,.13,A)*(1.-Smooth(.64,1.,A));
        const double Lean=std::sin(11.1*Seconds+I*2.46);
        const double Spread=std::cos(5.56*Seconds+.73*I);
        const double Y=2.+(I-4)*9.3+4.2*Lean;
        const double Z=-40.+A*(99.+15.*Spread);
        // Основание остаётся в проёме, потоки расширяются наружу и
        // отклоняются от стены, а не поворачиваются вслед за зрителем.
        const Point Centre{-14.+A*A*36.,Y,Z},Up{3.+10.*A,8.*Lean,31.+8.*Spread};
        Add(Centre,{0.,20.-5.*A,0.},Up*1.11,Kind::Haze,Heat*.61,
            {1.,.235,.012,.53*Life},{1.,.051,.004,.15*Life},.37);
        Add(Centre,{0.,11.+3.5*Spread,0.},Up,Kind::Line,Heat*(1.14-.6*A),
            {1.,.54,.057,.92*Life},{1.,.086,.004,.44*Life},.51);
    }
    for (int I=0;I<Puffs;++I)
    {
        const double A0=Seconds/(3.6+.4*std::sin(I*2.73))+I*.61803399;
        const double A=A0-std::floor(A0);
        const double Roll=Seconds*2.67+I*4.39;
        const double Wave=std::sin(Roll);
        const double Z=32.+A*(308.+36.*std::sin(3.71*I));
        const Point Centre{11.+93.*A+12.*Wave,23.*std::sin(I*4.3)+14.*Wave-62.*A*A,Z};
        const Point Towards=Eye-Centre;
        const double Depth=std::sqrt(Towards.Squared());
        const double Radius=36.+A*74.+9.*Wave;
        const double Life=Smooth(0.,.17,A)*(1.-Smooth(.59,1.,A))*Smooth(.18,1.,Depth/Radius);
        const Point View=Depth>.01 ? Towards*(1./Depth):Point{1.,0.,0.};
        const Point Tangent=Point{0.,0.,1.}.Cross(View);
        const Point Right=Tangent.Squared()>.0001 ? Tangent.Unit():Point{0.,1.,0.};
        const Point Vertical=View.Cross(Right);
        const double C=std::cos(Roll*.21),S=std::sin(Roll*.21);
        const double Glow=(1.-Smooth(.02,.47,A))*Light;
        // У основания виден отражённый огонь. Выше остаётся холодный серый дым.
        Add(Centre,(Right*C+Vertical*S)*Radius,(Vertical*C-Right*S)*(Radius*1.21),
            Kind::Haze,7.2+228.*Day,
            {.04+.63*Glow,.047+.16*Glow,.062+.038*Glow,.77*Life},
            {.059+.36*Glow,.065+.092*Glow,.08+.021*Glow,.65*Life});
    }
    for (int I=0;I<Embers;++I)
    {
        const double F=.64+.17*std::cos(2.91*I);
        const double A0=F*Seconds+I*.754877666;
        const double A=A0-std::floor(A0);
        const double Speed=173.+35.*std::sin(3.1*I);
        const double Y=29.*std::cos(I*2.12);
        const Point Centre{-7.+A*77.,Y*(1.+A)-28.*A*A,-3.+A*Speed-54.*A*A};
        const double Life=Smooth(0.,.09,A)*(1.-Smooth(.53,1.,A));
        const Point Up=Point{77.,Y-56.*A,Speed-108.*A}.Unit()*(2.+1.7*Life);
        const Point Edge=Up.Cross(Eye-Centre);
        const Point Side=Edge.Squared()>1.e-8 ? Edge.Unit():Point{0.,1.,0.};
        Add(Centre,Side*std::clamp(Range*.00085,.32,1.18),Up,Kind::Line,
            1020.+13200.*Day,{1.,.08,.005,.07*Life},{1.,.52,.065,.83*Life});
    }
    return Out;
}
}
