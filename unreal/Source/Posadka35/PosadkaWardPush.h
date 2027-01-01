// Утюг у изголовья. Держим две точки на поручне, локальные координаты
// P35G в метрах. Положение ног и поза кистей привязаны к пути колёс.
#pragma once
#include "PosadkaWard.h"
#include "PosadkaTrolleyStep.h"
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
// Цели задаёт путь колёс. Решаем обе ноги до наклона корпуса и хвата,
// оставляя длины бедра 44 см и голени 42 см исходного P35G.
inline void SolveTrolleyLegs(const PosadkaTrolley::Steps& Steps,float* Bones,const float (&Correction)[2])
{
    using namespace PosadkaReunion::Gesture;
    const auto Old=Get(Bones,0).Point({0,.94f,0});
    // Перенос веса за ботинками нужен при резкой смене направления.
    // Иначе таз приходится опускать почти до приседа для дотягивания ноги.
    const float Across=float(Steps.Feet[0].X+Steps.Feet[1].X)*.0032f;
    const float Forward=float(Steps.Feet[0].Y+Steps.Feet[1].Y)*.0023f;
    Vec Hip{std::clamp(Across,-.114f,.114f)+.018f*float(Steps.Sway),
        .908f-.031f*float(Steps.Effort)+.012f*float(Steps.Up),
        std::clamp(Forward,-.068f,.068f)};
    Vec Goal[2];
    for (int I:{0,1})
    {
        const float S=I ? -1.f:1.f;
        const auto& Foot=Steps.Feet[I];
        Goal[I]={float(Foot.X*.01),.0878f+float(Foot.Lift*.01)+Correction[I],float(Foot.Y*.01)};
        const auto D=Goal[I]+Get(Bones,0).Point({.095f*S,.94f,0})*(-1)+Old+Hip*(-1);
        Hip.Y=std::min(Hip.Y,Goal[I].Y+std::sqrt(std::max(.14f,.852f*.852f-D.X*D.X-D.Z*D.Z)));
    }
    for (int K=0;K<25;++K)
    {
        Bones[12*K+3]+=Hip.X-Old.X;
        Bones[12*K+7]+=Hip.Y-Old.Y;
        Bones[12*K+11]+=Hip.Z-Old.Z;
    }
    for (int I:{0,1})
    {
        const int J=13+I*4;
        const float S=I ? -1.f:1.f,X=S*.095f;
        const Vec Base{X,.94f,0},Knee{X,.5f,0},Ankle{X,.08f,0};
        const auto From=Get(Bones,0).Point(Base);
        const auto D=Goal[I]+From*(-1);
        const auto Axis=D.Unit();
        const Vec Pole{S*.12f,0,1};
        const auto Bend=(Pole+Axis*(-Axis.Dot(Pole))).Unit();
        const float Span=std::clamp(std::sqrt(D.Size2()),.1f,.859f);
        const float Along=(Span*Span+.44f*.44f-.42f*.42f)/(2.f*Span);
        const auto A=Axis*Along+Bend*std::sqrt(std::max(0.f,.44f*.44f-Along*Along));
        const auto B=Axis*Span+A*(-1);
        const auto Hinge=Cross(A,B).Unit();
        const auto Thigh=Axes::Aim(A,Hinge).Put(Bones,J,Base,From);
        const auto Shin=Axes::Aim(B,Hinge).Put(Bones,J+1,Knee,Thigh.Point(Knee));
        const float R=float(Steps.Feet[I].Roll),C=std::cos(R),Q=std::sin(R);
        const Axes Sole{{1,0,0},{0,C,Q},{0,-Q,C}};
        Sole.Put(Bones,J+2,Ankle,Shin.Point(Ankle));
        std::memcpy(Bones+12*(J+3),Bones+12*(J+2),12*sizeof(float));
    }
}

inline void TrolleyLegs(const PosadkaTrolley::Steps& Steps,const PosadkaRig::Model& Rig,float* Bones)
{
    // При переносе веса верх ботинка следует голени. Измеряем обе подошвы
    // после скиннинга и уточняем цели для повторного решения от таза.
    SolveTrolleyLegs(Steps,Bones,{0.f,0.f});
    float Low[2]{1.f,1.f};
    for (const auto& V:Rig.Parts[PosadkaRig::Body].Rest)
    {
        if (V.P.Y>.125f) continue;
        const int J=V.P.X<0.f;
        Low[J]=std::min(Low[J],PosadkaRig::Bone(Bones,V).Point(V.P).Y);
    }
    float Correction[2]{};
    for (int J:{0,1}) if (Low[J]<.2f)
        Correction[J]=std::clamp(float(Steps.Feet[J].Lift*.01)-Low[J],-.015f,.015f);
    SolveTrolleyLegs(Steps,Bones,Correction);
    PosadkaFooting::Align(Rig,Bones,0,0,0);
}

struct Motion
{
    float Clock,Jolt,Pitch,Yaw;
    const PosadkaTrolley::Steps& Feet;
};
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
    const float Effort=Move ? float(Move->Feet.Effort):
        std::min(1.f,std::abs(float((Next.Travel()-Prior.Travel())/.04))*.005f);
    const float Phase=Move ? float(Move->Feet.Phase):
        std::fmod(float(V.Travel())/PosadkaGait::Library::StrideCm(0),1.f);
    Gait.Sample(T,Phase,Effort,0,0,0,2.f,Bones,&P);
    if (Move) TrolleyLegs(Move->Feet,Rig,Bones);
    else PosadkaFooting::Align(Rig,Bones,0,0,0);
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
