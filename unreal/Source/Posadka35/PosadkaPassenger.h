// «Два ключа». Телефон и обе кисти имеют одну опору. Размеры предмета
// и положение актёра в сантиметрах кузова UE, суставы P35G в метрах.
#pragma once
#include "PosadkaReunionPose.h"

namespace PosadkaPassenger
{
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Axes;
using PosadkaReunion::Gesture::Get;
using PosadkaReunion::Gesture::Cross;

constexpr float Rad=.01745329252f;
struct Frame
{
    float X,Y,Z,Pitch,Yaw,Roll;
    float HeadPitch,HeadYaw;
    float Glance=0;
    bool Close=false;
    float Middle=0.f,Ring=0.f; // Углы дожима пальцев, рад.
    // Остаточный вес показа снимка и выражения лица после склейки.
    float Offer=0.f,Intent=0.f,EyeLead=0.f,Shut=0.f;
    bool Utug=false;
    float Lift=0.f;
    float Hold() const {return Close ? 1.f:Offer;}
    float Frown() const {return Close ? 1.f:Intent;}
    bool operator==(const Frame&) const=default;
};

inline Frame At(bool Utug,float Raise,float YawDeg,float PitchDeg,float Seconds,float Turn=0.f)
{
    const float A=std::clamp(Raise,0.f,1.f);
    const float Rest=1.f-A;
    const float Breath=std::sin(Seconds*(Utug ? 1.72f:1.48f));
    const float Lift=std::sin(A*3.14159265f);
    const float Side=Utug ? -1.2f:1.f;
    const float Yaw=std::clamp(YawDeg,-18.f,18.f);
    const float Pitch=std::clamp(PitchDeg,-6.f,8.f);
    const float Look=Turn*Turn*(3.f-2.f*Turn)*Rest;
    Frame F{12.f-4.f*A+1.5f*Lift,
            36.f+Side*Rest+Yaw*.27f*A,
            103.f+10.f*A+Breath*.25f*Rest,
            -9.f*Rest+Pitch*A,Yaw*A+Side*Rest,0.f,
            (-13.f+Breath*.55f)*Rest+A*(-4.f+Pitch*.26f)+Look*(12.f+Breath*.8f),
            Yaw*.49f*A+Side*Rest-Look*(Utug ? 35.f:32.f),Look};
    F.Utug=Utug;
    F.Lift=A;
    return F;
}

// Базис в осях P35H. У телефона +X направлена от экрана к объективам.
struct Mount
{
    Vec Forward,Right,Up,Centre;
    float Middle,Ring,Hold,Lift;
    bool Utug;
    explicit Mount(const Frame& F):Middle(F.Middle),Ring(F.Ring),Hold(F.Hold()),Lift(F.Lift*(1.f-Hold)),Utug(F.Utug)
    {
        const float C=std::cos(F.Yaw*Rad),S=std::sin(F.Yaw*Rad);
        const float H=std::cos(F.Pitch*Rad),V=std::sin(F.Pitch*Rad);
        Forward={-H*S,V,H*C};
        Right={-C,0,-S};
        Up={V*S,H,-V*C};
        Centre={(36.f-F.Y)*.01f,(F.Z-24.5f)*.01f,(F.X+30.f)*.01f};
    }
    Vec Point(float X,float Y,float Z) const
    {
        return Centre+(Forward*X+Right*Y+Up*Z)*.01f;
    }
};

// Корпус удерживается между подушечками пальцев с тыльной стороны
// и большими пальцами у экрана. Указательный не закрывает объектив.
inline void Grip(const Mount& M,float* Bones,float Side)
{
    const bool Left=Side>0;
    const int Arm=Left ? 5:9;
    const auto Chest=Get(Bones,2);
    const Vec Shoulder{Side*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    // Сначала задаём положение запястья на телефоне. Обе кости руки
    // сохраняют свою длину, даже когда пальцы меняют место опоры.
    const float SideY=-12.192f*Side;
    const float Down=Left ? -7.49f:-7.10f;
    // Пальцы левой руки сначала уходят ниже модуля камеры. Только
    // после этого кисть сдвигается от угла к центру телефона.
    const float Release=1.f-M.Hold;
    const float Slide=Left ? 1.f-Release*Release*Release*Release:M.Hold;
    const auto HandAxes=[&](float In,float Tilt=5.879f)
    {
        const float A=In*Rad,B=Tilt*Rad,R=10.046f*Rad;
        const Vec Inside=M.Right*Side;
        const auto Flat=M.Forward*std::cos(A)+Inside*std::sin(A);
        const auto Across=Inside*std::cos(A)+M.Forward*(-std::sin(A));
        const auto Finger=Flat*std::cos(B)+M.Up*std::sin(B);
        const auto Vertical=M.Up*std::cos(B)+Flat*(-std::sin(B));
        return Axes{(Across*std::cos(R)+Vertical*std::sin(R))*(-Side),
                    Finger*(-1),Vertical*std::cos(R)+Across*(-std::sin(R))};
    };
    const Vec Knuckle{Side*.1783f,.723f,-.0027f},Tip{Side*.1673f,.6914f,-.0081f},Thumb{Side*.1463f,.7826f,.0413f};
    Vec Goal=M.Point(-10.495f,SideY+Slide*((Left ? -15.25f:13.15f)-SideY),
                            Down+M.Hold*((Left ? -5.7f:-3.6f)-Down));
    // Ведём хват за костяшками, а не за запястьем. При подъёме
    // ладонь доворачивается вокруг основания пальцев. Обратный сдвиг
    // запястья сохраняет точку опоры и полную длину обеих костей руки.
    const float Lift=M.Lift;
    const auto Palm=HandAxes(8.341f+6.f*Lift,5.879f+8.f*Lift);
    Vec Start=Chest.Point(Shoulder);
    if (Lift>0.f)
    {
        const Vec Ray=Knuckle+Wrist*(-1.f);
        const auto Span=[&](const Axes& B){return B.X*Ray.X+B.Y*Ray.Y+B.Z*Ray.Z;};
        Goal=Goal+(Span(HandAxes(8.341f))+Span(Palm)*(-1.f));
        // Ближнее к повороту плечо уходит назад, дальнее остаётся
        // у спинки. Оба поднимаются на сантиметр при полной наводке.
        const float Turn=-M.Right.Z/std::sin(18.f*Rad);
        Start=Start+Vec{0.f,.01f,.01f*(Side*Turn-1.f)}*Lift;
    }
    const Vec Delta=Goal+Start*(-1);
    const float D=std::sqrt(Delta.Size2());
    // У Царёва рукав шире. Локоть должен обходить куртку, а у Утюга
    // можно держать его ближе к телу и меньше перегибать запястье.
    const Vec Axis=Delta.Unit();
    const Vec Pole=M.Utug ? Vec{.18f*Side,-1.f,-.45f}:(Left ? Vec{.70f,-1.f,.18f}:Vec{-.60f,-1.f,.35f});
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Upper=Axis*Along+Bend*std::sqrt(std::max(0.f,.29f*.29f-Along*Along));
    const Vec Lower=Delta+Upper*(-1);
    const Vec Hinge=Cross(Lower,Upper).Unit();
    const auto ArmBone=Axes::Aim(Upper,Hinge).Put(Bones,Arm,Shoulder,Start);
    const auto Forearm=Axes::Aim(Lower,Hinge*.38f+Palm.X*.62f).Put(Bones,Arm+1,Elbow,ArmBone.Point(Elbow));
    const auto Hand=Palm.Put(Bones,Arm+2,Wrist,Forearm.Point(Wrist));
    const auto First=HandAxes(46.239f).Put(Bones,Arm+3,Knuckle,Hand.Point(Knuckle));
    HandAxes(74.989f).Put(Bones,Left ? 21:22,Tip,First.Point(Tip));
    // У большого пальца своя дуга. При простом повороте ладони
    // подушечка отходит от стекла, сильнее всего в середине подъёма.
    const float Pinch=Lift*(7.5f+(1.f-Lift));
    HandAxes(26.629f-Pinch,-23.738f).Put(Bones,Left ? 23:24,Thumb,Hand.Point(Thumb));
}

// После сидячего ключа с рулём по центру. Седалище, спина и ноги
// сохраняют привязку к штатному сиденью. Поворот распределён по шее.
inline void Pose(const Frame& F,float* Bones)
{
    const Mount M(F);
    Grip(M,Bones,1.f);
    Grip(M,Bones,-1.f);
    for (int I:{3,4})
    {
        const float W=I==3 ? .47f:1.f;
        const Vec Bind=I==3 ? Vec{0,1.49f,-.005f}:Vec{0,1.57f,.007f};
        const Mount Turn({0,0,0,F.HeadPitch*W,F.HeadYaw*W,0,0,0});
        const Axes Look{Turn.Right*(-1),Turn.Up,Turn.Forward};
        Look.Put(Bones,I,Bind,Get(Bones,I-1).Point(Bind));
    }
}
}
