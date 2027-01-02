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
// Нулевой момент After — реплика на лице. С монтажной склейки
// показываем один билет в системе координат, общей для обеих кистей.
inline constexpr float PaperRelease=2.38f,PaperContact=2.70f;
struct PaperFrame
{
    Site At;
    double Tilt,Angle;
    Site Vector(Site P) const
    {
        const double A=Angle*std::numbers::pi/180.,B=Tilt*std::numbers::pi/180.;
        const double X=P.X*std::cos(B)-P.Z*std::sin(B);
        return {X*std::cos(A)-P.Y*std::sin(A),X*std::sin(A)+P.Y*std::cos(A),
                P.X*std::sin(B)+P.Z*std::cos(B)};
    }
    Site Point(Site P) const
    {
        const Site D=Vector(P);
        return {At.X+D.X,At.Y+D.Y,At.Z+D.Z};
    }
};
inline PaperFrame Pass(float T)
{
    using PosadkaFace::Ramp;
    const double Offer=Ramp(T,.74f,1.47f),TurnToBed=Ramp(T,1.48f,PaperRelease);
    const double Flight=std::clamp(double(T-PaperRelease)/(PaperContact-PaperRelease),0.,1.);
    const double Rock=1.-Ramp(T,2.618f,2.95f);
    // Утюг разворачивает локоть, давая Царёву забрать руку.
    // Корешок, если он цел, не отстаёт ни в полёте, ни на обивке.
    const double Swing=TurnToBed*(1.-Ramp(T,PaperRelease,PaperContact));
    const double Arc=std::sin(TurnToBed*std::numbers::pi);
    return {{27.+3.*Arc-1.8*TurnToBed+8.6*Swing,-15.+6.*Offer+38.*TurnToBed+10.*Flight,
             116.+2.*Offer-15.*TurnToBed-41.24*Flight*Flight+.018*Rock},
            -9.+7.*Offer-20.*Swing+7.6*TurnToBed+1.1*(Rock-1.),49.*Swing};
}
inline PaperFrame Slip(const Take& V)
{
    return Pass(V.Now==Phase::After ? float(V.T):3.f);
}
inline double Pitch(const Take& V,int I)
{
    if (I==Lever) return Exit::Door(Exit::Time(V)).Depress;
    if (I==Ticket || I==TearOff) return Slip(V).Tilt;
    if (I==Jacket) return Incline(V);
    if (I==Knuckle) return Incline(V)-20.-10.*Touch(V);
    return 0.;
}
inline double Turn(const Take& V,int I)
{
    if (I==Lever || I==DoorLeaf) return Exit::Door(Exit::Time(V)).Angle+(I==Lever ? 90.:0.);
    if (I==Ticket || I==TearOff) return Slip(V).Angle;
    return I==Jacket || I==Knuckle ? -90.:0.;
}
inline Site Place(const Take& V,int I)
{
    if (I==DoorLeaf) return Exit::Hinge;
    if (I==Lever) return Exit::Door(Exit::Time(V)).Axis();
    if (I==Jacket) return {51.,7.,74.};
    if (I==Knuckle) return Shoulder(V,34.,-14.,19.);
    if (I==Ticket || I==TearOff) return Slip(V).At;
    return {};
}
inline bool Visible(const Take& V,int I)
{
    if (I==Ticket || I==TearOff)
        return (I==Ticket || V.Caught) && (V.Now==Phase::Review || (V.Now==Phase::After && V.T+1.e-6>=1.));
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
