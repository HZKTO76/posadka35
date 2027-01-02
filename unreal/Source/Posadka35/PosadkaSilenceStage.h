// №76. Сохраняем ось Царёв — Утюг на встречных планах.
// В паузах герой задерживает взгляд на собеседнике или уходит к пульту.
#pragma once
#include "PosadkaSilenceProps.h"
#include "PosadkaBenchHand.h"

namespace PosadkaSilence
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take&,bool Friend)
{
    return Friend ? Mark{132.f,0.f,0.f,180.f}:Mark{7.f,0.f,0.f,0.f};
}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const int I=V.Part();
    const double K=Ramp(LocalTime(V),0.f,float(Seconds));
    const auto Portrait=[&](bool Friend,int Cut)
    {
        if (Friend) return Shot{{41.+8.*K,68.-7.*K,158.},{118.,0.,157.},48.,Cut};
        return Shot{{100.-8.*K,66.-7.*K,157.},{26.,0.,157.},48.,Cut};
    };
    const auto Keys=[&](int Cut)
    {
        return Shot{{43.+6.*K,41.,142.-4.*K},{56.,48.,100.7},45.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{46.+9.*K,102.-12.*K,136.},{116.,0.,149.},62.,662};
        if (I==1)
        {
            if (V.Towed && V.T<Seconds+1.) return {{210.,90.,127.},{112.,-225.,104.},60.,663};
            return Portrait(false,664);
        }
        return Portrait(true,665);
    case Phase::Listen:return {{51.3,0.,138.},{51.5,0.,105.},87.,666};
    case Phase::Quiet:
        if (!I) return Keys(667);
        return Portrait(I==2,668+I-1);
    case Phase::Choice:return {{70.,184.,157.},{71.,0.,142.},60.,670};
    case Phase::After:
        if (V.Pick==2 && I==1) return {{117.+7.*K,55.-4.*K,132.},{98.+8.*Withdraw(V),19.+5.*Withdraw(V),112.},48.,671};
        if (V.Pick==3 && V.MixWithFather() && V.Mechanic && !I && V.T<1.3)
            return {{68.,54.,142.-5.*K},{71.,46.,100.6},42.,672};
        if (V.Pick==3 && !V.MixWithFather() && I==3) return {{184.+26.*K,-28.,141.},{441.,36.,130.},54.,673};
        return Portrait(Speaking(V,true),674+I);
    default:
    {
        const double Drift=Ramp(float(V.T),0.f,6.f);
        return {{42.-24.*Drift,187.+25.*Drift,157.+11.*Drift},{72.,0.,141.},64.,678};
    }
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    PosadkaFace::Cue F;
    const float T=float(V.T),A=LocalTime(V),S=Friend ? -1.f:1.f;
    const float Breath=float(std::sin(2.36*V.Clock));
    const float Phrase=Speaking(V,Friend) ? Beat(A,0.f,.3f,2.22f,2.75f):0.f;
    const float Sleeve=Friend && V.Hurt && V.Now==Phase::Entry ? Beat(T,0.f,.38f,1.34f,2.44f):0.f;
    const float Cable=Pulling(V) ? Beat(PullTime(V),-.81f,-.21f,.67f,1.83f):0.f;
    float Down=V.Now==Phase::Listen ? .97f:V.Now==Phase::Quiet ? 1.f-Ramp(T,3.32f,4.46f):
        V.Now==Phase::Choice ? .19f:V.Now==Phase::Review ? Ramp(T,.18f,3.f)*.87f:
        V.Now==Phase::After ? Beat(A,.46f,1.f,1.58f,2.4f)*.23f:
        .8f*Beat(T,4.48f,5.12f,6.64f,8.25f);
    if (V.Pick==3 && V.Now==Phase::After && !V.Part() && V.Mechanic && V.MixWithFather())
        Down=std::max(Down,1.f-Ramp(T,1.33f,2.42f));
    Down=std::max({Down,Cable,Sleeve});
    F.Glance=S*(.31f*Down+.18f*Cable+.04f*Breath)-Sleeve*.49f;
    if (V.Now==Phase::Listen) F.Glance=S*(V.Monitor-1)*.38f;
    F.Pitch=-.047f-.76f*Down-.064f*Phrase+.031f*Breath;
    F.Squint=.14f+.21f*Sleeve+.23f*Cable+.05f*Breath;
    F.Tension=.51f+.24f*Phrase+.18f*Sleeve+.15f*Cable;
    F.Brow=-.34f-.24f*Phrase-.20f*Sleeve-.10f*Cable+.06f*Breath;
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,A-.05f,2.67f);
        if (Friend)
        {
            F.Round=std::clamp(.42f*Phrase+.48f*F.Round,0.f,1.f);
            F.Jaw=std::min(F.Jaw,.46f);
        }
    }
    if (Friend)
    {
        F.Tension=std::max(F.Tension,.89f+.11f*Phrase);
        F.Brow-=.12f;
        F.Squint+=.05f;
    }
    return F;
}

