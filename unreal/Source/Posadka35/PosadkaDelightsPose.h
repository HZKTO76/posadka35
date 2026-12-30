// «На бис». Утюг за стойкой. Положение конверта в см UE,
// расчёт контакта в локальных метрах P35G (+X влево, +Y вверх, +Z вперёд).
#pragma once
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"
#include "PosadkaReunionPose.h"

namespace PosadkaDelights
{
inline void EnvelopeIK(float* B,float Touch,float X,float Y,float Tension)
{
    using namespace PosadkaReunion::Gesture;
    if (Touch<=0) return;
    const auto Chest=Get(B,2);
    const Vec Shoulder{-.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const Vec Knuckle{-.1783f,.723f,-.0027f},Joint{-.1673f,.6914f,-.0081f},Thumb{-.1463f,.7826f,.0413f};
    // Мягкая подушечка указательного пальца на сетке utug.rig.
    const Vec Pad{-.13525f,.645f,.051375f};
    const float Press=std::clamp(Tension,0.f,1.f);
    const float Sweep=std::clamp((Y-10.f)/15.f,-.4f,1.f);
    const Vec Up=Vec{-.938f,.314f+.045f*Press,-.19f}.Unit();
    const Vec Side=Cross(Up,{0,-1,0}).Unit(),Front=Cross(Side,Up);
    const float Angle=.43f-.16f*Sweep;
    const float C=std::cos(Angle),S=std::sin(Angle);
    const Vec Across=Side*C+Front*S,Along=Front*C+Side*(-S);
    const Axes Palm{{Across.X,Up.X,Along.X},{Across.Y,Up.Y,Along.Y},{Across.Z,Up.Z,Along.Z}};
    // Отдельный сгиб фаланг и отведение большого пальца. Вычитаем
    // три реально повёрнутых участка от подушечки до запястья.
    const auto Bend=[&](float R)
    {
        const float Sin=std::sin(R),Cos=std::cos(R);
        return Axes{Palm.X*Cos+Palm.Y*Sin,Palm.Y*Cos+Palm.X*(-Sin),Palm.Z};
    };
    const auto Proximal=Bend(.15f+.035f*Press);
    const auto Tip=Bend(.316f+.04f*Press);
    const auto Span=[](Axes A,Vec D){return A.X*D.X+A.Y*D.Y+A.Z*D.Z;};
    const Vec ReachPad=Span(Palm,Knuckle+Wrist*(-1))+Span(Proximal,Joint+Knuckle*(-1))+Span(Tip,Pad+Joint*(-1));
    // Сначала вывести кисть над передним краем стойки, затем опустить.
    const float Slide=std::clamp((Touch-.32f)/.68f,0.f,1.f);
    const float Extend=Slide*Slide*(2.f-Slide);
    const Vec Target{-.285f+(.285f-.01f*Y)*Extend,1.05f+.125f*(1.f-Extend),
                     .238f+(.01f*X-.238f)*Extend};
    const Vec Start=Chest.Point(Shoulder),To=Target+ReachPad*(-1)+Start*(-1);
    const Vec Axis=To.Unit(),Pole{-.94f,-.49f,-.68f};
    const Vec Arc=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float Distance=std::clamp(std::sqrt(To.Size2()),.036f,.544f);
    const float D=(Distance*Distance+.29f*.29f-.255f*.255f)/(2.f*Distance);
    const Vec Upper=Axis*D+Arc*std::sqrt(std::max(0.f,.29f*.29f-D*D));
    const Vec Lower=Axis*Distance+Upper*(-1),Hinge=Cross(Lower,Upper).Unit();
    const float Alpha=std::min(1.f,Touch/.67f);
    const float W=Alpha*Alpha*(3.f-2.f*Alpha);
    const auto Set=[&](int I,Vec Bind,const PosadkaRig::Transform& Parent,const Axes& Goal)
    {
        return Goal.BlendFrom(Axes::Read(Get(B,I)),W).Put(B,I,Bind,Parent.Point(Bind));
    };
    const auto A=Set(9,Shoulder,Chest,Axes::Aim(Upper,Hinge));
    const auto F=Set(10,Elbow,A,Axes::Aim(Lower,Hinge*.42f+Palm.X*.58f));
    const auto Hand=Set(11,Wrist,F,Palm);
    const auto Base=Set(12,Knuckle,Hand,Proximal);
    Set(22,Joint,Base,Tip);
    const float U=std::sin(.87f),V=std::cos(.87f);
    Set(24,Thumb,Hand,{Palm.X*V+Palm.Z*U,Palm.Y,Palm.Z*V+Palm.X*(-U)});
}

inline float Pose(const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones,
                  const PosadkaFace::Cue& C,float Clock,float Touch,float X,float Y)
{
    const float W=std::clamp(Touch,0.f,1.f);
    const float Breath=std::sin(Clock*1.64f);
    const float Shift=std::sin(.92f*Clock+.56f);
    const float Forward=.04f+.008f*Breath+W*(.102f+.004f*(X-44.f));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,true,false);
    Layer.Clock=0;
    auto& P=Layer.Posture;
    P.Focus=1;
    P.Lean+=.024f*Shift+.046f*W;
    P.Shoulders=.03f*Shift-.13f*W;
    P.Pitch=.78f*C.Pitch+.31f*Forward-.028f*C.Jaw;
    P.Turn=.78f*C.Glance-P.Shoulders;
    Layer.EyePitch=.46f*C.Pitch;
    Layer.EyeYaw=.44f*C.Glance;
    Layer.Gaze(Rig,Bones,2.f);
    Gait.Sample(Clock,0,0,0,0,0,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,Forward);
    EnvelopeIK(Bones,W,X,Y,C.Tension);
    return Layer.Closed;
}
}
