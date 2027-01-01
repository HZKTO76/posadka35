// №92. Локальная прямая, сантиметры и градусы UE. Ноль времени — касание
// правым углом переднего бампера ДПС левого борта фургона.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace PosadkaClash::Drive
{
struct Vehicle
{
    double X=0.,Y=0.,Z=0.,Yaw=0.,Pitch=0.,Roll=0.,Spin=0.,Steer=0.;
};
inline constexpr double Begin=-5.25,ImpactX=-30.,ImpactY=-95.;
inline constexpr double VanStop=2.08,PatrolStop=1.96;
namespace Detail
{
inline constexpr double Rad=std::numbers::pi/180.,Pulse=.09;
inline double Smooth(double T,double D)
{
    const double U=std::clamp(T/D,0.,1.);
    return U*U*(3.-2.*U);
}
// Интеграл Smooth. При постоянной скорости после перехода — прямая.
inline double Area(double T,double D)
{
    if (T>=D) return T-.5*D;
    const double U=std::max(T/D,0.);
    return D*U*U*U*(1.-U*.5);
}
struct Axis {double S,V;};
// Трапеция замедления: сначала выбирается ход педали, затем постоянное
// торможение и разгрузка подвески. Оба конца с нулевым ускорением.
inline Axis Brake(double T,double Start,double End,double Ramp)
{
    const auto Primitive=[Ramp](double U) -> Axis
    {
        if (U<=0.) return {};
        if (U<Ramp) return {U*U*U/(6.*Ramp),U*U/(2.*Ramp)};
        return {.5*U*(U-Ramp)+Ramp*Ramp/6.,U-.5*Ramp};
    };
    const double D=End-Start-Ramp;
    const auto A=Primitive(T-Start),B=Primitive(T-Start-D);
    return {(A.S-B.S)/D,(A.V-B.V)/D};
}
struct Motion
{
    Vehicle Body;
    double VX,VY;
};
inline Motion Truck(double T)
{
    T=std::min(T,VanStop);
    Vehicle V;
    const auto B=Brake(T,.165,VanStop,.245);
    // Импульс, растянутый на 90 мс, и догоняющий боковой увод шин.
    V.X=950.*T+36.*Area(T,Pulse)-986.*B.S;
    V.Y=135.+120.*(Area(T,Pulse)-Area(T-.12,.78));
    V.Yaw=3.2*Smooth(T,.41)-4.4*Smooth(T-.41,1.13)+1.2*Smooth(T-1.54,.54);
    V.Steer=4.*Smooth(T,.20)-8.*Smooth(T-.20,.41)+5.*Smooth(T-.61,.65)-Smooth(T-1.26,.57);
    // Кузов оседает на правых рессорах, затем дважды проходит нейтраль.
    V.Roll=3.65*Smooth(T,.22)-5.65*Smooth(T-.22,.34)+2.85*Smooth(T-.56,.35)
           -1.13*Smooth(T-.91,.38)+.28*Smooth(T-1.29,.40);
    V.Pitch=.40*Smooth(T,.11)-1.9*Smooth(T-.11,.35)+1.5*Smooth(T-1.68,.40);
    V.Z=-1.05*Smooth(T,.23)+1.4*Smooth(T-.23,.30)-.35*Smooth(T-.53,.37);
    return {V,950.+36.*Smooth(T,Pulse)-986.*B.V,120.*(Smooth(T,Pulse)-Smooth(T-.12,.78))};
}

inline Motion Sedan(double T)
{
    // Опорная вершина взята из dps.p35, а не из прямоугольника зеркал.
    const double C=std::cos(16.*Rad),S=std::sin(16.*Rad);
    const double X=ImpactX-195.38647*C+84.805954*S;
    const double Y=135.+ImpactY-195.38647*S-84.805954*C;
    const double Side=1160.*S/C;
    Vehicle V;
    if (T<0.)
    {
        // Разгон завершается до перестроения. До удара передок направлен
        // по касательной к дуге, поворот колёс определяется кривизной.
        V.X=X+905.*T+255.*(Area(T+3.8,2.5)-2.55);
        V.Y=Y+Side*(Area(T+.82,.82)-.41);
        const double VX=905.+255.*Smooth(T+3.8,2.5),VY=Side*Smooth(T+.82,.82);
        const double U=std::clamp((T+.82)/.82,0.,1.);
        const double AY=Side*6.*U*(1.-U)/.82;
        V.Yaw=std::atan2(VY,VX)/Rad;
        V.Steer=std::atan2(249.*VX*AY,std::pow(VX*VX+VY*VY,1.5))/Rad;
        V.Roll=-2.4*std::pow(4.*U*(1.-U),2);
        V.Pitch=.48*(Smooth(T+3.8,1.25)-Smooth(T+2.55,1.25));
        return {V,VX,VY};
    }
    T=std::min(T,PatrolStop);
    const auto B=Brake(T,.05,PatrolStop,.36);
    // Одна пара противоположных импульсов для масс в отношении 221:120.
    // Ниже точки удара колёса ещё катятся вправо, а нос уже отброшен влево.
    V.X=X+1160.*T-66.3*Area(T,Pulse)-1093.7*B.S;
    V.Y=Y+Side*T-221.*Area(T,Pulse)-(Side-221.+169.)*Area(T-.06,.64)+169.*Area(T-.70,.82);
    V.Yaw=16.-52.5*(Area(T,Pulse)-Area(T-.17,.74))+8.*Smooth(T-.84,.96);
    V.Steer=-6.*Smooth(T,.22)+13.*Smooth(T-.22,.61)-7.*Smooth(T-.83,.86);
    V.Roll=-1.6*Smooth(T,.13)+3.4*Smooth(T-.13,.35)-2.38*Smooth(T-.48,.43)+.58*Smooth(T-.91,.57);
    V.Pitch=-1.9*Smooth(T,.27)+.69*Smooth(T-.27,.40)+1.21*Smooth(T-1.60,.36);
    V.Z=-.9*Smooth(T,.15)+1.24*Smooth(T-.15,.22)-.34*Smooth(T-.37,.31);
    return {V,1160.-66.3*Smooth(T,Pulse)-1093.7*B.V,
        Side-221.*Smooth(T,Pulse)-(Side-221.+169.)*Smooth(T-.06,.64)+169.*Smooth(T-.70,.82)};
}

// Вращение колеса вокруг Y с учётом угла увода. Не накапливаем состояние
// между кадрами: на перемотке и при смене частоты получаем тот же угол.
template<Motion (*Path)(double)> inline Vehicle Sample(double Age,double Stop,double Radius)
{
    constexpr double Hz=40.;
    constexpr auto Speed=[](double T)
    {
        const auto Q=Path(T);
        const double A=Q.Body.Yaw*Rad;
        return Q.VX*std::cos(A)+Q.VY*std::sin(A);
    };
    constexpr auto Arc=[Speed](double A,double B)
    {
        return (B-A)/6.*(Speed(A)+4.*Speed(.5*(A+B))+Speed(B));
    };
    static const auto Distance=[Arc]()
    {
        std::array<double,296> D{};
        for (int I=1;I<int(D.size());++I) D[I]=D[I-1]+Arc(Begin+(I-1)/Hz,Begin+I/Hz);
        return D;
    }();
    const double T=std::clamp(Age,Begin,Stop);
    const int I=int((T-Begin)*Hz);
    auto V=Path(T).Body;
    V.Spin=-(Distance[I]+Arc(Begin+I/Hz,T))/(Radius*Rad);
    return V;
}
}
inline Vehicle Van(double Age){return Detail::Sample<Detail::Truck>(Age,VanStop,37.);}
inline Vehicle Patrol(double Age){return Detail::Sample<Detail::Sedan>(Age,PatrolStop,28.08);}
}
