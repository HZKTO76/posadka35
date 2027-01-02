// №5 «Минус один». Передняя правая дверь ВАЗ-2106. Метры, секунды и радианы.
#pragma once
#include "PosadkaFreight.h"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace PosadkaDitch
{
struct Site
{
    double X,Y,Yaw;
    double DoorX() const { return X+.25*std::cos(Yaw)-1.38*std::sin(Yaw); }
    double DoorY() const { return Y+.25*std::sin(Yaw)+1.38*std::cos(Yaw); }
    // Небольшой шаг к ручке. Свободное место проверяет капсула Walker.
    double StepFraction(double Gap,double Dt) const
    {
        return Gap>1.e-4 && Dt>0. ? std::min(1.,1.18*std::min(.05,Dt)/Gap):0.;
    }
};
inline Site NearClub(bool Main)
{
    return Main ? Site{41.,-691.,-1.87}:Site{41.,-746.,-2.06};
}
struct Listener
{
    double M=1.e6,Pan=0.,Door=1.e6;
    bool Standing=false,Ready=false,MoveCar=false,StepBack=false;
    void Locate(Site Car,double X,double Y,double Yaw)
    {
        const double DX=Car.X-X,DY=Car.Y-Y;
        M=std::hypot(DX,DY);
        Pan=(DY*std::cos(Yaw)-DX*std::sin(Yaw))/std::max(1.,M);
        Door=std::hypot(X-Car.DoorX(),Y-Car.DoorY());
    }
    double Gain() const
    {
        if (!(Ready && M>=0. && M<125.)) return 0.;
        const auto G=std::min(1.,(125.-M)/45.);
        return G*G*(3.-2.*G)/(1.+.019*M);
    }
    bool AtDoor() const {return Ready && Standing && Door<=.80;}
};

// Поддерживаем непрерывную фазу при движении пешехода. Плавная панорама
// относительно камеры, на 10-мс блоках, чтобы не щёлкать при развороте.
struct Radio
{
    static constexpr int Block=480;
    std::vector<int16_t> Samples;
    size_t Index=0;
    double L=0.,R=0.;
    void Mix(const Listener& Ear,int16_t* Data)
    {
        const auto P=.85*std::clamp(Ear.Pan,-1.,1.);
        const auto Left=Ear.Gain()*std::sqrt(1.-P),Right=Ear.Gain()*std::sqrt(1.+P);
        for (int I=0;I<Block;++I)
        {
            L+=(Left-L)/(Block-I);
            R+=(Right-R)/(Block-I);
            if (Index+1>=Samples.size()) Index=0;
            const double Mid=Samples.size()>1 ? (Samples[Index]+Samples[Index+1])*.5:0.;
            Data[2*I]=int16_t(std::clamp(Mid*L,-32767.,32767.));
            Data[2*I+1]=int16_t(std::clamp(Mid*R,-32767.,32767.));
            Index+=2;
        }
    }
};

struct Search
{
    Listener Ear;
    bool Called=false,Freed=false,Pull=false,Released=false,Hit=false,Retry=false;
    double T=0.;
    // Only the interrupted shot needs these clocks. Never persisted.
    float CancelledAt=0.f,ReturnAge=0.f;
    bool Window() const {return T+1.e-6>=1.8 && T+1.e-6<2.55;}
    void Cancel()
    {
        if (Pull && Hit)
        {
            CancelledAt=float(T);
            ReturnAge=0.f;
        }
        Pull=Released=Retry=Hit=false;
        T=0.;
    }
    bool CanCall(const PosadkaChapters::Reading& B) const
    {
        return B.Page==5 && B.Extra(4) && !Pull && !Called && !Freed && Ear.Ready && Ear.M<=75.;
    }
    bool Step(double Dt,bool Held)
    {
        if (!Pull || !(Dt>0.) || !std::isfinite(Dt)) return false;
        const bool Lit=Window();
        T=std::min(4.,T+std::min(.1,Dt));
        if (!Held && !Released)
        {
            Released=true;
            Hit=Lit || Window();
        }
        if (T+1.e-6<4.) return false;
        Pull=false;
        Freed=Hit;
        Retry=!Hit;
        return true;
    }
    std::string Save(const PosadkaChapters::Reading& B,const PosadkaFreight::Trip& F,const PosadkaCafe::Trip& Cafe) const
    {
        if (B.Page!=5 || !(Called || Freed)) return F.Save(B,Cafe);
        return std::string("D1/")+char('0'+int(Called)+2*int(Freed))+"/"+B.Encode();
    }
    bool Load(std::string_view S,PosadkaChapters::Reading& B,PosadkaFreight::Trip& F,PosadkaCafe::Trip& Cafe)
    {
        if (!S.starts_with("D1/"))
        {
            if (!F.Load(S,B,Cafe)) return false;
            *this={};
            return true;
        }
        PosadkaChapters::Reading Test;
        if (S.size()<5 || S[4]!='/' || S[3]<'1' || S[3]>'3' || !Test.Decode(S.substr(5)) ||
            Test.Page!=5 || (S[3]!='2' && !Test.Extra(4))) return false;
        *this={}; F={}; Cafe={}; B=Test;
        Called=S[3]!='2'; Freed=S[3]!='1';
        return true;
    }
};
}
