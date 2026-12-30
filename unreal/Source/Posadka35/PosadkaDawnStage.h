// №28. Лампа над кроватью и холодный предрассветный свет из окна.
#pragma once
#include "PosadkaDawn.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstPose.h"
#include "PosadkaGatePose.h"
#include "PosadkaWardPose.h"
namespace PosadkaDawn
{
inline double Ease(double U)
{
    U=std::clamp(U,0.,1.);
    return U*U*(3.-2.*U);
}
inline PosadkaFirst::Shot Camera(const Take& V)
{
    const double T=V.T;
    switch (V.Now)
    {
    case Phase::Knock:
        if (T<1.28) return {{-38.,-12.,120.},{0.,-66.,87.},54.,31};
        return {{-112.,139.-16.*Ease(T/2.5),147.},{-37.,-43.,125.},77.,20};
    case Phase::ParcelShot:
        if (T<1.18) return {{44.+4.*Ease(T/1.18),62.,124.},{110.,49.,83.},44.,21};
        return {{81.,49.,142.-2.*Ease((T-1.18)/1.82)},{110.,46.,87.},40.,22};
    case Phase::Bird:return {{54.+5.*Ease(T/2.5),40.,103.},{104.,14.,89.},64.,23};
    case Phase::Question:return {{-43.+6.*Ease(T/3.),-9.,111.},{0.,-66.,88.},56.,24};
    case Phase::Reply:return {{-23.-5.*Ease(T/3.5),-47.,151.},{-88.,-20.,162.},62.,25};
    case Phase::Ask:return {{-95.,139.,144.},{-36.,-39.,122.},75.,26};
    case Phase::Count:return {{-41.,-7.,118.},{0.,-66.,87.},55.,27};
    case Phase::Answer:
        if (V.Duet() && T<.81) return {{-28.,-26.,137.},{-76.,-18.,128.},69.,32};
        return {{-14.,-49.,152.},{-86.,-20.,160.},64.,28};
    case Phase::Verse:return {{-35.,-9.-6.*Ease(T/3.5),111.},{0.,-66.,89.},57.,29};
    default:return {{-104.,150.,145.},{-36.,-51.,120.},77.,30};
    }
}
inline PosadkaFace::Cue Face(const Take& V,bool Partner)
{
    using PosadkaFace::Beat;
    const float T=float(std::min(V.T,15.));
    const bool Talk=Partner==Friend(V) && *Line(V);
    const float React=Beat(T,.09f,.53f,1.18f,2.39f);
    const float Down=V.Hidden && (V.Now==Phase::Question || V.Now==Phase::Reply) ? React:0.f;
    const float Sigh=V.Now==Phase::Verse ? Beat(T,.1f,.47f,1.17f,3.3f):0.f;
    PosadkaFace::Cue C;
    if (Partner)
    {
        C.Glance=-.13f+.12f*React+.14f*Down;
        C.Pitch=-.19f-.17f*Down;
        C.Brow=-.23f-.33f*Down+.23f*Sigh;
        C.Tension=.36f+.39f*Down+.14f*React-.13f*Sigh;
        C.Squint=.11f+.21f*Down;
    }
    else
    {
        C.Glance=-.09f-.14f*React+.19f*float(V.Now==Phase::Bird);
        C.Pitch=.09f+.08f*React;
        C.Brow=-.16f+.21f*React-.47f*Down;
        C.Squint=.08f+.19f*Down+.48f*float(V.Now==Phase::Knock)*(1.f-float(Ease((T-.52)/1.2)));
        C.Tension=.30f+.26f*React+.23f*Down-.18f*Sigh;
    }
    if (Talk) PosadkaFace::Say(C,Line(V),T-.14f,float(V.Duration())-.31f);
    return C;
}
inline float Pose(const Take& V,bool Partner,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    using PosadkaFace::Beat;
    const float Clock=float(std::fmod(V.Clock,2512.)),T=float(std::min(V.T,15.));
    const auto C=Face(V,Partner);
    if (!Partner)
    {
        const float Turn=-.44f-.19f*Beat(T,.18f,.87f,1.9f,2.48f);
        return PosadkaWard::Pose(7.f,!V.Hurt,Gait,Rig,Bones,&C,Clock,.76f+.12f*Beat(T,0,.6f,1.1f,2.5f),Turn);
    }
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,true,false);
    const float Nod=V.Now==Phase::Answer && V.Duet() ?
        Beat(T,.02f,.18f,.20f,.31f)+Beat(T,.31f,.46f,.48f,.68f):0.f;
    const float Look=V.Now==Phase::Reply ? Beat(T,.03f,.6f,1.0f,2.4f):0.f;
    auto& P=Layer.Posture;
    P.Focus=1;P.Turn=-.12f+.21f*Look;
    P.Pitch=-.28f-.16f*Nod-(V.Hidden ? .15f:-.05f)*Look;
    P.Shoulders=.052f*Look+.02f*Nod;
    Layer.EyePitch=C.Pitch;Layer.EyeYaw=C.Glance;
    Layer.Gaze(Rig,Bones,2.f);
    Gait.Sample(Clock,0,0,0,0,0,2,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,.15f+.05f*Nod+.095f*Look);
    if (V.Now==Phase::Answer && V.Duet())
    {
        const auto Chest=PosadkaReunion::Gesture::Get(Bones,2);
        const auto Wrist=Chest.Point({-.063f,1.339f,.264f-.0446f*Nod});
        PosadkaGate::Fist(Bones,1.f-float(Ease((T-.78)/.94)),Wrist,1.41f,1.f,0.f,0.f);
    }
    return Layer.Closed;
}
}
