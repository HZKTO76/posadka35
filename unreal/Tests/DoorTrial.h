// Два стенда ВАЗ-2114. Сначала срываем замок боковым ударом.
// Затем либо бьём кузов ещё раз, либо проезжаем рядом с короткой
// гранью столба, задевая только распахнутой дверью.
#pragma once
#include "../Source/Posadka35/PosadkaBodies.h"

namespace DoorTrial
{
using namespace PosadkaPanels;
using PosadkaDamage::Bodies;
constexpr double Tick=1./120.;
constexpr int Second=36;
enum class Trial { Control, Aperture, Post, Hinge };

struct Stand final : Scene
{
    Trial Test=Trial::Post;
    double Side=1.,Yaw=0.,Bank=0.;
    mutable int Rays=0,Hits=0;
    int Door() const { return Side>0. ? 8:9; }
    Frame At(int Step) const
    {
        const double Speed=Test==Trial::Post ? 24.:0.;
        const auto Path=Turn({0.,0.,Speed},-Yaw);
        const auto P=Path*((Step-Second)*Tick);
        Frame F{P.Z,-P.X,P.Y,Yaw,Path.Z,-Path.X};
        F.Bank.Spin({0,0,1},Bank);
        return F;
    }
    bool Trace(Vec From,Vec To,Plane& Hit) const override
    {
        ++Rays;
        if (Test!=Trial::Post) return false;
        const Vec A=Turn(From,Yaw),B=Turn(To,Yaw);
        constexpr double Depth=-.18;
        if (A.Z>=Depth || B.Z<Depth) return false;
        const Vec P=A+(B-A)*((Depth-A.Z)/(B.Z-A.Z));
        if (P.X*Side<1.24 || P.X*Side>1.54 || P.Y<.42 || P.Y>.72) return false;
        ++Hits;
        Hit={Turn(P,-Yaw),Turn({0.,0.,-1.},-Yaw)};
        return true;
    }
    void Advance(Bodies& Car,int Step) const
    {
        auto& Parts=Car.Panels();
        auto& Shell=Car.Shell();
        const auto Hit=[&](Vec P,double Speed,double Radius)
        {
            const Vec N{-Side,0.,0.};
            Shell.Hit(P,N,Speed,Radius);
            Parts.Hit(3,P,N,Speed,Radius);
        };
        if (Step==0) Hit({Side*.83,.57,.12},16.,.27);
        if (Step==Second && Test==Trial::Aperture) Hit({Side*.83,.57,.12},33.,.18);
        if (Step==Second && Test==Trial::Hinge) Hit({Side*.83,.58,.78},39.,.46);
        Shell.Step(Tick);
        Parts.Step(Tick,Shell,At(Step),this);
    }
};
}
