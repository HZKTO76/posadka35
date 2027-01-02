// №37. Брелок удерживают две подушечки правой кисти Утюга.
// Координаты стойки в см UE, кости P35H в м. Нет состояния между кадрами.
#pragma once
#include "PosadkaReunionPose.h"
#include "PosadkaExpression.h"

namespace PosadkaWarm::KeyMotion
{
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Axes;
using PosadkaFace::Ramp;

inline constexpr float Touch=1.86f,Closed=1.96f,Off=2.02f;
inline constexpr Vec OnTable{18.f,-56.f,103.02f};
inline Vec Fob(float T)
{
    const float Pull=Ramp(T,2.11f,3.16f);
    const float Up=Ramp(T,Off,2.49f);
    return OnTable+Vec{23.f*Pull,-7.f*Pull,13.f*Up-3.f*Ramp(T,2.55f,3.17f)};
}
// Шарнир проходит сквозь головку ключа. Кромка стола ограничивает
// отклонение лезвия до тех пор, пока брелок не поднят достаточно высоко.
inline float Pitch(float T)
{
    const float Free=Ramp(T,2.07f,2.46f);
    const float Swing=PosadkaFace::Beat(T,2.46f,2.62f,2.64f,2.86f);
    return 81.f*Free-19.f*Swing+6.f*PosadkaFace::Beat(T,2.86f,2.98f,3.f,3.19f);
}
inline constexpr Vec Pivot{0.f,-4.44f,.46f};
// При подтягивании к себе ладонь разворачивается вместе с корпусом
// брелока. Угол считается от исходной ориентации на стойке.
inline float Turn(float T)
{
    return 10.f*Ramp(T,2.08f,2.64f)-5.f*Ramp(T,2.64f,3.18f);
}
inline Vec Rotate(Vec P,float Angle)
{
    const float A=Angle*.01745329252f,C=std::cos(A),S=std::sin(A);
    return {C*P.X-S*P.Y,S*P.X+C*P.Y,P.Z};
}

inline void Grip(float* B,float T,float Yaw,Vec Origin)
{
    using namespace PosadkaReunion::Gesture;
    const float Weight=PosadkaFace::Beat(T,.56f,1.46f,3.2f,4.03f);
    if (Weight<=0.f) return;
    const float Twist=Turn(T);
    const auto RigSpace=[Yaw](Vec P)
    {
        const auto Q=Rotate(P,-Yaw);
        return Vec{-Q.Y,Q.Z,Q.X};
    };
    const auto Local=[&](Vec P){return RigSpace(Rotate(P,Twist));};
    const float Over=1.f-Ramp(T,1.39f,Touch);
    const float Open=1.f-Ramp(T,1.56f,Closed);
    // До прохождения кромки держим кисть ещё на 3 см ближе к себе.
    // Иначе на некоторых фазах вдоха кончик пальца цепляет стол.
    const float Clearance=3.f*(1.f-Ramp(T,1.25f,1.66f));
    const Vec Pin=RigSpace(Fob(T)+Origin*(-1.f))+Local({9.91427f+6.f*Over+Clearance,-3.f,11.45f+12.f*Over});
    const Vec Shoulder{-.1803f,1.383f,-.005f},Elbow{-.1803f,1.093f,-.005f},Wrist{-.1803f,.838f,-.005f};
    const auto Chest=Get(B,2);
    const Vec Base=Chest.Point(Shoulder);
    const Vec Span=Pin*.01f+Base*(-1.f);
    const float D=std::clamp(std::sqrt(Span.Size2()),.0351f,.5449f);
    const Vec Axis=Span.Unit(),Pole=RigSpace({0.f,-.92f,-1.45f});
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*D+Upper*(-1.f),Hinge=Cross(Lower,Upper).Unit();

    // Репер P35H по подушечкам (-13.975,63.4625,.5125) и
    // (-11.3125,72.55,8.8125) см. Большой палец проходит сбоку.
    const Axes Palm{Local({.17632936f,.01893907f,-.98414901f}),
                    Local({.97033445f,-.17135191f,.17055669f}),
                    Local({.16540562f,.98502784f,.04859161f})};
    const auto Set=[&](int I,Vec Bind,const PosadkaRig::Transform& Parent,Axes A)
    {
        return A.BlendFrom(Axes::Read(Get(B,I)),Weight).Put(B,I,Bind,Parent.Point(Bind));
    };
    const auto Arm=Set(9,Shoulder,Chest,Axes::Aim(Upper,Hinge));
    const auto Fore=Set(10,Elbow,Arm,Axes::Aim(Lower,Hinge*.46f+Palm.X*.54f));
    const auto Hand=Set(11,Wrist,Fore,Palm);
    const auto Fold=[&](float A)
    {
        const float U=std::cos(A),V=std::sin(A);
        return Axes{Palm.X*U+Palm.Y*V,Palm.Y*U+Palm.X*(-V),Palm.Z};
    };
    const auto Finger=Set(12,{-.1783f,.723f,-.0027f},Hand,Fold(.37727f));
    Set(22,{-.1673f,.6914f,-.0081f},Finger,Fold(1.101f-.15f*Open));
    const auto ThumbAxis=[&](float X,float Y,float Z)
    {
        const auto L=Palm.X*X+Palm.Y*Y+Palm.Z*Z;
        const auto Around=Local({0,1,0});
        const float A=.14f*(1.f-Ramp(T,1.62f,Touch));
        return L*std::cos(A)+Cross(Around,L)*std::sin(A)+Around*(Around.Dot(L)*(1.f-std::cos(A)));
    };
    Set(24,{-.1463f,.7826f,.0413f},Hand,
        {ThumbAxis(.59221627f,.46393487f,-.6588204f),
         ThumbAxis(-.04377364f,.8349351f,.54860482f),
         ThumbAxis(.80458918f,-.29605374f,.51477027f)});
}
}
