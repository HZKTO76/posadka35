// Гараж БПАН. У верстака Царёв слева, Утюг остаётся рядом с инструментом.
// Камеры и точки контакта в сантиметрах UE, анимация в метрах рига.
#pragma once
#include "PosadkaAdvanceProps.h"
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"
#include "PosadkaBenchHand.h"

namespace PosadkaAdvance
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,Friend ? 50.f:-50.f,0.f,0.f};}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-2.*V.Part(),0.,2.));}
inline Shot Camera(const Take& V)
{
    const double U=PosadkaFace::Ramp(LocalTime(V),0.f,2.f);
    const int I=V.Part();
    const auto Close=[&](bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{106.-9.*U,-24.*S,162.+4.*U},{5.,45.*S,156.},43.,Friend ? 305:306};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{212.-17.*U,-48.+23.*U,159.},{5.,0.,146.},63.,304};
        return Close(I==2);
    case Phase::Bench:
        return {{32.,0.,192.},{68.,0.,96.},65.,307};
    case Phase::Inspect:
        if (I) return Close(V.Item==1);
        if (V.Item==1) return {{44.+6.*U,-54.+6.*U,171.},{67.,-32.,105.},51.,308};
        return {{41.+6.*U,53.-6.*U,164.},{65.,32.,97.},51.,309};
    case Phase::Choose:return {{139.,-12.,189.},{32.,0.,122.},72.,310};
    case Phase::Tune:return {{32.,0.,159.},{57.,0.,99.},46.,311};
    case Phase::Trial:
        if (!I) return {{42.,9.-7.*U,152.},{56.,0.,99.},50.,312};
        return Close(V.Gain!=V.Need());
    case Phase::Live:
        if (!I) return {{33.+8.*U,0.,173.},{61.,0.,101.},61.,313};
        if (I==1) return Close(V.Speaker()==Voice::Utug);
        return {{177.-10.*U,17.,151.},{9.,0.,149.},63.,314};
    case Phase::Answer:
        if (V.T<3.8) return Close(I==1);
        // Переход на бланк опережает реплику. Время крупного плана непрерывно сквозь смену говорящего.
        return {{33.+6.*PosadkaFace::Ramp(float(V.T),3.8f,6.f),V.Pick==1 ? -47.:47.,160.},
            {45.,V.Pick==1 ? -32.:32.,92.},51.,315};
    case Phase::Review:
        // Та же камера для трёх исходов. Оба края стола и квитанция остаются в кадре.
        if (!I) return {{45.+5.*U,0.,258.-6.*U},{78.,0.,100.},71.,316};
        return {{193.+18.*U,38.-28.*U,148.},{11.,0.,150.},61.,317};
    default:return {{211.,0.,154.},{10.,0.,146.},63.,304};
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const float T=LocalTime(V),D=float(V.T),S=Friend ? -1.f:1.f;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float W=Beat(T,.03f,.42f,1.39f,1.95f);
    const float Meet=V.Now==Phase::Answer ? Beat(D,.09f,.71f,3.41f,4.21f):
        V.Now==Phase::Inspect ? Beat(D,1.61f,2.21f,3.28f,3.96f):
        V.Now==Phase::Live || V.Now==Phase::Entry ? Beat(D,1.43f,2.13f,4.89f,5.92f):
        V.Now==Phase::Review ? Beat(D,1.51f,2.13f,3.31f,3.98f):0.f;
    const float Desk=V.Now==Phase::Trial || V.Now==Phase::Tune ? .64f:.32f;
    F.Glance=S*(Desk+(.99f-Desk)*Meet);
    F.Pitch=-.52f*(1.f-Meet);
    const bool Risk=V.Pick==2 || (V.Solo && V.Now==Phase::Entry);
    F.Tension=(Risk ? .68f:.22f)*W;
    F.Brow=Risk && Friend ? -.67f*Meet:.3f*W;
    F.Squint=Risk ? .25f*Meet:.08f*W;
    if (V.Now==Phase::Live) F.Smile=(Friend ? .57f:.42f)*Meet;
    if (V.Now==Phase::Entry && V.Sorry && Friend) F.Smile=.25f*Beat(D,4.1f,4.9f,5.2f,5.97f);
    if (V.Now==Phase::Trial && V.Gain>V.Need())
    {
        const float Flinch=Beat(D,.32f,.56f,.71f,1.51f);
        F.Squint+=.48f*Flinch; F.Pitch+=.23f*Flinch;
    }
    if (Talk)
    {
        F.Pitch-=.075f*Beat(T,.44f,.71f,.78f,1.f);
        PosadkaFace::Say(F,V.Line(),T-.05f,1.82f);
    }
    return F;
}

inline float Press(const Take& V,bool Friend)
{
    if (V.Now==Phase::Inspect && (V.Item==2)==Friend)
        return PosadkaFace::Beat(float(V.T),.02f,.64f,1.54f,2.2f);
    if (V.Now==Phase::Trial && !Friend)
        return PosadkaFace::Beat(float(V.T),.01f,.58f,.92f,1.66f);
    return 0.f;
}
inline PosadkaRig::Vec Target(const Take& V,bool Friend)
{
    if (V.Now==Phase::Trial) return {-.50f,1.015f,.49f};
    return Friend ? PosadkaRig::Vec{.18f,.99f,.53f}:PosadkaRig::Vec{-.18f,1.055f,.56f};
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    const float K=Press(V,Friend);
    auto& P=Layer.Posture;
    P.Focus=1.f; P.Turn=F.Glance; P.Shoulders=F.Glance*(.36f-.27f*K);
    P.Pitch=F.Pitch+.09f*K;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.035f-.17f*F.Pitch+.11f*K);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float T=LocalTime(V);
    const float Speak=Talk && V.Now!=Phase::Inspect ? PosadkaFace::Beat(T,.04f,.67f,1.09f,1.91f):0.f;
    const float Pull=Friend && V.Now==Phase::Answer && V.Pick==2 ? PosadkaFace::Beat(float(V.T),.63f,1.41f,3.32f,3.94f):0.f;
    PosadkaBenchHand::Hand(Friend,Bones,K,Target(V,Friend),T,Speak,Pull);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.44f*F.Glance,-.245f,.245f);
    Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
