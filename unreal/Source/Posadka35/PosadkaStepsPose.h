// «От стены до стены». Ключи P35G и кожа P35H заданы в метрах,
// +X влево от героя, +Y вверх, +Z вперёд. У обоих один ход 32 см.
#pragma once
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"
#include "PosadkaReunionPose.h"

namespace PosadkaSteps
{
namespace Stride
{
using PosadkaRig::Vec;
using PosadkaRig::Transform;
using PosadkaReunion::Gesture::Get;
using PosadkaReunion::Gesture::Cross;
using PosadkaReunion::Gesture::Axes;

struct Motion
{
    float Clock,U,Start,Slip,Lean,Lead;
    // Вес тела на опорной ноге. Утюг приседает вместе с другом, чтобы
    // тот не повис на выпрямленной руке при срыве.
    PosadkaDuoPose::Layer Trunk(bool Partner,const PosadkaGait::Library& Gait,float* B,float Pitch,float Glance) const
    {
        const float Wave=Lead*std::sin(U*6.2831853f);
        const float Transfer=Wave*Wave;
        const float Bend=Partner ? .085f+.115f*Start+.18f*Slip+.24f*Lean :
                                   .162f+.29f*Start+.30f*Slip+.27f*Lean;
        const float Drop=Partner ? .027f+.056f*Start+.090f*Slip+.014f*Lean :
                                   .038f+.059f*Start+.106f*Slip+.014f*Lean;
        auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Partner,false);
        auto& P=Layer.Posture;
        P.Focus=1;
        P.Pitch=Pitch+.42f*Bend-.135f*Slip-.024f*Transfer;
        P.Turn=Glance;
        P.Shoulders=Partner ? -.080f:.22f;
        P.Lean+=Partner ? -.026f-.035f*Slip:.036f+.085f*Slip;
        Layer.EyePitch=Pitch;
        Layer.EyeYaw=Glance;
        // Сохраняем дыхание, свободную руку и индивидуальную реакцию головы.
        Gait.Sample(Clock,U,.29f*Transfer,0,0,0,2.f,B,&P);
        const float Stagger=Partner ? .023f-.028f*Start-.042f*Slip-.020f*Lean :
                                      -.060f-.077f*Start-.139f*Slip-.058f*Lean;
        const Vec Hips{-.028f*Wave+(Partner ? .002f:-.006f),.94f-Drop+.009f*Transfer,Stagger};
        const Vec Offset=Hips+Get(B,0).Point({0,.94f,0})*(-1);
        for (int K=0;K<25;++K)
        {
            B[12*K+3]+=Offset.X;
            B[12*K+7]+=Offset.Y;
            B[12*K+11]+=Offset.Z;
        }
        PosadkaFirst::Bow(B,Bend);
        return Layer;
    }

    // Ведущая нога меняется с каждой подсказкой. На паузе обе подошвы
    // неподвижны, между паузами вторая нога не скользит по полу.
    float Leg(float* B,float Side,bool Partner,float Raise=0.f) const
    {
        const int I=Side>0 ? 13:17;
        const Vec Hip{.095f*Side,.94f,0},Knee{Hip.X,.50f,0},Ankle{Hip.X,.08f,0};
        const float T=std::clamp(2*U-(Side*Lead>0 ? 0.f:1.f),0.f,1.f);
        const float Lift=std::sin(T*3.14159265f);
        const float Sole=Partner ? .000125f:.00175f;
        const float Height=Lift*Lift*(Partner ? .047f:.032f);
        const Vec Foot{Hip.X,.08f+Sole+Raise+Height,.32f*(T*T*(3-2*T)-U)};
        const auto Pelvis=Get(B,0);
        const Vec Base=Pelvis.Point(Hip),To=Foot+Base*(-1),Axis=To.Unit();
        const float Along=(To.Size2()+.44f*.44f-.42f*.42f)/(2*std::sqrt(To.Size2()));
        const Vec Forward{.075f*Side,0,1};
        const Vec Bend=(Forward+Axis*(-Axis.Dot(Forward))).Unit();
        const Vec Upper=Axis*Along+Bend*std::sqrt(std::max(0.f,.44f*.44f-Along*Along));
        const Vec Lower=To+Upper*(-1);
        const Vec Hinge=Cross(Upper,Lower).Unit();
        const auto Thigh=Axes::Aim(Upper,Hinge).Put(B,I,Hip,Base);
        const auto Shin=Axes::Aim(Lower,Hinge).Put(B,I+1,Knee,Thigh.Point(Knee));
        const Axes Flat{{1,0,0},{0,1,0},{0,0,1}};
        Flat.Put(B,I+2,Ankle,Shin.Point(Ankle));
        std::memcpy(B+12*(I+3),B+12*(I+2),12*sizeof(float));
        return Height;
    }

