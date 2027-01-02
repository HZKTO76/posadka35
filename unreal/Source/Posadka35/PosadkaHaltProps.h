// №79. Продольная ось тела от таза к изголовью. Сантиметры.
#pragma once
#include "PosadkaHaltDoor.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"
#include <array>
#include <numbers>

namespace PosadkaHalt
{
using Site=PosadkaFirst::Point;
enum Prop {Room,Cot,Ticket,Legs,Jacket,Knuckle,TearOff,DoorLeaf,Lever,Total};
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline double Pull(const Take& V)
{
    using PosadkaFace::Ramp;
    if (V.Now==Phase::Lift)
    {
        const float T=float(V.T);
        if (V.Caught) return Ramp(T,float(V.Hit),float(V.Hit)+1.25f);
        return .42*PosadkaFace::Beat(T,1.7f,2.08f,2.11f,2.48f)+Ramp(T,2.25f,3.55f);
    }
    return V.Now>Phase::Lift ? 1.:0.;
}
inline double Incline(const Take& V)
{
    const double Pulse=V.Now==Phase::Listen ? 1.-PosadkaFace::Ramp(float(V.T),1.48f,2.4f):V.Now>Phase::Listen ? 0.:1.;
    return 2.+16.*Pull(V)+Pulse*.37*std::sin(V.Clock*2.08);
}
inline Site Shoulder(const Take& V,double Along,double Side,double Up)
{
    const double A=Incline(V)*std::numbers::pi/180.,C=std::cos(A),S=std::sin(A);
    return {51.+Side,7.-C*Along+S*Up,74.+S*Along+C*Up};
}
inline double Touch(const Take& V)
{
    if (V.Now!=Phase::Listen || V.Pick!=3) return 0.;
    const auto Tap=[](float T){return PosadkaFace::Beat(T,-.13f,0.f,.036f,.183f);};
    return Tap(float(V.T-1.1))+Tap(float(V.T-1.47));
}
// Край касается обивки на первом шорохе. Затем согнутый билет
// докачивается на складке. Целый корешок движется в той же системе.
inline constexpr float PaperContact=.30f;
inline double PaperRock(const Take& V)
{
    return V.Now==Phase::After ? 1.-PosadkaFace::Ramp(float(V.T),.218f,.55f):0.;
}
inline double Pitch(const Take& V,int I)
{
    if (I==Lever) return Exit::Door(Exit::Time(V)).Depress;
    if (I==Ticket || I==TearOff) return 4.5+1.1*PaperRock(V);
    if (I==Jacket) return Incline(V);
    if (I==Knuckle) return Incline(V)-20.-10.*Touch(V);
    return 0.;
}
inline double Turn(const Take& V,int I)
{
    if (I==Lever || I==DoorLeaf) return Exit::Door(Exit::Time(V)).Angle+(I==Lever ? 90.:0.);
    return I==Jacket || I==Knuckle ? -90.:0.;
}
inline Site Place(const Take& V,int I)
{
    if (I==DoorLeaf) return Exit::Hinge;
    if (I==Lever) return Exit::Door(Exit::Time(V)).Axis();
    if (I==Jacket) return {51.,7.,74.};
    if (I==Knuckle) return Shoulder(V,34.,-14.,19.);
    if (I==Ticket || I==TearOff)
    {
        const double K=V.Now==Phase::After ? std::clamp((V.T-.16)/(PaperContact-.16),0.,1.):1.;
        // Высота и наклон соответствуют скату матраса у ног Антона.
        const double Air=1.-K*K;
        return {25.2-.63*Air,39.+.45*Air,61.76+2.43*Air+.018*PaperRock(V)};
    }
    return {};
}
inline bool Visible(const Take& V,int I)
{
    if (I==TearOff) return V.Caught && V.Now>=Phase::After;
    if (I==Ticket) return V.Now>=Phase::After;
    return I>=0 && I<Total;
}
template<class Lamp> inline constexpr auto Lights()
{
    return std::array<Lamp,8>{{
        {{-119.,17.,176.},.28f,.56f,1.f,416.f,398.f,false},
        {{92.,116.,209.},1.f,.56f,.26f,396.f,350.f,false},
        {{94.,-62.,185.},.86f,.73f,.59f,91.f,311.f,false},
        {{-35.,201.,179.},1.f,.42f,.16f,137.f,229.f,false},
        {{-109.,-168.,48.},1.f,.26f,.08f,95.f,132.f,false},
        {{-98.,-119.,149.},.18f,.39f,1.f,268.f,353.f,false},
        {{19.,41.,86.},1.f,.82f,.63f,6.f,45.f,false},
        {{268.,-5.,126.},.66f,.83f,1.f,29.f,87.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    // Скользящий свет проходящего состава на латуни. Следующий
    // отблеск у окна приходит уже после склейки на ладонь.
    if (I==7) return V.Now==Phase::Source && V.Pick==1 ?
        PosadkaFace::Beat(float(V.T),7.48f,7.98f,8.30f,8.76f):0.f;
    if (I==6) return V.Now==Phase::After ? .82f:.08f;
    if (I==4) return .78f+.06f*float(std::sin(9.2*V.Clock));
    if (I==5) return V.Now==Phase::Listen ? .1f+.7f*PosadkaFace::Beat(float(V.T),.1f,.8f,1.03f,2.5f):.1f;
    return 1.f;
}
}
