// №42. Калитка, разговор во дворе, письмо. См UE.
#pragma once
#include "PosadkaLetterRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaMothersYard
{
using PosadkaFirst::Mark;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
enum Piece {Yard,Table,Leaf,Axle,Mail,Spare,Stamp,Total};
inline Mark Where(bool Friend){return {0.f,Friend ? 55.f:-69.f,0.f,0.f};}
inline double Ease(double U){U=std::clamp(U,0.,1.);return U*U*(3.-2.*U);}
inline double Motion(const Take& V)
{
    return V.Hit ? Ease((V.T-V.Pressed-.23)/.24):0.;
}
inline double Height(const Take& V){return 4.2*((V.Done ? 1.:Motion(V))-1.);}
inline double Drive(const Take& V){return V.Done==2 ? 1.:V.Now==Phase::Pin ? Motion(V):0.;}
inline double Swing(const Take& V)
{
    const double Open=V.Now==Phase::Open ? 1.-Ease(V.T/1.31):V.Done<2 ? 1.:0.;
    return -13.*Open;
}
inline bool Show(const Take& V,int I)
{
    if (I==Spare) return (V.Now==Phase::Key && V.T>=.76) || V.Now==Phase::Leave || V.Now==Phase::Review;
    if (I==Stamp) return V.Fire && V.Pick==3;
    return I>=0 && I<Total;
}
inline Point PiecePosition(const Take& V,int I)
{
    if (I==Leaf) return {36.,34.,Height(V)};
    if (I==Axle) return {36.,34.,114.2-5.8*Drive(V)};
    if (I==Mail || I==Stamp) return {47.,-18.,100.05};
    if (I==Spare) return {44.,-42.,100.06};
    return {};
}
inline Shot Portrait(bool Friend,double T)
{
    const double D=Ease(T/2.);
    return Friend ? Shot{{116.-10.*D,5.,163.+3.*D},{0.,55.,160.},49.,194}:
        Shot{{122.-12.*D,-20.,164.},{0.,-69.,161.},49.,195};
}
inline Shot Camera(const Take& V)
{
    const double T=V.T,U=Ease(T/2.);
    switch (V.Now)
    {
    case Phase::Arrival:return !V.Part() ? Shot{{335.-U*33.,-104.+U*47.,190.},{-107.,-2.,129.},64.,193}:Portrait(true,T-2.);
    case Phase::Lift:return {{4.,102.,104.},{31.,67.,96.+Height(V)},57.,196};
    case Phase::Pin:return {{8.,-4.,127.},{35.,34.,115.},60.,197};
    case Phase::Miss:return {{-95.,-29.,153.},{-220.,0.,124.},57.,198};
    case Phase::Open:return !V.Part() ? Shot{{261.,-106.,185.},{34.,22.,129.},66.,199}:Portrait(true,T-1.6);
    case Phase::Ask:return {{-72.-U*9.,-50.,137.},{-220.,0.,133.},56.,200};
    case Phase::Talk:
        if (V.Pick==3 && !V.Part()) return {{21.,-23.,146.-5.*U},{47.,-18.,100.},59.,201};
        if (V.Speaker()==Voice::Mother)
            return {{21.,-22.,139.},{47.,-18.,100.},59.,201};
        return Portrait(true,V.Pick==3 ? .5*(T-2.):T-2.*V.Part());
    case Phase::Key:
        if (T<.76) return Portrait(true,V.Pick==3 ? T:2.+T);
        if (!V.Part()) return {{12.,-31.,143.},{44.,-32.,100.},61.,202};
        return Portrait(V.Speaker()!=Voice::Tsarev,T-2.);
    case Phase::Leave:
        if (V.Part()) return Portrait(false,T-1.6);
        return Portrait(true,V.Fire && V.Pick==3 ? T:2.+T);
    default:return {{257.,-75.,169.},{-38.,-4.,132.},60.,203};
    }
}
inline float LocalTime(const Take& V)
{
    return float(V.T-V.Part()*((V.Now==Phase::Open || V.Now==Phase::Leave) ? 1.6:2.));
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float T=LocalTime(V);
    const bool Letter=V.Now==Phase::Talk && V.Pick==3;
    const float Hesitate=Beat(T,.04f,.43f,1.08f,1.94f);
    PosadkaFace::Cue F;
    F.Glance=(Friend ? -.62f:.51f)*(Letter ? .35f:V.Fixing() ? .22f:.57f+.29f*Hesitate);
    F.Pitch=V.Fixing() ? -.49f:Letter ? -.46f+.29f*Hesitate:-.035f-.115f*Hesitate;
    F.Brow=(V.Now==Phase::Ask || V.Now==Phase::Key ? .58f:V.Now==Phase::Miss ? -.61f:.19f)*Hesitate;
    F.Tension=V.Fixing() ? .72f:V.Now==Phase::Talk ? (V.Pick==2 ? .92f:.75f):Friend && V.Now!=Phase::Open ? .54f:.1f;
    F.Squint=.1f+.13f*Hesitate;
    if (V.Now==Phase::Open) F.Smile=(Friend ? .27f:.4f)*Beat(float(V.T),.3f,.85f,1.49f,2.96f);
    if (Talk) PosadkaFace::Say(F,V.Line(),T-.04f,(V.Now==Phase::Leave || V.Now==Phase::Open) ? 1.52f:1.9f);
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
    P.Lean+=V.Fixing() && Friend ? .097f:.035f*PosadkaFace::Beat(T,.05f,.35f,.87f,1.57f);
    Layer.EyeYaw=F.Glance;Layer.EyePitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.03f-.15f*F.Pitch);
    using namespace PosadkaReunion::Gesture;
    const bool Work=Friend && V.Fixing() && V.Hit;
    if (Work || V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev))
    {
        const auto Chest=Get(Bones,2);
        const auto Ax=Axes::Read(Chest);
        const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
        const bool Lift=Work && V.Now==Phase::Lift;
        const float Side=Friend && !Lift ? 1.f:-1.f;
        const auto Rest=Get(Bones,Side>0 ? 7:11).Point({Side*.1803f,.838f,-.005f});
        const float W=Work ? PosadkaFace::Beat(float(V.T-V.Pressed),0.f,.225f,.48f,.74f):
            PosadkaFace::Beat(T,.13f,.45f,.91f,1.49f);
        const float Up=float(Ease(W/.49f)),U=float(Ease((W-.49f)/.51f));
        const Vec Via{Side*.21f,1.275f,.11f};
        const Vec Wrist=!Work ? Vec{Side*.195f,1.31f,Friend ? .123f:.183f}:Lift ?
            Vec{-.096f,1.012f+float(Height(V))*.01f,.160f}:
            Vec{.236f,1.275f-float(Drive(V))*.058f,.175f};
        const auto Q=Rest*(1.f-Up)+Via*(Up-U)+Wrist*U;
        Reach(Bones,Side,Local(Q+Chest.Point({})*(-1)),Local({0,-1.f+.85f*Up,Up}),Local({1,0,0}),
            float(Ease(W/.13f)),-.56f+.74f*U);
    }
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
