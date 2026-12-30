// №37. Ось Царёв — Каспер вдоль Y. Утюг за столиком, со стороны окна.
#pragma once
#include "PosadkaWarmRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaWarm
{
inline constexpr PosadkaFirst::Mark Guest{0.f,146.f,0.f,-109.f};
inline PosadkaFirst::Mark Where(bool Friend)
{
    return Friend ? PosadkaFirst::Mark{94.f,-54.f,0.f,145.f}:PosadkaFirst::Mark{0.f,-117.f,0.f,109.f};
}
enum Piece {Kiosk,Bronze,Bill,Marked,Wrap,Tea,Refund,Mic,Total};
inline bool Show(const Take& V,int I)
{
    const bool Done=V.Now==Phase::Read || V.Now==Phase::Review;
    if (I==Bill || I==Marked) return Done==(I==Marked);
    if (I==Refund || I==Mic) return V.Pick==(I==Refund ? 2:3);
    return I>=0 && I<Total;
}
inline PosadkaFirst::Shot Camera(const Take& V)
{
    const double T=std::clamp(V.T/3.,0.,1.),D=T*T*(3.-2.*T);
    switch (V.Now)
    {
    case Phase::Arrival:
        if (V.T<1.15) return {{-452.+91.*D,-14.,176.},{0.,14.,134.},58.,111};
        return {{-118.+8.*D,-48.,156.},{-12.,-109.,158.},45.,112};
    case Phase::Debt:
        return {{-123.+8.*D,70.,153.},{-12.,129.,159.},49.,113};
    case Phase::Choose:
        return {{-344.+11.*D,6.,150.},{2.,14.,141.},62.,114};
    case Phase::Wait:
        if (V.Pick==1) return {{-50.+4.*D,-36.,134.},{-6.,-48.,109.},56.,115};
        if (V.Pick==2) return {{-28.,-25.+3.*D,136.},{-6.,-23.,103.},55.,116};
        return {{-28.+2.*D,-26.,119.},{-6.,-23.,104.1},51.,117};
    case Phase::Miss:
        return {{-56.,-25.,154.},{82.,-50.,160.},44.,118};
    case Phase::Reply:
        return {{-97.,73.-5.*D,159.},{-11.,130.,157.},52.,119};
    case Phase::Sketch:
        return {{-65.+3.*D,-13.+18.*D,119.},{3.,-3.,115.3},58.,120};
    case Phase::Read:
        if (V.T<1.45) return {{-29.,22.,134.},{-5.,21.,103.},55.,121};
        return {{-33.,-12.,153.},{82.,-50.,160.},44.,122};
    default:
        return {{-322.-95.*D,-28.,150.+26.*D},{4.,14.,134.},64.,123};
    }
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(std::min(V.T,12.));
    const bool Say=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const bool Worry=V.Now==Phase::Miss || V.Now==Phase::Debt;
    const bool Look=V.Now==Phase::Wait || V.Now==Phase::Sketch;
    const float Shift=Beat(T,.06f,.19f,.84f,1.28f);
    PosadkaFace::Cue F;
    F.Glance=(Friend ? (V.Now==Phase::Read ? .34f:-.31f):-.15f)+.12f*Shift+
        .024f*std::sin(float(std::fmod(V.Clock,1100.))*3.f);
    F.Pitch=Look ? -.39f:V.Now==Phase::Read ? -.36f*Beat(T,0.f,.18f,.95f,1.48f):-.05f+.061f*Shift;
    F.Brow=(Worry ? -.62f:Look ? -.33f:Say ? .31f:.17f)*Shift;
    F.Squint=.09f+(Worry ? .37f:.11f)*Shift;
    F.Tension=Worry ? .77f:Look ? .48f:.17f;
    F.Smile=V.Now==Phase::Review || (V.Now==Phase::Reply && V.Pick==3) ?
        (Friend ? .39f:.31f)*Beat(T,.18f,.79f,1.35f,2.64f):0.f;
    if (Say) PosadkaFace::Say(F,V.Line(),T-.06f,2.55f);
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const auto F=Face(V,Friend);
    const float Clock=float(std::fmod(V.Clock,1100.)),T=float(std::min(V.T,12.)),S=Friend ? 1.f:-1.f;
    const float Nod=PosadkaFace::Beat(T,.16f,.47f,.54f,.88f);
    const float Signal=PosadkaFace::Beat(T,.1f,.54f,1.14f,1.92f);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=F.Pitch-.084f*Nod;P.Turn=F.Glance*.88f;
    P.Lean+=S*.044f*Signal;P.Shoulders+=S*.1f*Signal;
    Layer.EyeYaw=F.Glance;Layer.EyePitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.05f+.08f*std::max(0.f,-F.Pitch));
    using PosadkaReunion::Gesture::Reach;
    if (V.Now==Phase::Wait && (!Friend || V.Assist))
    {
        const float Tap=V.Assist ? Signal:PosadkaFace::Beat(T,.18f,.53f,.88f,1.19f)
            +(V.Pick==3 ? PosadkaFace::Beat(T,1.77f,2.16f,2.32f,2.56f):0.f);
        Reach(Bones,S,{.22f*S,1.23f,.46f},{.75f*S,.28f,.32f},{0,.82f,-.23f},Tap,.24f);
    }
    else if (V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev))
        Reach(Bones,S,{.25f*S,1.28f,.36f},{.77f*S,.28f,.32f},{0,.82f,-.23f},Signal,.24f);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
