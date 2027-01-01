// №86. Порыв ветра, звук защёлки и реакция друзей на звонок.
#pragma once
#include "PosadkaRoofRun.h"
#include "PosadkaRoofProps.h"
#include "PosadkaExpression.h"
#include "PosadkaFirstPose.h"
#include "PosadkaPassenger.h"

namespace PosadkaRoof
{
inline PosadkaFirst::Mark Where(const Take&,bool Friend)
{
    return Friend ? PosadkaFirst::Mark{0.f,-47.f,0.f,9.f}:PosadkaFirst::Mark{0.f,47.f,0.f,0.f};
}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline float KeyTravel(const Take& V)
{
    if (V.Now!=Phase::Listen || V.Hit<0.) return 0.f;
    return PosadkaFace::Beat(float(V.T-V.Hit),.035f,.14f,.32f,.49f);
}
inline Point Touch(const Take& V)
{
    const float Rest=V.Now==Phase::Listen && V.Hit>=0. ?
        1.f-PosadkaFace::Beat(float(V.T-V.Hit),0.f,.045f,.46f,.62f):1.f;
    return {KeyTop.X,KeyTop.Y,KeyTop.Z-.3*KeyTravel(V)+.68*Rest};
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(V.T),A=LocalTime(V),S=Friend ? 1.f:-1.f;
    const float L=T-(Friend ? .15f:0.f);
    const bool Hear=V.Now==Phase::Listen,After=V.Now==Phase::After;
    const float Startle=Hear ? Beat(L,1.04f,1.29f,1.48f,2.12f):
        V.Now==Phase::Entry ? Beat(L,9.82f,10.45f,11.29f,13.25f):
        After ? Beat(L,6.23f,6.71f,7.24f,8.73f):0.f;
    const float Look=V.Now==Phase::Entry ? std::max(Beat(L,.04f,.81f,2.28f,3.2f),Beat(L,11.7f,12.6f,13.4f,14.9f)):
        V.Now==Phase::Source ? Beat(L,3.12f,3.92f,4.8f,5.85f):
        Hear ? Beat(L,.74f,1.28f,1.75f,2.56f):
        After ? Beat(L,8.2f,9.0f,9.8f,11.67f):0.f;
    const float Low=V.Now==Phase::Source ? .53f*Beat(L,0.f,.7f,2.49f,4.7f):
        Hear ? Beat(T,1.85f,2.61f,4.79f,5.37f):
        V.Now==Phase::Entry ? Beat(L,7.2f,7.9f,9.3f,10.7f):0.f;
    const float DoorLook=(After ? Beat(L,1.92f,2.88f,9.2f,10.64f):0.f)*(1.f-Look)*(1.f-Low);
    PosadkaFace::Cue F;
    F.Glance=S*(.126f+.57f*Look)+(Friend ? .29f:.46f)*DoorLook+.028f*std::sin(float(V.Clock)*1.43f);
    F.Pitch=.01f-.43f*Low+.064f*Startle-.035f*Look;
    F.Tension=.57f+.31f*Startle+.076f*Low;
    F.Brow=-.24f-.17f*Low+.8f*Startle;
    F.Squint=.15f+.18f*Low-.12f*Startle;
    F.Downturn=(Friend ? .45f:.18f)+.13f*Startle;
    if (After && !V.Matched)
    {
        // Оба замирают, пока Гоша объясняет лязг.
        const float Still=Beat(L,0.f,.21f,3.28f,6.1f);
        F.Pitch-=.19f*Still;F.Brow+=.64f*Still;F.Tension+=.36f*Still;F.Squint+=.16f*Still;
    }
    if (After && V.Matched && Friend)
    {
        const float Listen=Beat(T,6.17f,6.84f,7.27f,8.86f);
        F.Glance+=.35f*Listen;F.Brow+=.47f*Listen;F.Pitch+=.14f*Listen;
    }
    if (V.Now==Phase::Source && Friend && V.Pick==3)
    {
        // Царёв предупреждает Рому. Утюг опускает взгляд, затем поворачивается к другу.
        const float HearName=Beat(T,7.01f,7.74f,8.02f,9.21f);
        const float Trust=Beat(T,8.34f,9.24f,12.81f,14.81f);
        F.Glance+=.67f*Trust;F.Pitch-=.2f*HearName;
        F.Tension+=.27f*HearName-.37f*Trust;
        F.Brow+=.72f*HearName+.14f*Trust;
        F.Squint+=.10f*Trust;F.Downturn-=.31f*Trust;
    }
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,A-.06f,2.84f);
        F.Jaw=std::min(F.Jaw,.45f);F.Round*=.53f;
    }
    return F;
}

