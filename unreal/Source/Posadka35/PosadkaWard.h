// №21 «Палата с видом». География в м UE, ось Y вдоль носилок.
// Поза, звук и подсказки используют одно время. Отсчёт только после подхода к ручке.
#pragma once
#include "PosadkaBeatDrive.h"

namespace PosadkaWard
{
using PosadkaRiver::Site;
inline constexpr Site PullOver{-266.537481,-772.827038,.012955};
struct Rescue
{
    double T=-1.,Distance=-1.,Ahead=0.,Right=0.,Heading=0.,Bearing=0.;
    double HandleM=-1.,Side=0.,Back=0.,ReplyAt=-1.,Pressure=0.;
    bool Ready=false,Parked=false,AtGrip=false,Ground=false;
    bool Knock=false,Braced=false,Caught=false;
    bool Open() const {return T>=0.;}
    bool Review() const {return T>=7.;}
    void Reset(){T=ReplyAt=-1.;Pressure=0.;Knock=Braced=Caught=false;}
    void Begin(){Reset();T=0.;}
    void Road(double X,double Y,double Fx,double Fy,double Z)
    {
        Distance=PullOver.Range(X,Y);
        Ahead=PullOver.Ahead(X,Y);
        Right=PullOver.Right(X,Y);
        Heading=std::remainder(std::atan2(Fy,Fx)-PullOver.Yaw,6.283185307179586);
        Bearing=(PullOver.Y-Y)*Fx-(PullOver.X-X)*Fy;
        Parked=std::abs(Ahead)<=1.10001 && std::abs(Right)<=.45001 && std::abs(Heading)<=.139627 &&
            std::hypot(Fx,Fy)>.94 && std::abs(Z+.253)<1.35;
    }
    void Foot(double X,double Y,double Yaw,bool Valid,bool Still)
    {
        Ground=Valid;
        Side=PosadkaBeat::Cot.Ahead(X,Y);
        Back=-PosadkaBeat::Cot.Right(X,Y);
        HandleM=std::hypot(Side,Back-1.65);
        AtGrip=Ground && Still && std::abs(Side)<=.30 && Back>=1.52 && Back<=1.9 &&
            (Open() || std::cos(Yaw-PullOver.Yaw)>.72);
    }
    static bool Between(double T0,double A,double Z){return T0>=A-1.e-6 && T0<Z-1.e-6;}
    bool CanKnock() const {return Between(T,1.43,2.40);}
    double LastGrip() const {return Knock ? 4.55:4.25;}
    bool CanGrab() const {return Between(T,3.45,LastGrip());}
    // Свежий ответ на сигнал даёт другу время перехватить раму.
    // Держать до 4,8 с. До этого момента нет окончательного исхода.
    bool Advance(double Dt,bool Press,bool Held)
    {
        if (!Open() || Review() || !(Dt>0.) || !std::isfinite(Dt)) return false;
        const bool Echo=CanKnock(),Grip=CanGrab();
        const double Before=T;
        T=std::min(7.,T+std::min(.1,Dt));
        if (T>=7.-1.e-6) T=7.;
        if (!Knock && Press && (Echo || CanKnock())) {Knock=true;ReplyAt=T;}
        const bool Decide=Before<4.8-1.e-6 && T>=4.8-1.e-6;
        if (Before<4.8-1.e-6)
        {
            if (Press && (Grip || CanGrab())) Braced=true;
            if (!Held && !Press) Braced=false;
            if (Decide) Caught=Braced;
        }
        const bool Squeeze=Braced && T<5.8;
        Pressure=std::clamp(Pressure+(T-Before)*(Squeeze ? 6.:-4.),0.,1.);
        return Decide;
    }
    static double Smooth(double X)
    {
        const double S=std::clamp(X,0.,1.);
        return S*S*(3.-2.*S);
    }
    double Travel() const
    {
        // Разгон, встреча с кромкой, откат. При промахе медбрат
        // сначала ловит раму, затем возвращает её на ход.
        const double First=73.*Smooth((T-2.28)/1.17)-6.*Smooth((T-3.45)/.32);
        if (T<5.) return First;
        return Caught ? First+158.*Smooth((T-5.)/1.96):
            First-11.*Smooth((T-5.)/.30)+169.*Smooth((T-5.30)/1.69);
    }
    double Pitch() const
    {
        const double U=T-3.45;
        const double Jolt=U<=0. ? 0.:std::sin(18.*U)*std::exp(-6.*U);
        return 1.15*Jolt+(!Caught && T>=5. ? .72*std::sin(14.*(T-5.))*std::exp(-5.*(T-5.)):0.);
    }
    PosadkaRiver::Visit::Camera Frame() const
    {
        if (T<1.81)
        {
            const double A=Smooth(T/1.10);
            return {-107.+10.*A,-93.+45.*A,144.-13.*A,-31.,-27.+30.*A,105.,48.};
        }
        if (T<3.45)
        {
            const double A=Smooth((T-1.81)/1.64);
            return {-65.+5.*A,-79.+7.*A,154.-6.*A,-3.,-69.,114.,43.};
        }
        if (T<5.8)
        {
            const double A=Smooth((T-3.45)/1.5);
            return {-115.-16.*A,-101.-17.*A,135.+10.*A,0.,-107.,109.,61.};
        }
        return {-139.,-51.+58.*Smooth((T-5.8)/1.2),147.,-2.,-91.,123.,69.};
    }
};
}