    // Правая рука Царёва огибает шею сзади. Левая рука Утюга
    // подхватывает его за спину. Цели привязаны к телу другого героя.
    void Support(float* B,bool Partner,const Transform& Other) const
    {
        const int I=Partner ? 5:9;
        const float Side=Partner ? 1.f:-1.f;
        const Vec Shoulder{Side*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
        const Vec Base=Get(B,2).Point(Shoulder);
        const Vec Hold=Partner ? Vec{-.060f-.004f*Lean-.004f*Slip,1.17f+.042f*Slip,-.194f}:
                                 Vec{-.120f+.008f*Slip,1.578f+.009f*Slip,-.106f-.006f*Slip};
        const Vec To=Other.Point(Hold)+Vec{Side*.52f,0,0}+Base*(-1),Axis=To.Unit();
        const float D=std::min(.543f,std::sqrt(To.Size2()));
        const Vec Pole=Partner ? Vec{0,.15f,-1}:Vec{0,.41f+.07f*Slip+.10f*Start+.035f*Lean,-1};
        const Vec Bend=(Pole+Axis*(-Axis.Dot(Pole))).Unit();
        const float Along=(D*D+.29f*.29f-.255f*.255f)/(2*D);
        const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
        const Vec Lower=Axis*D+Upper*(-1),Hinge=Cross(Lower,Upper).Unit();
        const Vec Fingers=Other.Rotate(Partner ? Vec{1,.15f,.058f}:Vec{-.48f,-.235f,1});
        const Vec Back=Other.Rotate(Partner ? Vec{0,0,-1}:Vec{0,-1,0});
        const auto Palm=Axes::Aim(Fingers,Back);
        const auto A=Axes::Aim(Upper,Hinge).Put(B,I,Shoulder,Base);
        const auto F=Axes::Aim(Lower,Hinge*.46f+Palm.X*.54f).Put(B,I+1,Elbow,A.Point(Elbow));
        const auto Hand=Palm.Put(B,I+2,Wrist,F.Point(Wrist));
        const auto Curl=[&](float K){return Axes::Aim(Fingers+Palm.X*(-Side*K),Palm.X);};
        const Vec Knuckle{Side*.1783f,.723f,-.0027f},Tip{Side*.1673f,.6914f,-.0081f};
        const Vec Thumb{Side*.1463f,.7826f,.0413f};
        const auto Finger=Curl(.036f+.025f*Slip).Put(B,I+3,Knuckle,Hand.Point(Knuckle));
        Curl(.10f+.04f*Slip).Put(B,Partner ? 21:22,Tip,Finger.Point(Tip));
        const float S=Side*std::sin(.99f),C=std::cos(.99f);
        // Подводим большой палец к указательному, не разводим ладонь веером.
        const float Fold=.58f+.085f*Slip,Dx=std::sin(Fold),Dy=std::cos(Fold);
        const Vec Fwd=Palm.Z*Dy+Palm.Y*(-Dx);
        const Axes Spread{Palm.X*C+Fwd*(-S),Palm.Y*Dy+Palm.Z*Dx,Palm.X*S+Fwd*C};
        Spread.Put(B,Partner ? 23:24,Thumb,Hand.Point(Thumb));
    }
};
}

inline float Pose(bool Partner,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones,
                  const PosadkaFace::Cue& C,float Clock,float Progress,float Rising,float Slip,float Lean)
{
    const Stride::Motion Move{Clock,Progress-std::floor(Progress),1-Rising,Slip,Lean,int(Progress)%2 ? -1.f:1.f};
    const auto Layer=Move.Trunk(Partner,Gait,Bones,C.Pitch,C.Glance);
    Layer.Gaze(Rig,Bones,2.f);
    const float Sole[2]{Move.Leg(Bones,1.f,Partner),Move.Leg(Bones,-1.f,Partner)};
    // Носки ботинок частично следуют голени. Поправка из фактической
    // кожи и второй проход IK сохраняют длины костей и точку постановки.
    float Low[2]{1.f,1.f};
    for (const auto& V:Rig.Parts[PosadkaRig::Body].Rest)
    {
        if (V.P.Y>.055f) continue;
        float Height=0;
        for (int K=0;K<4;++K)
        {
            if (!V.Weight[K]) continue;
            const float* R=Bones+12*V.Joint[K]+4;
            Height+=(R[0]*V.P.X+R[1]*V.P.Y+R[2]*V.P.Z+R[3])*(V.Weight[K]*(1.f/255.f));
        }
        auto& Floor=Low[V.P.X<0];
        Floor=std::min(Floor,Height);
    }
    for (int I:{0,1})
        if (Low[I]<.10f) Move.Leg(Bones,I ? -1.f:1.f,Partner,Sole[I]-Low[I]);
    // Поза не зависит от порядка обновления актёров. Взгляд и мимика
    // второго героя меняют только шею и голову, а не опорные точки.
    float Other[25*12]{};
    Move.Trunk(!Partner,Gait,Other,0,0);
    Move.Support(Bones,Partner,Stride::Get(Other,2));
    return std::max(Layer.Closed,(Partner ? .12f:.74f)*Slip);
}
}
