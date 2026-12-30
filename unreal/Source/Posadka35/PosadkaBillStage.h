// №27. Местные оси X вправо, Y к выходам. Начало у центра каталки.
#pragma once
#include "PosadkaBill.h"
#include "PosadkaBulletinStage.h"
#include "PosadkaWardPush.h"
namespace PosadkaBill
{
using PosadkaFirst::Mark;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
using PosadkaBulletin::Lamp;
inline constexpr Lamp Lamps[]={
    {{0.,107.,281.},.91f,1.f,.93f,1320.f,493.f},
    {{0.,445.,282.},.97f,1.f,.91f,1350.f,440.f},
    {{0.,-230.,282.},1.f,.81f,.62f,1150.f,430.f},
    {{0.,867.,282.},1.f,.82f,.65f,1620.f,490.f},
    {{292.,196.,191.},.32f,.53f,1.f,630.f,406.f}
};
inline float Output(const Take& V,int I)
{
    const auto Base=Lamps[I].Flux;
    if (V.Now!=Phase::Shots) return Base;
    const float T=float(V.T);
    const float Flash=PosadkaFace::Beat(T,0,.032f,.075f,.22f)+PosadkaFace::Beat(T,.28f,.34f,.38f,.49f);
    return I==4 ? Base*(1.f+3.1f*Flash):I==0 ? Base*(1.f-.46f*Flash):Base;
}
inline constexpr Point Satchel{-185.,42.,0.};
inline Point Prop(const Take& V,int I)
{
    if (I==0) return {V.X,V.Y,0.};
    if (I==1) return Satchel;
    const double K=I-2;
    const double Z=.28+77.2*K;
    return {125.,606.+4.*K,Z+(235.-Z)*V.Raise()};
}
inline double Back(const Take& V){return V.Now==Phase::Return ? Ease(V.T/2.45):1.;}
inline Mark Actor(const Take& V)
{
    if (V.Holding()) return {float(V.X),float(V.Y+PosadkaWard::AtHead),0.f,90.f};
    return {-185.f,float(332.-229.*Back(V)),0.f,-90.f};
}
inline Shot Camera(const Take& V)
{
    const double T=V.T,X=V.X,Y=V.Y,L=V.Center();
    switch (V.Now)
    {
    case Phase::Entry: return {{-189.,5.-70.*Ease(T/2.4),146.},{-5.,-72.,125.},61.,0};
    case Phase::Push: return {{59.,Y-291.,218.},{4.,Y-17.,102.},69.,1};
    case Phase::Shots:
        if (T<.4) return {{27.,122.,151.},{327.,205.,176.},56.,2};
        return {{-172.,Y-7.,111.},{0.,Y-72.,90.},71.,3};
    case Phase::Brake: return {{-56.,Y-70.,151.},{0.,Y-134.,153.},53.,4};
    case Phase::Jam: return {{-81.,Y+17.,39.},{-31.,Y+84.,11.},56.,5};
    case Phase::Fork:case Phase::Gate:
        // После промаха каталка ближе к стене. Поднимаем взгляд, чтобы
        // надписи над обоими выходами оставались в кадре 2,4 к 1.
        return {{0.,Y-117.,217.},{0.,610.,131.+.32*std::max(0.,Y-252.)},82.,6};
    case Phase::Run:
        // Камера остаётся за перегородкой, пока Утюг не дойдёт до проёма.
        if (Y<679.) return {{X*.81,Y-261.,246.},{X,Y+44.,91.},71.,7};
        return {{.84*L,1088.,178.},{X,Y-67.,115.},66.,8};
    case Phase::Shelter: return {{L-82.,839.,148.},{X,732.,151.},53.,9};
    case Phase::Return: return {{-83.,7.,107.+35.*Back(V)},{-185.,Actor(V).Y,137.},60.,10};
    case Phase::Bag: return {{-249.+22.*Ease(T/2.8),30.,56.+24.*Ease(T/2.8)},{-185.,42.,7.},59.,11};
    case Phase::Echo: return {{-136.-16.*Ease(T/3.25),13.,148.},{-185.,99.,164.},48.,12};
    default: return {{-42.,-110.,132.},{-183.,91.,119.},68.,13};
    }
}
inline PosadkaFace::Cue Face(const Take& V)
{
    using PosadkaFace::Beat;
    const float T=float(std::min(V.T,12.));
    const float Startle=V.Now==Phase::Shots ? Beat(T,0,.06f,.3f,.77f):0.f;
    PosadkaFace::Cue C;
    C.Pitch=V.Holding() ? -.12f:V.Now==Phase::Bag ? -.38f:-.21f+.23f*Beat(T,.2f,.8f,1.5f,2.7f);
    C.Glance=Startle*.29f+(V.Now==Phase::Run ? std::clamp(float(V.Center()-V.X)*.0015f,-.24f,.24f):-.06f);
    C.Tension=.73f+.25f*Beat(T,.05f,.29f,1.1f,1.62f);
    C.Brow=-.55f-.29f*Startle+.59f*Beat(T,.3f,.81f,1.2f,1.48f);
    C.Squint=.19f+.54f*Startle;
    if (V.Now==Phase::Echo || V.Now==Phase::Return || V.Now==Phase::Brake || (V.Now==Phase::Gate && V.Choice==1))
        PosadkaFace::Say(C,Line(V),T-.08f,V.Now==Phase::Echo ? 3.f:V.Now==Phase::Return ? 2.29f:1.61f);
    return C;
}
inline float Pose(const Take& V,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    const auto C=Face(V);
    const float Clock=float(std::fmod(V.Clock,2048.));
    if (V.Holding())
    {
        const float Jolt=V.Now==Phase::Shots ? PosadkaFace::Beat(float(V.T),0,.09f,.28f,.71f):0.f;
        const PosadkaWard::Motion Move{Clock,float(V.Path),float(std::hypot(V.VX,V.VY)),Jolt,C.Pitch,C.Glance};
        PosadkaWard::Rescue Hands;
        Hands.Pressure=V.Now==Phase::Jam ? V.Pressure:V.Now==Phase::Shots && V.Caught ? 1.:.28;
        Hands.Caught=true;
        return PosadkaWard::Push(Hands,Gait,Rig,Bones,&Move);
    }
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,true,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=C.Pitch;P.Turn=C.Glance;
    Layer.EyePitch=C.Pitch;Layer.EyeYaw=C.Glance;
    Layer.Gaze(Rig,Bones,2.f);
    const float Phase01=std::fmod(float(229.*Back(V))/PosadkaGait::Library::StrideCm(0),1.f);
    const float U=V.Now==Phase::Return ? std::min(1.f,float(V.T/2.45)):1.f;
    Gait.Sample(Clock,Phase01,2.8f*U*(1.f-U),0,0,0,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,V.Now==Phase::Bag ? .43f:.051f);
    return Layer.Closed;
}
}
