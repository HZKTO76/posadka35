// №66. По ту сторону стола остаётся только голос Антона. Склейки
// с предметами передают взгляд Утюга, слева номер, справа переноска.
#pragma once
#include "PosadkaScoreProps.h"
#include "PosadkaContractStage.h"

namespace PosadkaScore
{
using PosadkaFirst::Shot;
inline PosadkaFirst::Mark Where(const Take&,bool Friend){return PosadkaContract::Where(Friend);}
namespace Acting
{
inline float Local(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline bool Speaking(const Take& V){return V.Audible() && V.Say().Actor==Voice::Utug;}
inline float Down(const Take& V,float Delay)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)-Delay;
    switch (V.Now)
    {
    case Phase::Entry:return PosadkaFace::Ramp(T,7.33f,8.11f);
    case Phase::Desk:case Phase::Sweep:case Phase::Choose:return 1.f;
    case Phase::Pass:return 1.f-Beat(T,2.08f,2.87f,4.54f,5.67f);
    case Phase::Joint:return 1.f-PosadkaFace::Ramp(T,4.11f,5.21f);
    case Phase::Miss:return 1.f-Beat(T,.22f,.71f,1.38f,2.21f);
    case Phase::Plan:return .37f*Beat(T,.46f,1.11f,1.82f,2.71f)+PosadkaFace::Ramp(T,8.09f,9.31f);
    case Phase::Answer:
        if (V.Pick==1) return 1.f-.65f*Beat(T,4.81f,5.62f,6.52f,7.61f);
        return 1.f-Beat(T,.12f,.81f,4.19f,5.28f)-.78f*PosadkaFace::Ramp(T,6.41f,7.5f);
    case Phase::Review:return V.Pick==1 ? 1.f:.22f;
    default:return 0.f;
    }
}
inline float Look(const Take& V,float Delay)
{
    const float D=Down(V,Delay);
    const bool Phone=V.Now>=Phase::Plan;
    const float Aim=Phone ? .12f:V.Now==Phase::Pass ? -.81f:V.Now==Phase::Sweep ?
        -.41f+.009f*float(Handle(V).Y):-.48f;
    return -.41f+D*(Aim+.41f);
}
inline float Hold(const Take& V)
{
    if (V.Now==Phase::Sweep)
        return PosadkaFace::Ramp(float(V.T),.02f,.74f)*
            (V.Hit ? 1.f:1.f-PosadkaFace::Ramp(float(V.T),4.03f,4.79f));
    if (V.Now==Phase::Joint) return 1.f-PosadkaFace::Ramp(float(V.T),1.45f,2.24f);
    return 0.f;
}
// Левая кисть ложится на рифлёную ручку до отрыва переноски от
// стола. Привязка в координатах помещения переживает наклон груди.
inline void Grasp(const Take& V,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const float W=Hold(V);
    if (W<=0.f) return;
    const auto P=Handle(V);
    const auto Chest=Get(Bones,2);
    const auto Ax=Axes::Read(Chest);
    const auto LocalAxis=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
    constexpr Vec Bind{.1803f,.838f,-.005f};
    const Vec Start=Get(Bones,7).Point(Bind);
    const Vec Peak{.211f,1.38f,.102f};
    constexpr float K=.70710678f;
    const Vec Along{-K,0,K};
    const Vec Goal=Vec{float(46.-P.Y)*.01f,float(P.Z+8.04)*.01f,float(P.X)*.01f}+Along*(-.086f)+Vec{K,0,K}*.011f;
    const float A=1.f-W;
    const Vec Wrist=Start*(A*A)+Peak*(2.f*A*W)+Goal*(W*W);
    const Vec Tips=Vec{0,-1,0}*(A*A)+Vec{0,-.12f,1.f}*(2.f*A*W)+(Along+Vec{0,-.196f,0})*(W*W);
    const float Curl=PosadkaFace::Ramp(W,.72f,1.f);
    Reach(Bones,1.f,LocalAxis(Wrist+Chest.Point({})*(-1)),LocalAxis(Tips),LocalAxis({A,W,0.f}),
        PosadkaFace::Ramp(W,0.f,.18f),-.47f+.51f*W);
    if (Curl>0.f)
    {
        const Vec Root{.1783f,.723f,-.0027f},Tip{.1673f,.6914f,-.0081f};
        const Axes Fold=Axes::Aim(Along*.69f+Vec{0,-.81f,0},Along),Under=Axes::Aim(Along*.46f+Vec{0,-1,0},Along);
        const auto First=Fold.BlendFrom(Axes::Read(Get(Bones,8)),Curl).Put(Bones,8,Root,Get(Bones,7).Point(Root));
        Under.BlendFrom(Axes::Read(Get(Bones,21)),Curl).Put(Bones,21,Tip,First.Point(Tip));
        constexpr Vec Thumb{.1463f,.7826f,.0413f};
        Axes::Aim(Along*.41f+Vec{0,-1,0},Along).BlendFrom(Axes::Read(Get(Bones,23)),Curl).Put(Bones,23,Thumb,Get(Bones,7).Point(Thumb));
    }
}
}

inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const double U=Ramp(Acting::Local(V),0.f,2.4f);
    const auto Close=[&](int Cut,double Fov)
    {
        return Shot{{111.-12.*U,11.+5.*U,158.+5.*U},{9.,41.,159.},Fov,Cut};
    };
    const auto Side=[&](int Cut)
    {
        return Shot{{119.-11.*U,-56.+8.*U,138.+6.*U},{13.,37.,145.},51.,Cut};
    };
    const auto Badge=[&](int Cut)
    {
        return Shot{{42.+U,-37.1,132.-3.*U},{53.,-36.,96.25},51.,Cut};
    };
    const auto Macro=[](int Cut,double K)
    {
        return Shot{{40.+K,-5.+1.5*K,124.-1.5*K},{51.,.77,101.},44.,Cut};
    };
    const auto Phone=[](int Cut,double K)
    {
        return Shot{{26.-1.*K,54.+K,119.-1.3*K},{46.,66.,97.},62.,Cut};
    };
    const int I=V.Part();
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{182.-26.*U,-77.+21.*U,166.-8.*U},{9.,22.,133.},62.,480};
        if (I==1) return Side(481);
        if (I==2) return Close(482,43.);
        return {{-8.+11.*U,-6.,183.-9.*U},{57.,2.,99.},54.,483};
    case Phase::Desk:return {{3.,3.,193.},{55.,3.,98.},52.,484};
    case Phase::Pass:
        if (!I) return Badge(485);
        if (I==1) return Close(486,41.);
        return {{34.+4.*U,-23.,111.},{53.,-35.5,96.21},56.,487};
    case Phase::Sweep:
        if (V.T<1.31)
            return {{19.,-7.+4.*U,153.},{54.,39.,103.+9.*U},52.,488};
        if (V.T<3.02 || !V.Hit)
            return {{26.,-6.,134.},{51.,.51,101.},48.-3.*Ramp(float(V.T),1.31f,3.f),489};
        return Macro(490,Ramp(float(V.T),3.02f,4.8f));
    case Phase::Miss:return Close(491,44.);
    case Phase::Joint:
        if (!I) return {{39.+3.*U,-13.,118.},{50.7,.72,101.},48.,492};
        if (I==1) return {{15.+4.*U,-9.+3.*U,148.-3.*U},{54.,-1.,99.},53.,493};
        return Close(494,42.);
    case Phase::Plan:
        if (!I) return Side(495);
        if (I==1) return Close(496,39.);
        if (I==2) return Badge(497);
        return {{106.-6.*U,-11.+6.*U,155.},{7.,43.,158.},43.,498};
    case Phase::Choose:return Phone(499,0.);
    case Phase::Answer:
        if (!I) return Close(500,44.);
        if (I==1) return Phone(501,U);
        if (I==2) return Close(502,40.);
        return V.Pick==1 ? Shot{{34.,65.,122.-2.*U},{46.,66.,97.},45.,503}:Side(504);
    default:return {{169.,-62.,155.},{16.,21.,132.},58.,505};
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using namespace Acting;
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    if (!Friend) return F;
    const float T=Local(V),D=float(V.T),Read=Down(V,0.f);
    const float Stress=Beat(T,.06f,.64f,1.41f,2.32f);
    const float Query=V.Now==Phase::Pass ? Beat(D,2.38f,2.83f,3.38f,4.23f):
        V.Now==Phase::Plan ? Beat(D,2.46f,2.92f,3.11f,3.92f):0.f;
    const float Squint=V.Now==Phase::Sweep ? Beat(D,1.39f,2.04f,3.27f,4.61f):
        V.Now==Phase::Answer && V.Pick==2 ? Beat(D,4.15f,4.99f,5.46f,6.71f):0.f;
    F.Glance=Look(V,0.f);F.Pitch=-.49f*Read+.09f*Query-.061f*Stress;
    F.Squint=.157f*Read+.29f*Squint+.131f*Stress;
    F.Tension=.24f+(V.Now==Phase::Plan || V.Now==Phase::Answer ? .43f:.29f)*Stress+.14f*Read+.15f*Squint;
    F.Brow=-.43f*Stress+.87f*Query-.18f*Squint;
    if (Speaking(V))
    {
        PosadkaFace::Say(F,V.Say().Text,T-.04f,2.28f);
        F.Jaw*=.63f;
        if (F.Round<0.f) F.Round*=.35f;
    }
    return F;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
    const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Acting;
    const auto F=Face(V,Friend);
    const float T=Local(V),Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;
    if (Friend)
    {
        P.Turn=Look(V,.118f);
        P.Shoulders=.22f*Look(V,.19f);
        P.Pitch=F.Pitch+.49f*(Down(V,0.f)-Down(V,.117f));
    }
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.028f-.184f*P.Pitch+.049f*Hold(V));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    if (Friend)
    {
        Grasp(V,Bones);
        if (Speaking(V) && Hold(V)<=0.f && V.Now!=Phase::Joint)
            PosadkaContract::Indicate(Bones,V.Now==Phase::Answer ? -1.f:1.f,
                PosadkaFace::Beat(T,.12f,.83f,1.21f,2.21f),V.Now==Phase::Answer,
                V.Now==Phase::Pass || V.Now==Phase::Plan);
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.42f*F.Glance+.67f*(F.Glance-P.Turn),-.245f,.245f);
    Layer.EyePitch=.51f*F.Pitch+.49f*(F.Pitch-P.Pitch);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}

inline float Dimmer(const Take& V,int I)
{
    const float K=float(Raised(V));
    if (I==MovingLight)
    {
        const bool Over=V.Now==Phase::Sweep && !V.Hit && (V.Pressed || V.T>2.65);
        return K*(.65f+.35f*PosadkaFace::Beat(float(V.T),2.07f,2.38f,2.49f,2.92f))*
            (Over ? 1.f+3.2f*PosadkaFace::Beat(float(V.T),2.65f,2.89f,3.11f,3.53f):1.f);
    }
    if (I<3) return 1.f-.61f*K;
    if (I==6) return Connected(V) ? 1.f:0.f;
    return 1.f;
}
}
