// №34. Окно на площадке, ось диалога вдоль подоконника.
// Позиции и объективы в сантиметрах UE. Кисти в локальных метрах P35H.
#pragma once
#include "PosadkaHomeRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaHome
{
inline PosadkaFirst::Mark Where(bool Friend)
{
    return Friend ? PosadkaFirst::Mark{-98.f,53.f,0.f,-49.f}:PosadkaFirst::Mark{-91.f,-48.f,0.f,48.f};
}
inline PosadkaFirst::Shot Camera(const Scene& V)
{
    const double U=std::clamp(V.T/2.3,0.,1.);
    const double Move=U*U*(3.-2.*U);
    switch (V.Now)
    {
    case Phase::Arrival:
        if (V.T<.9) return {{-239.+10.*Move,46.,142.},{-24.,37.,126.},75.,80};
        return {{15.,17.-6.*Move,155.},{-75.,-43.,159.},47.,81};
    case Phase::Reply:
        return {{14.,-14.+9.*Move,152.},{-83.,48.,159.},46.,82};
    case Phase::Keys:
        return {{-44.+5.*Move,-3.,133.},{-15.,0.,105.},57.,83};
    case Phase::Plan:
        return {{16.,-3.+6.*Move,143.},{-74.,0.,148.},86.,84};
    case Phase::Listen:
        if (V.Choice==1) return {{-54.+4.*Move,1.,122.},{5.,0.,115.},53.,85};
        if (V.Choice==2) return {{-61.,93.,138.+4.*Move},{19.,94.,137.},45.,86};
        [[fallthrough]];
    case Phase::Match:
        return {{-37.,30.,132.},{-11.,32.,105.},54.,87};
    case Phase::Miss:
        return {{14.,-16.,158.},{-83.,48.,159.},49.,88};
    case Phase::Report:
        if (V.Choice==1) return {{12.,-16.,151.},{-83.,48.,159.},50.,89};
        return {{13.,18.,153.},{-76.,-43.,159.},47.,90};
    case Phase::Welcome:
        return {{-187.+7.*Move,96.,151.},{20.,143.,141.},44.,91};
    default:
        return {{-226.-12.*Move,19.,151.},{-36.,48.,132.},70.,92};
    }
}
inline PosadkaFace::Cue Face(const Scene& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(std::min(V.T,12.)),S=Friend ? 1.f:-1.f;
    const bool Say=V.Speaker()==(Friend ? Role::Utug:Role::Tsarev);
    const bool Survey=V.Now==Phase::Keys || V.Now==Phase::Match || V.Now==Phase::Listen;
    const bool Happy=V.Now==Phase::Plan || (V.Now==Phase::Report && V.Choice==1);
    const bool Worry=V.Now==Phase::Miss || (V.Choice==3 && V.Now==Phase::Report);
    const float Beat1=Beat(T,.07f,.35f,.89f,1.62f);
    PosadkaFace::Cue F;
    F.Glance=S*(.17f+.19f*Beat1)+(Survey ? -.31f*S:0.f)+.033f*std::sin(float(std::fmod(V.Clock,1100.))*2.8f);
    F.Pitch=Survey ? -.34f:-.02f-.08f*Beat1;
    F.Brow=Worry ? -.46f:Say ? .26f*Beat1:-.15f;
    F.Tension=Worry ? .84f:(Friend ? .54f:.27f)*(1.f-.63f*float(Happy)*Beat1);
    F.Squint=.07f+(Happy ? .29f:Worry ? .27f:.11f)*Beat1;
    F.Smile=Happy ? (Friend ? .37f:.24f)*Beat(T,.2f,.76f,1.33f,2.52f):0.f;
    if (Say) PosadkaFace::Say(F,V.Line(),T-.05f,V.Now==Phase::Listen ? 1.13f:2.04f);
    return F;
}
inline float Pose(const Scene& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const auto F=Face(V,Friend);
    const float Clock=float(std::fmod(V.Clock,1100.)),T=float(std::min(V.T,12.));
    const float S=Friend ? 1.f:-1.f;
    const float Nod=PosadkaFace::Beat(T,.12f,.42f,.48f,.88f);
    const float Hand=PosadkaFace::Beat(T,.12f,.62f,1.16f,1.86f);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;
    P.Pitch=F.Pitch-.09f*Nod;
    P.Turn=F.Glance*.95f+(V.Now==Phase::Welcome || V.Now==Phase::Review ? -.48f:0.f);
    P.Lean+=S*.045f*Hand;
    P.Shoulders+=S*.11f*Hand;
    Layer.EyeYaw=F.Glance;Layer.EyePitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.05f+.11f*std::max(0.f,-F.Pitch));
    using PosadkaReunion::Gesture::Reach;
    if (V.Now==Phase::Keys || (V.Now==Phase::Listen && !Friend))
        Reach(Bones,-S,{-.15f*S,1.21f,.40f},{-.71f*S,.27f,.33f},{0,.89f,-.29f},Hand,.22f);
    else if (V.Speaker()==(Friend ? Role::Utug:Role::Tsarev))
        Reach(Bones,S,{.24f*S,1.23f,.35f},{.77f*S,.24f,.29f},{0,.82f,-.21f},Hand,.24f);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
