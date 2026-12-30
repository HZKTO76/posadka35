// «До отбоя» — «Сход с маршрута». Локальные координаты в метрах, угол в радианах.
#pragma once
#include <algorithm>
#include <cmath>
#include "PosadkaChapters.h"

namespace PosadkaRiver
{
enum class Cue;
enum class Beat { Street, Battery, Call, Bypass, Locker, Ramp, Review };
struct Site
{
    double X,Y,Yaw;
    double Range(double A,double B) const {return std::hypot(A-X,B-Y);}
    double Ahead(double A,double B) const {return (A-X)*std::cos(Yaw)+(B-Y)*std::sin(Yaw);}
    double Right(double A,double B) const {return (B-Y)*std::cos(Yaw)-(A-X)*std::sin(Yaw);}
};
inline constexpr Site Bus{-763.286148,-310.997805,-2.848263};
inline constexpr Site Parking{-976.656235,-369.215402,-2.894866};
inline constexpr Site Bank{-975.122465,-375.305225,1.817523};
inline constexpr Site Landing{-979.001333,-376.282149,1.817523};
inline bool Page(int N){return N>=15 && N<=17;}

struct Visit
{
    Beat Now=Beat::Street;
    double T=0.,BusM=-1.,EndM=-1.,FootM=-1.,Turn=0.;
    bool Ready=false,Stopped=false,OnFoot=false,NearDoor=false,AtRamp=false;
    bool Moving=false,Retry=false,WasDown=false;
    int Count=0,Pick=0;
    double FirstTap=-1.;
    bool Open() const {return Now!=Beat::Street;}
    void Road(double X,double Y,double ForwardX,double ForwardY)
    {
        const double A=Bus.Ahead(X,Y),R=Bus.Right(X,Y);
        BusM=std::hypot(A+10.,R);
        EndM=Parking.Range(X,Y);
        Stopped=A>=-15. && A<=-7. && std::abs(R)<=3.1 &&
            ForwardX*std::cos(Bus.Yaw)+ForwardY*std::sin(Bus.Yaw)>.60;
    }
    void Foot(double X,double Y,double Yaw,bool Standing,int N)
    {
        const Site& Goal=N==17 ? Landing:Bank;
        const double A=Goal.Ahead(X,Y),R=Goal.Right(X,Y);
        FootM=Goal.Range(X,Y);
        const double Delta=std::atan2(Goal.Y-Y,Goal.X-X)-Yaw;
        Turn=std::atan2(std::sin(Delta),std::cos(Delta));
        OnFoot=Standing && std::abs(Turn)<1.15;
        NearDoor=OnFoot && A>=1.04 && A<=2.15 && std::abs(R)<=.94;
        AtRamp=OnFoot && A>=.68 && A<=2.3 && std::abs(R)<=1.1;
    }
    void Start(Beat Next)
    {
        Now=Next; T=0.; Count=Pick=0; FirstTap=-1.;
        WasDown=Moving=Retry=false;
    }
    void Finish(int Outcome) {Pick=Outcome;Now=Beat::Review;}
    static bool Heard(const PosadkaChapters::Reading& B){return B.First(14) || B.Extra(14);}
    static double Notice(const PosadkaChapters::Reading& B)
    {
        return B.Extra(14) ? 1.8:B.First(14) ? 2.1:2.65;
    }
    static double Span(const PosadkaChapters::Reading& B)
    {
        return .65+(B.First(15) ? .42:B.Extra(15) ? .18:0.)+(B.Choice[16]==2 ? .25:0.);
    }
    static bool Inside(double Time,double Start,double End)
    {
        return Time>=Start-1.e-6 && Time<End-1.e-6;
    }
    // Телефон и ключи подсказали голос раньше. Время между двумя короткими
    // стуками то же при любом FPS. Ранний стук не переносится в окно.
    bool Knock(double At)
    {
        if (Count==2) return false;
        if (Count==1 && Inside(At-FirstTap,.16,.53)) {Count=2;return true;}
        FirstTap=At; Count=1;
        return false;
    }
    static double Ease(double X)
    {
        X=std::clamp(X,0.,1.);
        return X*X*(3.-2.*X);
    }
    double Door(int N) const
    {
        if (N==16 && Now==Beat::Locker) return Ease((T-.12)/.82);
        return N==17 || (N==16 && Now==Beat::Review) ? 1.:0.;
    }
    struct Camera
    {
        double X,Y,Z,A,B,C,Fov;
    };
    Camera Frame() const
    {
        if (Now==Beat::Locker)
        {
            const double In=Ease(T/3.95);
            // Подходим справа от петель. Проём остаётся виден при повороте дверцы.
            return {101.-8.*In,17.+5.*In,105.+3.*In,22.,-3.+3.*In,89.,68.};
        }
        // Снимаем вдоль оси трапа, оставляем проход в кадре.
        const double Dip=Tilt();
        return {114.,-158.,151.-Dip*.19,-79.,0.,83.-Dip*.8,66.};
    }
    double LiftBag() const
    {
        return Now==Beat::Locker ? Ease((T-3.68)/.62):0.;
    }
    double BagHeight() const
    {
        const double U=LiftBag();
        return 4.*Ease(U*4.)-25.*Ease((U-.82)/.18);
    }
    bool HasBag(int N) const
    {
        return N<16 || (N==16 && Now!=Beat::Review && T<4.3-1.e-6);
    }
    double Tilt() const
    {
        if (Now!=Beat::Ramp) return Now==Beat::Review && Pick==2 ? 22.:0.;
        return 22.*Ease((T-1.)/1.95)*(Moving ? 1.-Ease((T-FirstTap)/.63):1.);
    }
};
}
