// Утюг у изголовья. Держим две точки на поручне, локальные координаты
// P35G в метрах. Положение ног и поза кистей привязаны к пути колёс.
#pragma once
#include "PosadkaWard.h"
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"
#include "PosadkaReunionPose.h"

namespace PosadkaWard
{
inline constexpr double AtHead=-154.;
inline const char* Reassure(bool Held){return Held ? "Ты сам её допоёшь.":"Нормально. Вези его!";}
inline PosadkaFace::Cue Look(const Rescue& V)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue C;
    const float T=float(V.T);
    const float Hit=Beat(T,3.45f,3.59f,3.67f,4.23f);
    const float Bruise=V.Caught ? 0.f:Beat(T,5.f,5.22f,5.47f,6.71f);
    C.Squint=.14f+.33f*Hit+.27f*Bruise;
    C.Brow=-.46f-.35f*Bruise+.26f*Beat(T,1.1f,1.48f,2.1f,2.75f);
    C.Tension=.52f+.32f*Hit+.32f*Bruise;
    PosadkaFace::Say(C,Reassure(V.Caught),T-5.8f,1.16f);
    return C;
}

// В ФАПе тот же поручень. Длину шага и реакцию задаёт движение игрока.
struct Motion {float Clock,Path,Speed,Jolt,Pitch,Yaw;};
inline float Push(const Rescue& V,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones,
                  const Motion* Move=nullptr)
{
    using namespace PosadkaReunion::Gesture;
    using PosadkaRig::Vec;
    using PosadkaFace::Beat;
    const float T=Move ? Move->Clock:float(V.T);
    const float Flinch=Move ? Move->Jolt:Beat(T,3.45f,3.57f,3.65f,4.20f);
    const float Hurt=V.Caught ? 0.f:Beat(T,5.f,5.26f,5.47f,6.85f);
    const float Reply=V.Knock ? Beat(T-float(V.ReplyAt),.01f,.16f,.19f,.40f):0.f;
    auto Layer=PosadkaDuoPose::State{}.Frame(T,true,false);
    Layer.Clock=0;
    auto& P=Layer.Posture;
    P.Focus=1;
    P.Pitch=-.24f-.10f*Reply-.09f*Hurt+.18f*Beat(T,3.62f,4.2f,4.78f,5.7f);
    P.Turn=-.12f-.24f*Flinch+.30f*Hurt;
    P.Shoulders=.037f*Flinch-.036f*Hurt+.014f*float(V.Pressure);
    Layer.EyePitch=-.14f-.07f*Reply+.23f*Flinch;
    Layer.EyeYaw=-.13f-.20f*Flinch;
    if (Move)
    {
        Layer.EyePitch=Move->Pitch;
        Layer.EyeYaw=Move->Yaw;
        P.Turn=Move->Yaw-.24f*Flinch;
        P.Pitch=Move->Pitch;
    }
    Layer.Gaze(Rig,Bones,2.f);
    Rescue Prior=V,Next=V;
    Prior.T-=.02;Next.T+=.02;
    const float Speed=Move ? Move->Speed:float((Next.Travel()-Prior.Travel())/.04);
    const float Phase=std::fmod((Move ? Move->Path:float(V.Travel()))/PosadkaGait::Library::StrideCm(0),1.f);
    Gait.Sample(T,Phase,std::min(1.f,std::abs(Speed)*.005f),0,0,0,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,.39f+.12f*Flinch+.09f*Hurt+.075f*float(V.Pressure));
    const auto Chest=Get(Bones,2);
    const auto Local=[&](Vec D)
    {
        return Vec{D.Dot(Chest.Rotate({1,0,0})),D.Dot(Chest.Rotate({0,1,0})),D.Dot(Chest.Rotate({0,0,1}))};
    };
    for (const float Side:{1.f,-1.f})
    {
        const float Slip=Side>0 ? Hurt:0.f;
        const float Tap=Side<0 ? Reply:0.f;
        // Учтены разные положения больших пальцев на исходной сетке.
        // Сначала отвести ладонь от рукоятки, потом потянуть на себя.
        const float Pull=std::max(0.f,Slip-.55f)/.45f;
        const Vec Wrist{.156f*Side,(Side>0 ? 1.0382f:1.0445f)+.12f*Slip+.038f*Tap,
            (Side>0 ? .3602f:.3611f)+.011f*std::min(1.f,Slip*2.f)-.078f*Pull+.008f*Tap};
        const Vec Shoulder{Side*.1803f,1.383f,-.005f};
        const auto Delta=Local(Wrist+Chest.Point({})*(-1))+Shoulder*(-1);
        const auto Target=Shoulder+Delta*(.536f/std::max(.536f,std::sqrt(Delta.Size2())));
        Reach(Bones,Side,Target,Local({0,-.12f,.99f}),Local({.05f*Side,Side,.31f*Side}),1.f,-.55f);
        // Отдельный сгиб в пясти и дистальных фалангах на круглой рукоятке.
        const int I=Side>0 ? 7:11;
        const auto Palm=Get(Bones,I);
        const auto Basis=Axes::Read(Palm);
        const auto Bend=[&](float Angle)
        {
            const float S=Side*std::sin(Angle),C=std::cos(Angle);
            return Axes{Basis.X*C+Basis.Y*(-S),Basis.Y*C+Basis.X*S,Basis.Z};
        };
        const Vec Base{Side*.1783f,.723f,-.0027f},Tip{Side*.1673f,.6914f,-.0081f};
        const Vec Thumb{Side*.1463f,.7826f,.0413f};
        const float Grip=1.f-.63f*Pull-.09f*Tap;
        const auto Fold=Bend(.58f*Grip).Put(Bones,I+1,Base,Palm.Point(Base));
        Bend((1.03f+.013f*float(V.Pressure))*Grip).Put(Bones,Side>0 ? 21:22,Tip,Fold.Point(Tip));
        Bend(1.08f*Grip).Put(Bones,Side>0 ? 23:24,Thumb,Palm.Point(Thumb));
    }
    return std::max(Layer.Closed,.87f*Flinch);
}
}
