// №75. Начало отсчёта — центр круга при выпуске, X в сторону крыла.
// Аварийный настил выше по течению. Уцелевший понтон сбоку ниже него.
#pragma once
#include "PosadkaPierRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"
#include <array>
#include <cmath>

namespace PosadkaPier
{
using Site=PosadkaFirst::Point;
enum Prop { Landing,BankSide,Skyline,PlaneWing,OldDock,
            BoatHull,Water,Buoy,TowLoop,Phone,Foam,
            Cord0,Cord1,Cord2,Cord3,Cord4,Cord5,Cord6,Cord7,CordEnd,Total };

inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline double Span(const Take& V){return 100.*PosadkaLifebuoy::Cast::Target(V.Mechanic);}
inline bool Aboard(const Take& V){return V.Now==Phase::After || V.Now==Phase::Review;}
inline bool Helping(const Take& V){return V.Now==Phase::Pull && V.Part()==2;}
inline double Heave(const Take& V){return Helping(V) ? PosadkaFace::Ramp(LocalTime(V),.81f,2.41f):0.;}
inline double Wave(const Take& V){return 1.03*std::sin(2.7*V.Clock)+.52*std::cos(1.52*V.Clock);}
inline double Along(const Take& V)
{
    if (Aboard(V)) return 1.;
    if (V.Now!=Phase::Pull) return 0.;
    return PosadkaFace::Ramp(float(V.T),V.Pick==2 ? 1.18f:.91f,5.2f);
}
inline Site Hull(const Take& V)
{
    const double D=Along(V);
    return {14.+D*(Span(V)-14.),126.-25.*D,Wave(V)-1.86*Heave(V)};
}
inline Site Swimmer(const Take& V)
{
    const double A=Heave(V),B=V.Now==Phase::Pull ? PosadkaFace::Ramp(float(V.T),3.31f,5.89f):0.;
    return {Span(V),-65.+50.*B+10.*A,-129.+6.*B+58.*A+Wave(V)};
}
inline Site HandOff(const Take& V)
{
    const double K=Heave(V);
    return {Span(V)-25.-3.*K,20.+6.*K,59.+29.*K+Wave(V)};
}
inline Site RescuePad(const Take& V,bool Friend)
{
    const auto H=HandOff(V);
    return Friend ? Site{H.X-1.8,H.Y+2.7,H.Z-.5}:Site{H.X+2.,H.Y-3.,H.Z+3.};
}
inline Site RingCentre(const Take& V)
{
    if (V.Now==Phase::Pull)
    {
        const double D=PosadkaFace::Ramp(float(V.T),.05f,3.21f);
        return {Span(V)-23.-132.*D,-7.-48.*D,Wave(V)};
    }
    // Зацепив петлю, Утюг подтягивает круг левой рукой. Подбираем слабину
    // только после приводнения, в воздухе сохраняем дальность игрока.
    const double K=V.Now==Phase::Grip ? PosadkaFace::Ramp(float(V.T),0.f,.89f):V.Now==Phase::Boat ? 1.:0.;
    return {100.*V.Ring.Travel()*(1.-K)+(Span(V)-23.)*K,-7.*K,
            V.Ring.Elevation()*100.+Wave(V)*K};
}
inline Site CordStart(){return {-22.,-33.,111.};}
inline Site CordDelta(const Take& V)
{
    const auto R=RingCentre(V),H=CordStart();
    return {R.X-21.-H.X,R.Y-21.-H.Y,R.Z+1.-H.Z};
}
// Линь выбирается через ладонь. Бинарные длины секций без масштабирования
// сетки. Последняя секция заходит в узел максимум на 3,75 см.
inline double Section(int I){return 3.75*(1<<std::max(0,int(Cord7)-I));}
struct Line {Site P;double Yaw,Angle;bool Show;};
inline Line Thread(const Take& V,int I)
{
    constexpr double Deg=57.29577951308232;
    const auto Q=CordDelta(V),H=CordStart();
    const double D=std::hypot(Q.X,Q.Y,Q.Z);
    const double Start=D-std::fmod(D,2.*Section(I));
    const double T=(I==CordEnd ? D-Section(I):Start)/D;
    const bool Active=V.Hurt && V.Now<=Phase::Boat;
    return {{H.X+T*Q.X,H.Y+T*Q.Y,H.Z+T*Q.Z},Deg*std::atan2(Q.Y,Q.X),
        Deg*std::atan2(Q.Z,std::hypot(Q.X,Q.Y)),Active && (I==CordEnd || D>=Start+Section(I))};
}
inline Site Place(const Take& V,int I)
{
    if (I>=Cord0 && I<Total) return Thread(V,I).P;
    const auto B=Hull(V);
    switch (I)
    {
    case PlaneWing:return {Span(V)+87.,-43.,-1.8+.66*Wave(V)};
    case OldDock:return {Span(V)-2380.,0.,0.};
    case BoatHull:return B;
    case TowLoop:return {B.X-61.,B.Y-58.,B.Z+42.};
    case Water:return {17.*std::sin(.57*V.Clock),0.,0.};
    case Buoy:return RingCentre(V);
    case Phone:return {B.X-49.,B.Y-5.,B.Z+93.};
    case Foam:
    {
        const double T=V.Now==Phase::Grip ? V.T:V.Ring.Elapsed;
        return {100.*V.Ring.RangeM,0.,-7.+119.*T-290.*T*T};
    }
    default:return {};
    }
}
inline double Pitch(const Take& V,int I)
{
    if (I>=Cord0 && I<Total) return Thread(V,I).Angle;
    if (I==Phone) return -16.;
    return I==PlaneWing ? -2.4:0.;
}
inline double Turn(const Take& V,int I)
{
    if (I>=Cord0 && I<Total) return Thread(V,I).Yaw;
    return I==Phone ? -13.:0.;
}
inline bool Visible(const Take& V,int I)
{
    if (I>=Cord0 && I<Total) return Thread(V,I).Show;
    if (I==Buoy) return V.Hurt && !Aboard(V);
    if (I==Phone) return Aboard(V) && V.Mechanic;
    if (I==TowLoop) return V.Rope && (!V.Pick || V.Pick==2);
    if (I==Foam) return V.Hurt && ((V.Now==Phase::Cast && V.Ring.Now==PosadkaLifebuoy::Phase::Haul &&
        V.Ring.Elapsed<.43) || (V.Now==Phase::Grip && V.T<.43));
    return I>=0 && I<Total;
}

template<class Lamp> inline constexpr auto Lights()
{
    return std::array<Lamp,8>{{
        {{112.,78.,287.},1.f,.59f,.32f,2850.f,634.f,false},
        {{495.,-216.,358.},.54f,.74f,1.f,2410.f,839.f,false},
        {{-148.,-142.,195.},.38f,.66f,1.f,1450.f,462.f,false},
        {{450.,171.,144.},1.f,.54f,.31f,1280.f,468.f,false},
        {{778.,43.,233.},.61f,.83f,1.f,1130.f,579.f,false},
        {{336.,34.,318.},.53f,.79f,1.f,1120.f,786.f,false},
        {{1991.,-212.,390.},.74f,.81f,1.f,19000.f,6700.f,false},
        {{586.,-104.,96.},.34f,.88f,1.f,85.f,219.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    if (I==7) return float(.65+.24*std::sin(4.1*V.Clock)+.11*std::cos(2.8*V.Clock));
    return I==3 && !V.Mechanic ? .68f:1.f;
}
}
