// №26. Вики смотрит из-за раздачи. На стойке три чека, горячий чай
// едет к кромке. Верх столешницы кафе находится на отметке 105 см.
#pragma once
#include "PosadkaShift.h"
#include "PosadkaBulletinStage.h"

namespace PosadkaShift
{
using PosadkaFirst::Mark;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
using PosadkaBulletin::Ease;
inline constexpr Mark Partner{-37.f,9.f,0.f,0.f};
struct Item {Point P;double Yaw,Pitch;bool Visible;};
inline double Lane(int I){return -20.+14.*I;}
inline double Turn(const Take& S)
{
    if (S.Choice==2) return 0.;
    if (S.Now==Phase::Review) return 1.;
    return S.Now==Phase::Address ? Ease((S.T-.36)/.85):0.;
}
inline Item Placement(const Take& S,int I)
{
    if (I<3)
    {
        const double U=I==1 ? Turn(S):0.;
        const double Arc=std::sin(3.141592653589793*U);
        return {{12.+3.*U,Lane(I),105.05+8.8*Arc+.39*U},0.,180.*U,true};
    }
    double X=46.,Z=105.05,Pitch=0.;
    if (S.Now==Phase::Slide)
    {
        X-=30.*S.T;
        if (S.Caught && S.T>1.25)
        {
            // Подстаканник доходит до пальцев, за два сантиметра гасим скорость.
            const double Dt=std::min(S.T-1.25,.1);
            X=8.5-30.*Dt+150.*Dt*Dt;
        }
    }
    else if (S.Now==Phase::Spill)
    {
        // Когда опора потеряна, вращение вокруг переднего края сменяется падением.
        const double Dt=std::max(0.,S.T-1./30.);
        X=1.-30.*S.T;
        Pitch=std::min(116.,415.*Dt);
        Z+=4.*std::sin(Pitch*.017453292519943)-490.5*std::pow(std::max(0.,Dt-.14),2);
        if (Z<12.) return {{-18.,20.,12.},0.,Pitch,false};
    }
    else if (S.Now>Phase::Slide)
    {
        if (!S.Caught) return {{-18.,20.,12.},0.,0.,false};
        X=7.;
    }
    return {{X,20.,Z},0.,Pitch,true};
}
inline float Output(const Take& S,int I)
{
    const auto Flux=PosadkaBulletin::Lamps[I].Flux;
    if (I==3) return Flux*.31f;
    if (I==4) return Flux*1.24f;
    return Flux*(S.Now==Phase::Address && S.Choice!=2 ? 1.16f:1.f);
}
inline Shot Camera(const Take& S)
{
    switch (S.Now)
    {
    case Phase::Greeting:return {{107.,-38.+14.*Ease(S.T/3.),152.},{-28.,6.,156.},42.,0};
    case Phase::Search:return {{5.3,-6.,166.},{10.5,-6.,104.},60.,1};
    case Phase::Inspect:return {{6.5,Lane(S.Selected),149.},{10.5,Lane(S.Selected),105.},55.,2};
    case Phase::Slide:return {{19.,-38.,137.},{23.-11.*Ease(S.T/1.5),20.,111.},57.,3};
    case Phase::Catch:return {{55.,-36.+12.*Ease(S.T/2.3),148.},{-30.,9.,159.},41.,4};
    case Phase::Spill:return {{-6.,-29.,135.},{-3.,20.,104.-14.*Ease(S.T/.38)},55.,5};
    case Phase::Dispute:return {{76.,60.,153.},{-33.,9.,156.},42.,6};
    case Phase::Decide:return {{125.,-26.,159.},{-24.,13.,149.},45.,7};
    case Phase::Reply:return {{56.,-28.-9.*Ease(S.T/3.),157.},{-31.,8.,159.},42.,8};
    case Phase::Address:
        // Пока за раздачей переворачивают чек, удерживаем реакцию Утюга.
        if (S.Choice==2 || S.T<1.25) return {{65.,48.,151.},{-31.,6.,151.},42.,9};
        return {{-2.,-6.,157.-7.*Ease(S.T/2.)},{12.,-6.,106.},57.,10};
    default:return {{-111.,-99.,147.},{-12.,6.,128.},54.,11};
    }
}
inline bool Talking(const Take& S)
{
    return S.Now==Phase::Catch || S.Now==Phase::Spill || S.Now==Phase::Reply;
}
inline PosadkaFace::Cue Face(const Take& S)
{
    const float T=float(std::min(S.T,10.));
    const bool Down=S.Now==Phase::Search || S.Now==Phase::Inspect || S.Now==Phase::Slide ||
        S.Now==Phase::Spill || (S.Now==Phase::Address && S.Choice!=2);
    const bool Angry=S.Now==Phase::Reply && S.Choice==2;
    const float Look=PosadkaFace::Beat(T,.12f,.39f,1.15f,1.7f);
    PosadkaFace::Cue C;
    C.Pitch=Down ? -.25f:.018f-.075f*Look;
    C.Glance=S.Now==Phase::Dispute ? .17f:Down ? float(Lane(S.Selected))*.006f:-.07f+.11f*Look;
    C.Tension=Angry ? 1.f:.8f+.16f*Look;
    C.Brow=Angry ? -.83f:Down ? -.47f:-.23f+.51f*Look;
    C.Squint=.12f+(Angry ? .3f:.15f*Look);
    if (Talking(S)) PosadkaFace::Say(C,Line(S),T-.1f,S.Now==Phase::Reply ? 2.8f:2.05f);
    return C;
}
inline Point Finger(const Take& S)
{
    const double T=S.T;
    if (S.Now==Phase::Search)
    {
        const double W=Ease(T/.25);
        return {5.,Lane(S.Previous)*(1.-W)+W*Lane(S.Selected),108.1+1.6*std::sin(W*3.14159265359)};
    }
    if (S.Now==Phase::Inspect)
        return {5.,Lane(S.Selected),108.1-2.9*PosadkaFace::Beat(float(T),.06f,.30f,.89f,1.25f)};
    if (S.Now==Phase::Slide)
    {
        const double U=Ease(T/.65);
        const double W=S.Caught ? Ease((T-1.10)/.22):0.;
        return {5.-1.72*U,Lane(S.Selected)*(1.-U)+20.*U,108.1+9.9*U-6.5*W};
    }
    if (S.Now==Phase::Catch)
        return {3.28-15.28*Ease((T-.23)/.44),20.,111.5+6.5*Ease((T-.15)/.43)};
    return {-7.,-6.,112.};
}
inline float Pose(const Take& S,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    const auto C=Face(S);
    const float Clock=float(std::fmod(S.Clock,2048.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,true,false);
    const bool Ballot=S.Now==Phase::Search || S.Now==Phase::Inspect;
    const bool Slide=S.Now==Phase::Slide || S.Now==Phase::Catch || S.Now==Phase::Spill;
    const bool Confront=S.Now==Phase::Dispute || S.Now==Phase::Reply;
    const float TurnHead=Confront ? PosadkaFace::Beat(float(S.T),0,.28f,2.f,2.6f):0.f;
    auto& P=Layer.Posture;
    P.Focus=1;
    P.Pitch=C.Pitch*.86f;
    P.Turn=Ballot ? float((Finger(S).Y-9.)*.009):Slide ? .15f:-.044f+.37f*TurnHead;
    P.Shoulders=(Ballot ? -.065f:Slide ? .085f:.08f*TurnHead);
    Layer.EyePitch=C.Pitch; Layer.EyeYaw=C.Glance;
    Layer.Gaze(Rig,Bones,2.f);
    Gait.Sample(Clock,0,0,0,0,0,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,Ballot ? .235f:Slide ? .2f:.065f+.047f*TurnHead);
    const auto F=Finger(S);
    const float Weight=Ballot || S.Now==Phase::Slide ? 1.f:
        S.Now==Phase::Catch ? float(1.-Ease((S.T-.62)/.53)):0.f;
    PosadkaFirst::TouchPadIK(Bones,Weight,PosadkaFirst::Local(Partner,{float(F.X),float(F.Y),float(F.Z)}));
    return Layer.Closed;
}
}