inline float Grip(const Take& V)
{
    if (V.Now==Phase::Listen) return PosadkaFace::Ramp(float(V.T),1.25f,2.80f);
    return V.Now==Phase::After ? 1.f-PosadkaFace::Ramp(float(V.T),.12f,1.75f):0.f;
}
inline void Slide(const Take& V,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    using PosadkaRig::Vec;
    const float W=Grip(V);
    if (W<=0.f) return;
    const auto Chest=Get(Bones,2);
    const auto Ax=Axes::Read(Chest);
    const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
    const auto D=Touch(V);
    const Vec Rest=Get(Bones,7).Point({.1803f,.838f,-.005f});
    const float Lift=PosadkaFace::Ramp(W,0.f,.42f),Move=PosadkaFace::Ramp(W,.42f,1.f);
    // Рука обходит кромку шкафа и ложится на фиксатор.
    const auto Goal=PosadkaFirst::Local(Where(V,false),{float(D.X)-17.36f,float(D.Y)-1.44f,float(D.Z)+9.4f});
    const Vec Target=Rest*(1.f-Lift)+Vec{.206f,1.183f,.136f}*(Lift-Move)+Goal*Move;
    Reach(Bones,1.f,Local(Target+Chest.Point({})*(-1)),Local({.09f*Lift,-1.f+.79f*Lift,Lift}),
          Local({1.f-.975f*Move,Move,0.f}),PosadkaFace::Ramp(W,0.f,.19f),-.61f+.32f*Move);
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    using PosadkaReunion::Gesture::Reach;
    const float T=float(V.T),Clock=float(std::fmod(V.Clock,2512.));
    const auto F=Face(V,Friend);
    const float Talk=Speaking(V,Friend) ? Beat(LocalTime(V),.07f,.83f,1.45f,2.77f):0.f;
    const float Front=V.Now==Phase::Entry ? Beat(T,3.34f,4.31f,4.98f,5.89f):0.f;
    const float Stop=V.Now==Phase::Entry ? Beat(T,11.81f,12.83f,14.04f,15.10f):
        V.Now==Phase::Source && V.Pick==3 ? Beat(T,10.1f,11.27f,12.46f,14.3f):0.f;
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.91f*F.Glance;P.Pitch=F.Pitch;
    P.Shoulders=.17f*F.Glance+(Friend ? .12f*Stop:-.07f*Grip(V));
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.04f+.03f*Talk+(Friend ? .033f*Stop:.16f*Grip(V)));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    // При взмахе из покоя пальцы сначала поднимаются у корпуса.
    // Прямой переход к цели проводит их через ближнюю стенку стойки.
    const auto Gesture=[&](float Side,PosadkaRig::Vec Target,PosadkaRig::Vec Fingers,
                          PosadkaRig::Vec Back,float Weight,float Pole)
    {
        if (Weight<=0.f) return;
        Reach(Bones,Side,{Side*.245f,1.15f,.081f},{Side*.16f,-.62f,.76f},{Side,.0f,-.15f},
              PosadkaFace::Ramp(Weight,0.f,.67f),-.59f);
        Reach(Bones,Side,Target,Fingers,Back,PosadkaFace::Ramp(Weight,.37f,1.f),Pole);
    };
    if (Friend)
    {
        Gesture(-1.f,{-.262f,1.295f,.213f},{-.37f,.52f,.82f},{-.51f,.35f,-.75f},
              std::max(Stop,.69f*Talk),-.45f);
    }
    else
    {
        Slide(V,Bones);
        Gesture(-1.f,{-.215f,1.248f,.191f},{.42f,.24f,.88f},{.76f,-.34f,-.36f},
              .82f*Talk*(1.f-Front),-.42f);
        if (Front>0.f)
            Gesture(1.f,{.261f,1.213f,.216f},{.39f,-.19f,.81f},{.32f,.72f,.12f},Front,-.24f);
    }
    Layer.Clock=0.f;Layer.EyeYaw=.22f*F.Glance;Layer.EyePitch=.28f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
