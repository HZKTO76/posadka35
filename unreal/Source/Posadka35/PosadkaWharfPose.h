// №83. Сначала взгляд на дверь, затем молчаливый сигнал Утюгу.
#pragma once
#include "PosadkaWharfRun.h"
#include "PosadkaWharfProps.h"
#include "PosadkaExpression.h"
#include "PosadkaFirstPose.h"
#include "PosadkaPassenger.h"

namespace PosadkaWharf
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
inline float OpenDoor(const Take& V)
{
    return V.Now==Phase::Listen ? PosadkaFace::Ramp(float(V.T),.25f,2.70f):
           V.Now==Phase::After || V.Ready() ? 1.f:0.f;
}
inline float DrawDisk(const Take& V)
{
    if (!V.Matched) return 0.f;
    return V.Now==Phase::Listen ? PosadkaFace::Ramp(float(V.T-V.Hit),.03f,.56f):1.f;
}
inline PosadkaFirst::Point DiskPlace(const Take& V)
{
    const double U=DrawDisk(V);
    return {47.-9.*U,28.+9.*U,95.};
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(V.T),A=LocalTime(V),S=Friend ? 1.f:-1.f;
    const float L=T-(Friend ? .15f:0.f);
    const bool Hear=V.Now==Phase::Listen,After=V.Now==Phase::After;
    const float Startle=Hear ? Beat(L,.2f,.48f,1.12f,1.86f):
        After ? Beat(L,12.23f,12.71f,13.24f,14.73f):0.f;
    const float Look=V.Now==Phase::Entry ? Beat(L,.04f,.81f,2.28f,3.2f):
        V.Now==Phase::Source ? Beat(L,3.12f,3.92f,5.3f,6.5f):
        Hear ? Beat(L,.74f,1.28f,1.75f,2.56f):
        After ? Beat(L,13.06f,13.98f,15.08f,16.88f):0.f;
    const float Low=V.Now==Phase::Source && V.Pick!=2 ? Beat(L,.25f,.93f,2.17f,3.62f):
        Hear && !Friend ? Beat(T,1.69f,2.3f,4.49f,5.37f):
        After ? Beat(L,9.31f,10.06f,11.12f,12.08f):0.f;
    const float DoorLook=(After ? 1.f-Beat(L,11.64f,12.44f,16.74f,17.95f):OpenDoor(V))*(1.f-Look)*(1.f-Low);
    PosadkaFace::Cue F;
    F.Glance=S*(.126f+.57f*Look)+(Friend ? .29f:.46f)*DoorLook+.028f*std::sin(float(V.Clock)*1.43f);
    F.Pitch=.01f-.43f*Low+.064f*Startle-.035f*Look;
    F.Tension=.49f+.41f*Startle+.086f*Low;
    F.Brow=-.24f-.17f*Low+.8f*Startle;
    F.Squint=.15f+.18f*Low-.12f*Startle;
    F.Downturn=(Friend ? .44f:.13f)+.13f*Startle;
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,A-.06f,2.84f);
        F.Jaw=std::min(F.Jaw,.45f);F.Round*=.53f;
    }
    return F;
}

inline float Grip(const Take& V)
{
    if (V.Now==Phase::Listen) return PosadkaFace::Ramp(float(V.T),.8f,2.24f);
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
    const auto D=DiskPlace(V);
    const Vec Rest=Get(Bones,7).Point({.1803f,.838f,-.005f});
    const float Lift=PosadkaFace::Ramp(W,0.f,.42f),Move=PosadkaFace::Ramp(W,.42f,1.f);
    // При скольжении две подушечки опираются на этикетку по разные
    // стороны оси диска. Большой палец идёт над сукном сбоку.
    const auto Goal=PosadkaFirst::Local(Where(V,false),{float(D.X)-15.65f,float(D.Y)-1.31f,float(D.Z)+10.39f});
    const Vec Target=Rest*(1.f-Lift)+Vec{.206f,1.183f,.136f}*(Lift-Move)+Goal*Move;
    Reach(Bones,1.f,Local(Target+Chest.Point({})*(-1)),Local({.09f*Lift,-1.f+.79f*Lift,Lift}),
          Local({1.f-.975f*Move,Move,0.f}),PosadkaFace::Ramp(W,0.f,.19f),-.61f+.75f*Move);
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
    const float Front=V.Now==Phase::Source && V.Pick!=2 ? Beat(T,.12f,.83f,1.43f,2.72f):0.f;
    const float Stop=V.Now==Phase::Listen && V.Passed ? PosadkaFace::Ramp(float(V.T-V.PassAt),.02f,.65f):
        V.Now==Phase::After && V.Passed ? 1.f-PosadkaFace::Ramp(T,1.38f,2.69f):0.f;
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
        Gesture(-1.f,{-.29f,1.285f,.241f},{-.37f,.52f,.82f},{-.51f,.35f,-.75f},
              std::max(Stop,.69f*Talk),-.45f);
    }
    else
    {
        Slide(V,Bones);
        Gesture(-1.f,{-.238f,1.21f,.186f},{.42f,.24f,.88f},{.76f,-.34f,-.36f},
              .82f*Talk*(1.f-Front),-.42f);
        if (Front>0.f)
            Gesture(1.f,{.261f,1.213f,.216f},{.39f,-.19f,.81f},{.32f,.72f,.12f},Front,-.24f);
    }
    Layer.Clock=0.f;Layer.EyeYaw=.22f*F.Glance;Layer.EyePitch=.28f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
