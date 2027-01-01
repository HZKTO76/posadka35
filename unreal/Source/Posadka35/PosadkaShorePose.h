// №93, исход 6. После склейки с моста на берег. Координаты UE в см.
// Утюг держится за мокрый настил, Царёв остался в воде у моста.
#pragma once
#include "PosadkaSurfPose.h"

namespace PosadkaShore
{
using PosadkaFirst::Mark;
inline constexpr double FirstKnock=3.36,SecondKnock=3.87,Heard=4.34;

namespace Motion
{
using namespace PosadkaReunion::Gesture;
using PosadkaClash::Acting::Ease;
using PosadkaClash::Acting::Pulse;
inline PosadkaSummit::Take Water(double T)
{
    PosadkaSummit::Take Q;
    Q.Now=PosadkaSummit::Phase::Wave;Q.WaveEnding=6;Q.Pick=2;
    Q.T=12.;Q.Clock=12.+T;
    return Q;
}
inline float Breath(double T)
{
    return .58f*Pulse(T,.08,.95,1.03,1.97)+.73f*Pulse(T,1.77,2.31,2.42,3.04)+
        Pulse(T,3.98,4.45,4.52,5.05)+.88f*Pulse(T,4.99,5.42,5.53,6.17);
}
inline float Lift(double T)
{
    // Два коротких взмаха с меньшим отскоком после второго касания.
    return Pulse(T,2.77,3.17,3.19,FirstKnock)+.78f*Pulse(T,FirstKnock,3.68,3.70,SecondKnock)+
        .22f*Pulse(T,SecondKnock,3.98,4.,4.2);
}
}

inline Mark Where(double T,bool Friend)
{
    using namespace Motion;
    if (!Friend) return {90.f,551.f,-777.f,90.f};
    const float Up=Ease(T,.06,1.41)-.36f*Ease(T,4.,5.35);
    return {-88.f,5835.f+5.f*Up,-776.f+24.f*Up+3.47f*Breath(T),90.f};
}

inline PosadkaFace::Cue Face(double T,bool Friend,bool Signal,bool Answered=false)
{
    using namespace Motion;
    if (!Friend)
    {
        auto F=PosadkaSurf::Face(Water(T),false);
        const float Listen=Signal ? Pulse(T,Heard,4.67,5.05,5.93):0.f;
        const float Find=Signal ? Ease(T,Heard,5.16):0.f;
        F.Glance=-.066f+.43f*Listen+.086f*Find;
        F.Pitch+=.103f*Listen-.045f*Find;
        F.Brow+=.58f*Listen+.13f*Find;
        F.Tension-=.18f*Find;
        F.Jaw+=.163f*Listen;
        F.Smile=.17f*Find;
        // Знакомая пауза из №91. Руки остаются над водой, Царёв отвечает кивком.
        if (Signal && Answered)
        {
            const float Nod=Pulse(T,5.02,5.21,5.29,5.57)+.68f*Pulse(T,5.57,5.71,5.76,5.99);
            F.Pitch-=.31f*Nod;
            F.Squint+=.15f*Nod;
        }
        return F;
    }
    const float Air=Breath(T),Up=Pulse(T,.28,1.12,1.39,2.18);
    const float Hand=Pulse(T,2.18,2.72,3.83,4.25);
    const float Back=Ease(T,4.05,5.52);
    PosadkaFace::Cue F;
    F.Pitch=-.18f+.43f*Up-.23f*Hand+.12f*Air;
    F.Glance=.13f-.47f*Hand+.84f*Back;
    F.Tension=.58f+.21f*Air-.21f*Back;
    F.Brow=-.36f+.48f*Up+.21f*Back;
    F.Squint=.26f+.21f*Air;
    F.Jaw=.21f+.37f*Air+.11f*Up;
    F.Downturn=.56f;
    return F;
}

namespace Motion
{
inline void Support(double T,bool Signal,float* B)
{
    const auto M=Where(T,true);
    for (float S:{1.f,-1.f})
    {
        const float K=Signal && S<0.f ? Lift(T):0.f;
        // Сперва выводит свободную руку из воды, затем кладёт рядом
        // с левой. На опоре пятка ладони и подушечки пальцев в одной плоскости.
        const float Wet=S<0.f ? 1.f-Ease(T,.02,.67):0.f;
        const float Reach=S<0.f ? 1.f-Ease(T,.38,1.16):0.f;
        const float Arc=S<0.f ? Pulse(T,.04,.49,.67,1.16):0.f;
        const Vec Wrist{(.298f+.086f*Reach)*S,(-609.75f-M.Z)*.01f+.153f*K-.314f*Wet+.113f*Arc,
            (5876.5f-M.Y)*.01f-.058f*K-.264f*Reach};
        PosadkaTerms::Players::Arm(B,S,Wrist,{-.14f*S,.10f+.24f*K-.39f*Wet,1.f},{.35f,.94f*S,0},
            .21f*K+.12f*Wet,-.75f);
    }
}
}

inline float Pose(double T,bool Friend,bool Signal,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones,bool Answered=false)
{
    if (!Bones) return 0.f;
    using namespace Motion;
    const auto Q=Water(T);
    const PosadkaSurf::Motion::Route R(Q,Friend);
    const auto F=Face(T,Friend,Signal,Answered);
    const float Clock=float(Q.Clock);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.89f*F.Glance;P.Pitch=F.Pitch;
    P.Shoulders=(Friend ? .116f:.174f)*F.Glance;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    auto Kick=R;
    Kick.Wet+=T;
    PosadkaSurf::Motion::Legs(Kick,Bones);
    PosadkaFirst::Bow(Bones,Friend ? .127f+.083f*Pulse(T,1.4,2.52,3.88,5.66)-.051f*Breath(T):.054f);
    if (Friend) Support(T,Signal,Bones);
    else PosadkaSurf::Motion::Arms(Kick,Bones);
    const auto Ahead=Face(T+.13*(Friend ? 1.f:Ease(T,Heard,Heard+.16)),Friend,Signal,Answered);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.22f*F.Glance+Ahead.Glance-F.Glance,-.28f,.28f);
    Layer.EyePitch=std::clamp(.35f*F.Pitch+Ahead.Pitch-F.Pitch,-.21f,.17f);
    Layer.Gaze(Rig,Bones,2.f);
    return std::max(Layer.Closed,Friend ? Pulse(T,.38,.57,.89,1.14):
        Signal ? Pulse(T,Heard,4.42,4.48,4.58):0.f);
}
}