// Сохраняем хват и точный контакт фаланг, опуская локоть назад вдоль тела.
inline void LowerElbow(bool Left,bool Pull,float* B)
{
    using namespace PosadkaReunion::Gesture;
    const float S=Left ? 1.f:-1.f;
    const int I=Left ? 5:9;
    const Vec Shoulder{S*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const auto Base=Get(B,2).Point(Shoulder);
    const auto Palm=Axes::Read(Get(B,I+2));
    const Vec To=Get(B,I+2).Point(Wrist)+Base*(-1),Axis=To.Unit(),Pole=Pull ? Palm.Y:Vec{S*.4f,.1f,-1.5f};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float D=std::clamp(std::sqrt(To.Size2()),.0351f,.5449f);
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*D+Upper*(-1),Hinge=Cross(Lower,Upper).Unit();
    const auto Arm=Axes::Aim(Upper,Hinge).Put(B,I,Shoulder,Base);
    Axes::Aim(Lower,Hinge*.48f+Palm.X*.52f).Put(B,I+1,Elbow,Arm.Point(Elbow));
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Ramp;
    using PosadkaFace::Beat;
    const auto F=Face(V,Friend);
    const float T=float(V.T),Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.84f*F.Glance;P.Pitch=F.Pitch;P.Shoulders=.08f*F.Glance;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    const float Work=V.Now==Phase::Listen ? 1.f:V.Now==Phase::Entry ? Ramp(T,7.43f,8.4f):
        V.Now==Phase::Quiet ? 1.f-Ramp(T,.44f,1.62f):0.f;
    const float Grab=Pulling(V) ? Ramp(PullTime(V),-.76f,.03f):0.f;
    PosadkaFirst::Bow(Bones,.085f+(Friend ? .17f*Grab:.115f*Work));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const auto Touch=[&](bool Left,Site Q,float W)
    {
        const auto Goal=PosadkaFirst::Local(Where(V,Friend),{float(Q.X),float(Q.Y),float(Q.Z)});
        PosadkaBenchHand::Hand(Left,Bones,W,Goal,T,0.f,0.f);
        LowerElbow(Left,Friend,Bones);
    };
    if (!Friend)
    {
        for (int Channel:{1,2})
        {
            const auto Key=Place(V,KeyOne+Channel-1),Knob=Place(V,Fader);
            const float D=V.Now==Phase::Listen && V.Monitor==Channel ?
                Beat(T,0.f,.075f,.29f,.42f):0.f;
            const float Slide=Channel!=V.Motor ? 0.f:V.Now==Phase::Quiet ? 1.f:
                V.Monitor==Channel ? Ramp(T,.29f,.53f):V.PreviousMonitor==Channel ? 1.f-Ramp(T,0.f,.23f):0.f;
            const float Arc=4.f*Slide*(1.f-Slide);
            Touch(Channel==1,{Key.X+(Knob.X-Key.X)*Slide,Key.Y*(1.-Slide),
                (Key.Z+1.411+5.*(1.-D))*(1.-Slide)+(Knob.Z+2.801)*Slide+3.7*Arc},Work);
        }
    }
    else
    {
        if (V.Hurt) PosadkaReunion::Gesture::Reach(Bones,-1.f,{-.087f,1.185f,.132f},
            {.83f,-.14f,.04f},{-.28f,.74f,-.16f},1.f,-.59f);
        const float Sleeve=V.Hurt && V.Now==Phase::Entry ? Beat(T,.04f,.69f,1.43f,2.52f):0.f;
        if (Sleeve>0.f) PosadkaReunion::Gesture::Reach(Bones,1.f,{-.063f,1.24f,.244f},
            {-.71f,-.47f,-.40f},{.22f,.71f,-.2f},Sleeve,-.45f);
        if (Grab>0.f)
        {
            const auto Q=Place(V,Plug);
            Touch(true,{Q.X+1.35,Q.Y+9.9,Q.Z+.31},Grab);
            using namespace PosadkaReunion::Gesture;
            const auto Hand=Get(Bones,7);
            const auto P0=Axes::Read(Hand);
            const Vec Knuckle{.1783f,.723f,-.0027f},End{.1673f,.6914f,-.0081f};
            const auto Curl=[&](float K){return Axes::Aim(P0.Y*(-1.f)+P0.X*(-K*Grab),P0.X);};
            const auto Mid=Curl(.44f).Put(Bones,8,Knuckle,Hand.Point(Knuckle));
            Curl(1.42f).Put(Bones,21,End,Mid.Point(End));
            const Vec Thumb{.1463f,.7826f,.0413f};
            const float Swing=.132f*Grab,C=std::cos(Swing),S=std::sin(Swing);
            Axes{P0.X,P0.Y*C+P0.Z*S,P0.Z*C+P0.Y*(-S)}.Put(Bones,23,Thumb,Hand.Point(Thumb));
        }
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=.54f*F.Glance;
    Layer.EyePitch=.54f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
