// №92. Посадка лицом друг к другу, хват за поручень и выход из автозака.
// Точки пути в сантиметрах кузова, кости и локальные цели в метрах P35H.
#pragma once
#include "PosadkaClashRun.h"
#include "PosadkaBenchHand.h"

namespace PosadkaClash
{
namespace Acting
{
using namespace PosadkaReunion::Gesture;
using PosadkaFirst::Mark;
using Step=PosadkaBend::Phase;
inline float Ease(double T,double A,double B)
{
    return PosadkaFace::Ramp(float(T),float(A),float(B));
}
inline float Pulse(double T,double A,double B,double C,double D)
{
    return Ease(T,A,B)*(1.f-Ease(T,C,D));
}
inline Vec Mix(Vec A,Vec B,float W){return A*(1.f-W)+B*W;}
inline double OpenTime(const Take& V)
{
    if (V.Game.Now==Step::Door) return V.Game.T;
    if (V.Game.Now==Step::Corner) return 1.65+V.Game.T;
    return V.Game.Now==Step::Done ? 4.45:-1.;
}
struct Move
{
    bool First;
    float S,Turn,Travel,Clear,Look,Shock,Help,Jam,StepOut;
    double Stand,Walk;
    explicit Move(const Take& V,bool Friend)
    {
        First=V.Game.FirstUtug==Friend;
        S=Friend ? 1.f:-1.f;
        // Дверь открывает второй герой. Пока он в проходе, первый
        // остаётся на скамье. Выходит следом, с задержкой в 1,2 секунды.
        Stand=First ? OpenTime(V)-.62:V.PullAge();
        Walk=OpenTime(V)-(First ? 1.2:0.);
        Turn=Ease(Stand,.17,.91);
        Travel=Ease(Walk,.17,2.45);
        StepOut=Ease(Walk,.79,1.04)+Ease(Walk,1.05,1.31);
        Clear=Ease(Walk,.95,1.49);
        Look=Ease(Walk,1.7,2.74);
        const double Age=V.ImpactAge();
        Shock=Pulse(Age,.01,.12,.145,.46)-.29f*Pulse(Age,.15,.39,.44,.82);
        Help=V.Game.Caught ? 0.f:Pulse(std::min(Age,V.GripAge()),0.,.24,.47,.93);
        Jam=Pulse(V.JamAge(),0.,.14,.24,.84);
    }
    Mark Origin() const
    {
        const float Width=64.f-62.f*Ease(Stand,.06,.63)+84.f*Ease(Walk,1.,2.39)-Help*(First ? 14.f:6.f);
        // Направление на остановившийся седан. Оба поворачиваются через
        // левый борт кузова, без обратного разворота через 230 градусов.
        const float ToPatrol=S>0 ? 114.22f:126.33f;
        return {-131.f-17.f*Turn-249.f*Travel,S*Width,62.f-31.f*StepOut,
            -S*(90.f+90.f*Turn)+ToPatrol*Look};
    }
    float Height() const
    {
        return (S>0 ? .574f:.558f)*(1.f-Turn)+.636f*Turn+.286f*Clear-.071f*Pulse(Walk,.95,1.12,1.27,1.51);
    }
};
}

inline PosadkaFirst::Mark Where(const Take& V,bool Friend)
{
    return Acting::Move(V,Friend).Origin();
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using namespace Acting;
    const Move M(V,Friend);
    const float Alert=Ease(V.ImpactAge(),0.,.12)*(1.f-M.Clear);
    const float Grip=Pulse(V.GripAge(),0.,.13,.43,.88);
    const float Flinch=std::max(M.Shock,M.Jam);
    const float Breath=std::sin(float(3.39*V.Clock)+(Friend ? 1.3f:0.f));
    const float Eyes=Pulse(M.Stand,0.,.18,.53,1.);
    PosadkaFace::Cue F;
    F.Glance=-M.S*(.43f*Alert+.44f*Eyes-.24f*M.Help)+.047f*Breath;
    F.Pitch=-.06f-.17f*Grip-.26f*Flinch-.27f*Pulse(M.Walk,.18,.57,1.31,1.64)+.024f*Breath;
    F.Tension=.32f+.26f*Alert+.21f*Grip+.18f*Flinch;
    F.Brow=-.16f+.74f*Flinch-.29f*Grip-.13f*M.Turn;
    F.Squint=.08f+.23f*Alert+.37f*Flinch;
    F.Downturn=.2f+.29f*Alert;
    F.Jaw=.034f+.02f*Breath+.19f*Flinch+.076f*Grip;
    F.Round=.17f*Flinch;
    return F;
}

namespace Acting
{
// Переставляем опорную и свободную стопу по очереди. Точки касания
// подножки и асфальта не двигаются во время переноса веса на другую ногу.
inline Vec Foot(const Take& V,const Move& M,float Side)
{
    const bool Outer=Side==M.S;
    const float S=M.S;
    Vec A{-131.f-14.f*S*Side,31.f*S,70.f};
    const auto Place=[&](double T,double Begin,double End,Vec B,float Lift)
    {
        const float K=Ease(T,Begin,End);
        // Сначала носок проходит кромку ступени, затем опускается пятка.
        const float Z=A.Z;
        A=Mix(A,B,A.Z-B.Z>20.f ? Ease(T,Begin,End-.07):K);
        if (Z-B.Z>20.f)
        {
            const double Delay=Z-B.Z>45.f ? .41:.65;
            A.Z=Z+(B.Z-Z)*Ease(T,Begin+(End-Begin)*Delay,End);
        }
        A.Z+=4.f*Lift*K*(1.f-K);
    };
    if (Outer)
    {
        Place(M.Stand,.1,.62,{-160.f,24.f*S,70.f},7.f);
        // Царёв отжимает дверь подошвой, пока Утюг держит поручень.
        if (!M.First && V.Game.FirstUtug)
        {
            const float Kick=Ease(M.Stand,.68,1.1)*(1.f-Ease(M.Walk,.04,.37))*(1.f-.64f*M.Jam);
            A=Mix(A,{-187.f,24.f*S,108.f},Kick);
        }
        Place(M.Walk,.35,.68,{-189.f,23.f*S,70.f},11.f);
        Place(M.Walk,.9,1.26,{-278.f,30.f*S,8.f},8.f);
        Place(M.Walk,1.48,1.91,{-369.f,89.f*S,8.f},10.f);
    }
    else
    {
        Place(M.Stand,.48,.93,{-134.f,-2.f*S,70.f},6.f);
        Place(M.Walk,.58,.99,{-237.f,0.f,39.f},9.f);
        Place(M.Walk,1.18,1.59,{-325.f,32.f*S,8.f},14.f);
        Place(M.Walk,1.78,2.18,{-394.f,62.f*S,8.f},8.f);
    }
    const auto H=M.Origin();
    const float Angle=H.Yaw*.01745329252f;
    Place(M.Walk,Outer ? 1.97:2.3,Outer ? 2.38:2.72,
        {-397.f+14.f*Side*std::sin(Angle),86.f*S-14.f*Side*std::cos(Angle),8.f},6.f);
    A.Z+=S>0 ? .81f:1.16f;
    return PosadkaFirst::Local(H,A);
}

inline void Legs(const Take& V,const Move& M,float* B)
{
    const Vec Shift=Vec{0,M.Height(),.027f*(1.f-M.Turn)}+Get(B,0).Point({0,.94f,0})*(-1);
    for (int I=0;I<25;++I)
    {
        B[12*I+3]+=Shift.X;B[12*I+7]+=Shift.Y;B[12*I+11]+=Shift.Z;
    }
    for (float Side:{1.f,-1.f})
    {
        const int I=Side>0 ? 13:17;
        const Vec Hip{.095f*Side,.94f,0},Knee{Hip.X,.50f,0},Ankle{Hip.X,.08f,0};
        const Vec Base=Get(B,0).Point(Hip);
        const Vec To=Foot(V,M,Side)+Base*(-1);
        const float D=std::clamp(std::sqrt(To.Size2()),.18f,.859f);
        const Vec Axis=To.Unit(),Pole{.14f*Side,0,1};
        const Vec Bend=(Pole+Axis*(-Axis.Dot(Pole))).Unit();
        const float Along=(D*D+.44f*.44f-.42f*.42f)/(2*D);
        const Vec Upper=Axis*Along+Bend*std::sqrt(std::max(0.f,.44f*.44f-Along*Along));
        const Vec Lower=Axis*D+Upper*(-1),Hinge=Cross(Upper,Lower).Unit();
        const auto Thigh=Axes::Aim(Upper,Hinge).Put(B,I,Hip,Base);
        const auto Shin=Axes::Aim(Lower,Hinge).Put(B,I+1,Knee,Thigh.Point(Knee));
        const Axes Flat{{1,0,0},{0,1,0},{0,0,1}};
        Flat.Put(B,I+2,Ankle,Shin.Point(Ankle));
        std::memcpy(B+12*(I+3),B+12*(I+2),12*sizeof(float));
    }
}

inline Vec Handle(const Take& V,float S)
{
    const float A=float(V.DoorAngle())*.01745329252f;
    return {-215.f+11.f*std::cos(A)-62.f*std::sin(A),
        S*(76.f-11.f*std::sin(A)-62.f*std::cos(A)),123.f};
}

inline void Hands(const Take& V,const Move& M,float* B)
{
    const auto Body=Get(B,2);
    const auto Ax=Axes::Read(Body);
    const auto Relative=[&](Vec P)->Vec{return {P.Dot(Ax.X),P.Dot(Ax.Y),P.Dot(Ax.Z)};};
    const float Grab=Ease(V.ImpactAge(),0.,.31);
    const float Miss=M.First && !V.Game.Caught ? Ease(V.GripAge(),0.,.24):0.f;
    const float ReachPole=Grab*(1.f-Miss)*(1.f-Ease(M.Stand,.08,.41));
    const float Free=Ease(M.Walk,.4,1.13);
    const float Signal=M.S>0 || !V.Game.Answered ? 0.f:
        Pulse(V.PullAge(),.015,.35,.66,1.05)*(1.f-.22f*Pulse(V.PullAge(),.35,.47,.48,.61));
    const float Swing=.14f*Free*std::sin(float(11.1*M.Walk))*(1.f-Ease(M.Walk,1.74,2.64));
    for (float S:{1.f,-1.f})
    {
        const bool Outside=M.S==S;
        const float Rail=Outside ? ReachPole:0.f;
        const float Support=!Outside && !M.First ? M.Help:0.f;
        const float Toward=Outside && !M.First && M.S>0 ?
            Ease(M.Stand,.36,.95)*(1.f-Ease(M.Walk,.03,.31))*(1.f-.48f*M.Jam):0.f;
        const float Lift=Outside ? 0.f:Signal;
        const Vec Relax{S*.194f,.68f+.072f*Grab+.047f*M.Shock,.345f};
        Vec Palm=Mix(Relax,{S*.252f,.84f,.27f},M.Turn);
        Palm=Mix(Palm,{S*.261f,.81f,S*Swing+.059f},Free);
        Palm=Mix(Palm,{S*.17f,1.17f,.28f},Lift);
        if (Outside) Palm.X-=S*.091f*Pulse(M.Stand,.13,.23,.33,.52);
        Palm=Mix(Palm,{S*.15f,.903f,.795f},Support);
        const Vec Bar=PosadkaFirst::Local(M.Origin(),{-169.f,46.f*M.S,132.f});
        Palm=Mix(Palm,Bar+Vec{-.038f*S,0,.013f},Rail);
        const auto Lever=PosadkaFirst::Local(M.Origin(),Handle(V,M.S));
        Palm=Mix(Palm,Lever+Vec{.057f*S,0,-.021f},Toward);
        const float Grip=Rail+Toward;
        const Vec Forward{-.24f*S,-.46f-.49f*Free,.93f-.71f*Free};
        const Vec Fingers=Mix(Mix(Forward,{.77f*S,.07f,.54f},Rail),{-.51f*S,.1f,1.f},Toward);
        const Vec Back{.51f+.49f*Grip,S*.71f*(1.f-Grip),S*.06f};
        const Vec Shoulder{S*.1803f,1.383f,-.005f};
        const Vec To=Palm+Fingers.Unit()*(-.0575f)+Body.Point(Shoulder)*(-1);
        const float D=std::clamp(std::sqrt(To.Size2()),.164f,.543f);
        const Vec Target=Shoulder+Relative(To.Unit()*D);
        PosadkaReunion::Gesture::Reach(B,S,Target,Relative(Fingers),Relative(Back),1.f,-.74f);
        if (Outside && M.First && V.Game.Caught)
        {
            // Сначала опираемся ладонью, затем охватываем трубу фалангами.
            // До подъёма со скамьи пальцы раскрываются без сдвига запястья.
            const float Close=Ease(V.GripAge(),0.,.2)*Ease(V.ImpactAge(),.29,.49)*
                (1.f-Ease(M.Stand,-.16,.075));
            if (Close<=0.f) continue;
            const int Wrist=S>0 ? 7:11;
            const auto Hand=Get(B,Wrist);
            const auto A=Axes::Read(Hand);
            const auto Fold=[&](int I,Vec Bind,const Transform& Parent,float Angle)
            {
                const float C=std::cos(Angle),Sn=S*std::sin(Angle);
                const Axes Rot{A.X*C+A.Y*Sn,A.Y*C+A.X*(-Sn),A.Z};
                return Rot.BlendFrom(Axes::Read(Get(B,I)),Close).Put(B,I,Bind,Parent.Point(Bind));
            };
            const auto Knuckle=Fold(Wrist+1,{S*.1783f,.723f,-.0027f},Hand,1.68f);
            Fold(S>0 ? 21:22,{S*.1673f,.6914f,-.0081f},Knuckle,2.84f);
        }
    }
}
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Acting;
    const Move M(V,Friend);
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    auto& P=Layer.Posture;
    const float Look=Pulse(M.Stand,.1,.34,.53,1.);
    P.Focus=1.f;P.Turn=.63f*F.Glance+.17f*M.S*Look;
    P.Shoulders=.23f*P.Turn;
    P.Lean=M.S*(.129f*M.Shock+.041f*M.Jam+.022f*std::sin(Clock*4.8f)*(1.f-M.Clear));
    P.Pitch=F.Pitch+.41f*M.Turn*(1.f-M.Clear);
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    Legs(V,M,Bones);
    const float Lean=.153f+.19f*M.Shock+.36f*M.Help+.046f*M.Jam+
        .453f*M.Turn-.537f*M.Clear+.116f*Pulse(M.Stand,.06,.31,.43,.77);
    PosadkaFirst::Bow(Bones,Lean);
    Hands(V,M,Bones);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.42f*F.Glance,-.26f,.26f);
    Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return std::max(Layer.Closed,Pulse(V.ImpactAge(),.035,.076,.133,.23));
}
}
