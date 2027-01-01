// Рокко. Последовательность опоры на шагу, двухзвенная кинематика и реакция на команды.
// Сантиметры от земли, +X к носу, +Y вправо. Углы соответствуют FRotator UE.
#pragma once
#include "PosadkaFirstCamera.h"
#include <numbers>

namespace PosadkaRocco::Dog
{
enum Part
{
    Body,Neck,Head,Jaw,EarL,EarR,Tail,Plume,
    ArmL,ForeL,HandL,ArmR,ForeR,HandR,ThighL,ShinL,HockL,FootL,ThighR,ShinR,HockR,FootR,Count
};

struct Transform
{
    PosadkaFirst::Point At;
    double Yaw,Pitch;
};

namespace Motion
{
using PosadkaFirst::Point;
inline constexpr double Degree=std::numbers::pi/180.;
inline constexpr Point Joint[Count]={
    {},{22.,0.,51.},{37.,0.,65.5},{43.,0.,64.},{39.,-5.,73.},{39.,5.,73.},
    {-28.,0.,48.},{-39.,0.,28.},
    {25.5,-7.6,47.},{16.8,-7.6,29.},{21.6,-7.6,5.},
    {25.5,7.6,47.},{16.8,7.6,29.},{21.6,7.6,5.},
    {-22.,-7.4,47.},{-11.,-7.4,30.},{-31.,-7.4,15.},{-29.,-7.4,5.},
    {-22.,7.4,47.},{-11.,7.4,30.},{-31.,7.4,15.},{-29.,7.4,5.}
};

inline Point Attach(Transform T,Point Parent,Point Child)
{
    const double X=Child.X-Parent.X,Y=Child.Y-Parent.Y,Z=Child.Z-Parent.Z;
    const double A=Degree*T.Yaw,B=Degree*T.Pitch,D=X*std::cos(B)-Z*std::sin(B);
    return {T.At.X+D*std::cos(A)-Y*std::sin(A),T.At.Y+D*std::sin(A)+Y*std::cos(A),
            T.At.Z+X*std::sin(B)+Z*std::cos(B)};
}

inline Transform Leg(int I,Point Shift,double Phase,double Walk,double Fear)
{
    const bool Rear=I>=ThighL;
    const int Root=Rear ? (I>=ThighR ? ThighR:ThighL):(I>=ArmR ? ArmR:ArmL);
    const int Pad=Root+(Rear ? 3:2);
    const double Side=Joint[Root].Y>0. ? 1.:-1.;
    // За полцикла опорная лапа проходит относительно корпуса ровно 26 см.
    // Сглаживаем возврат, сохраняя скорость в обеих точках смены опоры.
    const double Cycle=Phase+(Side>0. ? .5:0.)+(Rear ? .25:0.);
    const double T=Cycle-std::floor(Cycle),U=std::max(2.*T-1.,0.);
    const double Step=Walk*(13.-52.*T+52.*U*U*(3.-2.*U));
    const double Swing=Walk*16.*U*U*(1.-U)*(1.-U);
    Point Paw=Joint[Pad];
    Paw.X+=Step+(1.-Walk)*Side*(Rear ? 2.4:-1.1);
    Paw.Z+=(Rear ? 6.3:5.5)*Swing;
    if (I==Pad) return {Paw,Side*(Rear ? 4.:2.),-9.*Swing*(1.-U)};
    Point End=Paw;
    if (Rear)
    {
        // Плюсна поворачивается вокруг пятки и сохраняет длину при переносе лапы.
        const double Angle=1.54*Step-17.*Swing+12.*Fear;
        End=Attach({Paw,0.,Angle},Joint[Pad],Joint[Pad-1]);
        if (I==Pad-1) return {End,0.,Angle};
    }
    const Point A=Joint[Root],B=Joint[Root+1],C=Joint[Root+2];
    // Лопатка скользит вдоль грудной клетки, пока кисть выносится вперёд.
    const Point Base{A.X+Shift.X+(Rear ? 0.:.295*Step),A.Y,A.Z+Shift.Z};
    const double X=End.X-Base.X,Z=End.Z-Base.Z,D=std::hypot(X,Z);
    const double L=std::hypot(B.X-A.X,B.Z-A.Z),R=std::hypot(C.X-B.X,C.Z-B.Z);
    const double Along=(L*L+D*D-R*R)/(2.*D);
    const double Out=(Rear ? 1.:-1.)*std::sqrt(std::max(0.,L*L-Along*Along));
    const Point Knee{Base.X+(X*Along-Z*Out)/D,A.Y,Base.Z+(Z*Along+X*Out)/D};
    const auto Bone=[](Point From,Point To,Point Start,Point Finish)
    {
        const double Turn=std::atan2(To.Z-From.Z,To.X-From.X)-
                          std::atan2(Finish.Z-Start.Z,Finish.X-Start.X);
        return Transform{From,0.,Turn/Degree};
    };
    return I==Root ? Bone(Base,Knee,A,B):Bone(Knee,End,B,C);
}
}

// Clock в секундах, Distance в см. Walk, Fear и Listen плавно меняются от 0 до 1.
// Возврат к нейтрали сохраняет дыхание, движение ушей и мягкое виляние хвоста.
inline Transform Pose(int I,double Clock,double Distance,double Walk,double Fear,double Listen,double Look=0.)
{
    using namespace Motion;
    if (I<0 || I>=Count) return {};
    Walk=std::clamp(Walk,0.,1.);
    Fear=std::clamp(Fear,0.,1.);
    Listen=std::clamp(Listen,0.,1.)*(1.-Fear);
    const double Phase=Distance/52.,Beat=Phase*std::numbers::pi*2.;
    const double Breath=std::sin(2.37*Clock),Weight=Walk*std::cos(2.*Beat);
    const Point Shift{-3.6*Fear,0.,.18*Breath-.72*Walk-.55*Weight-5.1*Fear};
    if (I>=ArmL) return Leg(I,Shift,Phase,Walk,Fear);
    const Transform Chest{Shift,0.,0.};
    if (I==Body) return Chest;
    if (I==Tail || I==Plume)
    {
        const double Wag=(1.-Fear)*(1.-.66*Listen);
        const Transform Root{Attach(Chest,{},Joint[Tail]),
            Wag*(12.*std::sin(4.8*Clock)+5.*Walk*std::sin(Beat)),39.*Fear-8.*Listen-6.*Walk+1.4*Breath};
        if (I==Tail) return Root;
        return {Attach(Root,Joint[Tail],Joint[Plume]),
            Root.Yaw+12.*Wag*std::sin(4.8*Clock-1.),Root.Pitch+57.*Fear+4.*std::sin(4.8*Clock-.6)};
    }
    const double Turn=std::clamp(Look,-38.,38.)+1.8*std::sin(1.48*Clock);
    const Transform Ruff{Attach(Chest,{},Joint[Neck]),Turn*.29,5.*Listen-24.*Fear+Breath-.8*Weight};
    if (I==Neck) return Ruff;
    const Transform Skull{Attach(Ruff,Joint[Neck],Joint[Head]),Turn,
        8.*Listen-15.*Fear+1.3*std::sin(2.37*Clock-.48)+1.6*Weight};
    if (I==Head) return Skull;
    const auto Pivot=Attach(Skull,Joint[Head],Joint[I]);
    if (I==Jaw)
    {
        const double Pant=(1.-Fear)*(1.-Listen)*(.5+.5*std::sin(11.*Clock));
        return {Pivot,Turn,Skull.Pitch-1.-(1.-Fear)*(1.-Listen)*5.-3.5*Pant};
    }
    const double S=I==EarL ? -1.:1.;
    return {Pivot,Turn+S*(12.-10.*Listen-29.*Fear+5.*std::sin(Clock*3.54+S)),
            Skull.Pitch+65.*Fear-8.*Listen+3.*std::sin(Clock*2.81+S)};
}
}
