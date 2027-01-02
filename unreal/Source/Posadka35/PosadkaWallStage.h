// №43. Царёв за трёхканальным пультом, Утюг узнаёт звук своей мастерской.
#pragma once
#include "PosadkaWallRun.h"
#include "PosadkaLetterStage.h"

namespace PosadkaWall
{
using PosadkaMothersYard::Where;
using PosadkaMothersYard::Ease;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
enum Piece {Workshop,Bench,Pad1,Pad2,Pad3,Cursor,FullScreen,ShortScreen,Total};
inline bool Show(const Take& V,int I)
{
    if (I==FullScreen || I==ShortScreen)
        return (V.Now==Phase::Preview || V.Now==Phase::Copy || V.Now==Phase::Walk || V.Now==Phase::Review) &&
               V.Pick==(I==FullScreen ? 1:2);
    if (I==Cursor) return V.Listening() || V.Now==Phase::Preview;
    if (I>=Pad1 && I<=Pad3) return V.Marked(I-Pad1+1) ||
        (V.Listening() && V.Hit && I-Pad1+1==V.Channel);
    return I>=0 && I<Total;
}
inline Point PiecePosition(const Take& V,int I)
{
    if (I==Cursor && V.Now==Phase::Preview)
        return {44.,6.-5.39+10.78*std::min(1.,V.T/4.),101.30};
    if (I==Cursor) return {44.,(V.Channel==2 ? 6.:-28.)-5.39+10.78*std::min(1.,V.T/5.),101.14};
    if (I>=Pad1 && I<=Pad3) return {44.,-69.+8.*(I-Pad2),102.18};
    return {};
}
inline Shot Head(bool Friend,double T)
{
    const double U=Ease(T/2.);
    return Friend ? Shot{{106.-U*9.,21.,164.+U*3.},{0.,55.,160.},46.,204}:
        Shot{{105.-U*12.,-33.,164.+U*2.},{0.,-69.,162.},45.,205};
}
inline Shot Camera(const Take& V)
{
    const double T=V.T;
    switch (V.Now)
    {
    case Phase::Arrival:
        if (!V.Part()) return {{250.-35.*Ease(T/2.),-41.,181.},{-18.,-7.,137.},68.,206};
        return Head(false,T-2.);
    case Phase::Select:return {{13.,-38.,185.},{44.,-37.,100.},79.,207};
    case Phase::Listen:
        if (V.Hit && T>V.Pressed+.86 && V.Channel==3) return Head(false,T-V.Pressed-.86);
        if (T<1.14 && V.Channel==2) return {{92.,152.,168.},{-44.,108.,177.},28.,208};
        if ((V.Hit && T>V.Pressed+.86) || (!V.Hit && T<1.14))
            return {{23.,-11.,154.},{44.,-11.,101.},58.,209};
        return {{29.,-69.,149.},{44.,-69.,102.},53.,210};
    case Phase::Miss:return Head(true,T);
    case Phase::Voices:
        if (!V.Part()) return {{23.,-11.,154.},{44.,-11.,101.},58.,209};
        if (V.Part()==1) return {{123.,-3.,170.},{-50.,-4.,182.},36.,211};
        return Head(V.Part()==3,T-2.*V.Part());
    // Сначала динамик телефона Утюга, затем его реакция на ответ или паузу.
    case Phase::Preview:
        if (!V.Part()) return {{29.,8.,149.},{44.,6.,101.},53.,214};
        return Head(true,T-2.);
    case Phase::Copy:return Head(V.Part()==1,T-2.*V.Part());
    case Phase::Walk:return Head(!V.Part(),V.Part() ? T-1.6:T+2.);
    case Phase::Review:return {{265.,92.,193.},{-17.,-7.,137.},65.,213};
    default:return {{175.,-11.,157.},{1.,-8.,145.},67.,212};
    }
}
inline float LocalTime(const Take& V){return float(V.T-V.Part()*(V.Now==Phase::Walk ? 1.6:2.));}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const float T=LocalTime(V);
    const bool Focus=(V.Now==Phase::Preview && !V.Part()) || V.Listening() || V.Now==Phase::Select || (V.Now==Phase::Voices && V.Part()<2);
    const bool Recognise=(V.Now==Phase::Voices || (V.Now==Phase::Preview && V.Pick==1)) && V.Part()>=1;
    const float React=Beat(T,.07f,.41f,1.11f,1.86f);
    F.Glance=(Friend ? -.48f:.45f)*(Focus ? .24f:.68f+.28f*React);
    F.Pitch=Focus ? -.45f+.06f*React:-.023f-.049f*React;
    F.Brow=React*(Recognise ? .82f:Focus ? -.61f:.31f);
    F.Tension=Recognise ? .85f:Focus ? .63f:Friend ? .43f:.31f;
    F.Squint=.021f+(Recognise ? .087f:.103f)*React;
    if (V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev))
        PosadkaFace::Say(F,V.Line(),T-.04f,V.Now==Phase::Walk ? 1.51f:1.92f);
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0;
    const float Clock=float(std::fmod(V.Clock,1100.)),T=LocalTime(V);
    const auto F=Face(V,Friend);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=F.Pitch;P.Turn=F.Glance;
    P.Lean+=(V.Listening() && V.Hit && !Friend ? .048f*PosadkaFace::Beat(float(V.T-V.Pressed),0.f,.3f,.43f,.73f):0.f)+.032f*PosadkaFace::Beat(T,.08f,.29f,.63f,1.04f);
    Layer.ShotEyes(F.Glance,F.Pitch);
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.038f-.18f*F.Pitch);
    using namespace PosadkaReunion::Gesture;
    const bool Tap=V.Listening() && V.Hit && !Friend;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    if (Tap || Talk)
    {
        const auto Chest=Get(Bones,2);
        const auto Ax=Axes::Read(Chest);
        const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
        const float Side=Friend ? 1.f:-1.f;
        const auto Rest=Get(Bones,Friend ? 7:11).Point({Side*.1803f,.838f,-.005f});
        // В режиме помощи не держать руку навесу всё время ожидания.
        // Время отсчитывается от нажатия даже после длинной паузы.
        const int Index=V.Channel-1;
        const float Rel=float(V.T-V.Pressed)-.34f;
        const float W=Tap ? PosadkaFace::Beat(Rel,-.34f,-.035f,.08f,.405f):
            PosadkaFace::Beat(T,.13f,.45f,.94f,1.51f);
        const float Up=float(Ease(W/.49f)),U=float(Ease((W-.49f)/.51f));
        const Vec Via{Side*.218f,1.285f,.126f};
        const Vec Wrist=Tap ? Vec{float(1-Index)*.08f+Side*.02f,1.0975f,.312f}:Vec{Side*.19f,1.32f,.254f};
        const auto Q=Rest*(1.f-Up)+Via*(Up-U)+Wrist*U;
        Reach(Bones,Side,Local(Q+Chest.Point({})*(-1)),Local({0,-1.f+.85f*Up,Up}),Local({1,0,0}),
            float(Ease(W/.13f)),-.56f+.74f*U);
    }
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
