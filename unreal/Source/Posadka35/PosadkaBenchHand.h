// Одинаковая длина плеча, предплечья и фаланг за обоими столами.
#pragma once
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"

namespace PosadkaBenchHand
{
using namespace PosadkaReunion::Gesture;
// Пясть наклонена к ползунку, большой палец приподнят над панелью.
// Локальная ось X зеркальна для правой и левой руки. Нижняя точка
// среднего пальца взята с двух сеток, длины фаланг остаются исходными.
inline Axes Grip(float S)
{
    const float A=.29f,R=-.2f,Y=.39f;
    const Vec Side{-std::sin(R),0,-std::cos(R)};
    const Vec Up{std::cos(A)*std::cos(R),std::sin(A),-std::cos(A)*std::sin(R)};
    const Vec Front=Cross(Side,Up);
    const Vec X=Side*std::cos(Y)+Front*std::sin(Y),Z=Front*std::cos(Y)+Side*(-std::sin(Y));
    return {{X.X,S*Up.X,S*Z.X},{S*X.Y,Up.Y,Z.Y},{S*X.Z,Up.Z,Z.Z}};
}

inline void Hand(bool Friend,float* B,float Pressed,Vec Target,float T,float Speak,float Withdraw)
{
    const float S=Friend ? 1.f:-1.f;
    const int I=Friend ? 5:9;
    const Vec Shoulder{S*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const Vec Base=Get(B,2).Point(Shoulder);
    const auto Pad=Grip(S);
    const Vec Tip=Friend ? Vec{-.0408f,-.20363f,.0045f}:Vec{.04092f,-.20325f,.0045f};
    const Vec Contact=Target+Pad.X*(-Tip.X)+Pad.Y*(-Tip.Y)+Pad.Z*(-Tip.Z);
    const float Accent=PosadkaFace::Beat(T,.48f,.83f,.92f,1.27f)*Speak;
    const float Arc=4.f*Pressed*(1.f-Pressed);
    const Vec Rest{S*(.213f-.067f*Speak),1.166f+.116f*Speak-.041f*Accent,
        .242f+.053f*Speak-.099f*Withdraw};
    const Vec Goal=Rest*(1.f-Pressed)+Contact*Pressed+Vec{0,.022f*Arc,0};
    const auto Resting=Axes::Aim({S*(.47f-.75f*Withdraw),.18f+.46f*Speak,.92f-.31f*Speak},
        {1.f,S*(.54f-.97f*Speak),0.f});
    const auto Palm=Pad.BlendFrom(Resting,Pressed);
    const Vec To=Goal+Base*(-1),Axis=To.Unit(),Pole{S*.62f,-1.f,-.59f};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float D=std::clamp(std::sqrt(To.Size2()),.0351f,.5449f);
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*D+Upper*(-1),Hinge=Cross(Lower,Upper).Unit();
    const auto Arm=Axes::Aim(Upper,Hinge).Put(B,I,Shoulder,Base);
    const auto Fore=Axes::Aim(Lower,Hinge*.48f+Palm.X*.52f).Put(B,I+1,Elbow,Arm.Point(Elbow));
    const auto PalmBone=Palm.Put(B,I+2,Wrist,Fore.Point(Wrist));
    const Vec Knuckle{S*.1783f,.723f,-.0027f},End{S*.1673f,.6914f,-.0081f},Thumb{S*.1463f,.7826f,.0413f};
    const auto Curl=[&](float K){return Axes::Aim(Palm.Y*(-1)+Palm.X*(-K*S*(1.f-Pressed)),Palm.X);};
    const auto Mid=Curl(.12f).Put(B,I+3,Knuckle,PalmBone.Point(Knuckle));
    Curl(.25f).Put(B,Friend ? 21:22,End,Mid.Point(End));
    Palm.Put(B,Friend ? 23:24,Thumb,PalmBone.Point(Thumb));
}
}
