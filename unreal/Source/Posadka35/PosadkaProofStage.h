// «Эксперт на час». По общей метке несинхронные отрезки сходятся в один дубль.
#pragma once
#include "PosadkaProofRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"
namespace PosadkaProof
{
using PosadkaFirst::Mark;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
enum Piece {Hall,Desk,Console,Track1,Track2,Track3,Needle,Copy,MarkSlip,Pad1,Pad2,Pad3,Mute,Fader,Total};
inline Mark Where(bool Friend){return {-49.f,Friend ? 36.f:-36.f,0.f,0.f};}
inline double Ease(double U){U=std::clamp(U,0.,1.);return U*U*(3.-2.*U);}
inline bool Show(const Take& V,int I)
{
    if (I==Copy) return V.Source==2;
    if (I==MarkSlip) return V.Mark;
    if (I==Mute) return V.Edit==2;
    if (I>=Pad1 && I<=Pad3) return V.Has(I-Pad1+1) || (V.Now==Phase::Play && V.Clip==I-Pad1+1);
    return I>=0 && I<Total;
}
inline double AlignMix(const Take& V)
{
    if (V.Step==2) return 1.;
    if (V.Now==Phase::Sync) return V.Assist ? 1.:Ease(V.T/1.4);
    return 0.;
}
// Пружинная ручка подгонки. Отпускаем после того, как палец начнёт подниматься.
inline double Jog(const Take& V)
{
    if (V.Now!=Phase::Lock) return 0.;
    return -1.73*Ease((V.T-.54)/.57)*(1.-Ease((V.T-1.24)/.20));
}
inline Point PiecePosition(const Take& V,int I)
{
    if (I==Fader) return {0.,Jog(V),100.04};
    if (I==Desk || I==Console) return {0.,0.,100.04};
    if (I>=Track1 && I<=Track3) return {6.-(I-Track1)*5.,(I-Track2)*6.*(1.-AlignMix(V)),103.40};
    if (I==Needle)
    {
        const double Y=V.Now==Phase::Play ? 10.*(V.T-1.4):0.;
        return {1.,Y,103.55};
    }
    if (I==Copy) return {V.Mark ? 23.:19.,V.Mark ? 42.:39.,100.1};
    if (I==MarkSlip) return V.Source==2 ? Point{20.,26.,100.14}:Point{15.,-34.,100.14};
    if (I>=Pad1 && I<=Pad3) return {-5.,28.+(I-Pad1)*8.,102.18};
    if (I==Mute) return {-8.6,-.2,103.47};
    return {};
}
inline Shot Camera(const Take& V)
{
    const double D=Ease(V.T/3.2);
    switch (V.Now)
    {
    case Phase::Hall:
        if (V.T<1.47) return {{-305.+127.*D,-73.,162.},{105.,10.,178.},65.,163};
        return {{39.,-7.,162.},{-45.,34.,157.},48.,164};
    case Phase::Deck:return {{-29.,4.,196.},{4.,4.,100.},63.,165};
    case Phase::Play:
        if (V.T<.75) return {{-19.,36.,143.},{-4.,36.,102.},48.,166};
        if (V.T<2.39) return {{-8.+5.*D,2.,150.},{1.,1.,103.},58.,167};
        if (V.Clip==2) return {{29.,14.,158.},{-42.,-35.,159.},46.,168};
        return {{38.,-7.,155.},{-45.,34.,160.},48.,169};
    case Phase::Quiz:return {{29.,1.,168.},{-47.,0.,155.},79.,170};
    case Phase::Wrong:case Phase::Retry:return {{34.,11.,154.},{-42.,-36.,159.},47.,171};
    case Phase::Sync:return {{-6.,-3.,158.},{0.,0.,103.},56.,172};
    case Phase::Lock:
        if (V.T<1.49) return {{-11.,-31.,149.},{-5.,-33.,101.},52.,173};
        return {{33.,14.,157.+3.*D},{-46.,-36.,160.},44.,174};
    case Phase::Choose:return {{-17.,-2.,183.},{6.,1.,101.},72.,175};
    case Phase::Show:
        if (V.Pick==3 && V.T>1.65 && V.Bell()) return {{-18.,5.,143.},{1.,0.,103.},60.,167};
        if (V.Source==2 && V.Pick==3) return {{9.,34.,135.},{19.,34.,100.},52.,176};
        if (V.Mark && (V.Pick==3 || (V.Source==1 && V.Pick==2)))
            return {{-.5,-38.,140.},{15.,-34.,100.},39.,176};
        if (V.Pick==2 && V.Source==2) return {{3.,35.,144.},{V.Mark ? 23.:19.,V.Mark ? 42.:39.,100.},46.,177};
        return {{28.+4.*D,-3.,158.},{-42.,33.,159.},54.,169};
    case Phase::Consent:return {{28.,-4.,165.},{-45.,0.,151.},83.,170};
    case Phase::Close:
        if (V.T<1.26) return {{-31.,-2.,166.},{-6.,0.,103.},43.,178};
        return {{28.,-21.+12.*D,155.},{-45.,29.,157.},55.,179};
    default:return {{-205.,71.,148.},{-10.,0.,158.},64.,180};
    }
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(std::min(V.T,15.));
    const bool Speaking=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const bool Listen=V.Now==Phase::Play;
    const bool Hint=V.Now==Phase::Wrong || V.Now==Phase::Retry;
    const float Recognize=Listen ? Beat(T,.6f*V.Clip+.1f,.6f*V.Clip+.47f,2.52f,3.16f):0.f;
    const bool Partners=V.Now==Phase::Close || V.Now==Phase::Lock || V.Now==Phase::Hall || Hint;
    const float Up=Partners ? Beat(T,.09f,.39f,2.15f,3.f):.7f*Recognize;
    PosadkaFace::Cue F;
    F.Glance=(Friend ? -.56f:.56f)*(.48f+.52f*Up);
    F.Pitch=-.43f+.39f*Up;
    F.Tension=Hint ? .62f:Listen ? .47f:.23f;
    F.Brow=Hint ? -.43f*Up:.68f*Recognize;
    F.Squint=.1f+.36f*Recognize;
    if (V.Now==Phase::Close && V.Edit==2 && !Friend) F.Smile=.27f*Beat(T,1.51f,1.84f,2.31f,3.18f);
    if (Speaking) PosadkaFace::Say(F,V.Line(),T-.07f,Hint ? 2.14f:2.82f);
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0;
    const float Clock=float(std::fmod(V.Clock,1100.)),T=float(std::min(V.T,10.));
    const auto F=Face(V,Friend);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=F.Pitch;P.Turn=F.Glance;
    P.Lean+=.042f*PosadkaFace::Beat(T,.03f,.24f,.62f,1.04f);
    Layer.EyeYaw=F.Glance;Layer.EyePitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.038f-.18f*F.Pitch);
    using namespace PosadkaReunion::Gesture;
    const auto Chest=Get(Bones,2);
    const auto Ax=Axes::Read(Chest);
    const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
    const bool Tap=Friend && V.Now==Phase::Play,Slide=!Friend && V.Now==Phase::Lock;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    if (Tap || Slide || Talk)
    {
        const float Side=Friend ? 1.f:-1.f;
        const auto Rest=Get(Bones,Friend ? 7:11).Point({Side*.1803f,.838f,-.005f});
        const float W=Tap ? PosadkaFace::Beat(T,.01f,.32f,.43f,.86f):
            Slide ? PosadkaFace::Beat(T,.04f,.53f,1.18f,1.45f):PosadkaFace::Beat(T,.11f,.58f,.94f,1.65f);
        const float Up=float(Ease(W/.49f)),U=float(Ease((W-.49f)/.51f));
        const Vec Via{Side*.218f,1.285f,.126f};
        const Vec Wrist=Tap ? Vec{float(2-V.Clip)*.08f+.02f,1.0975f,.312f}:
            Slide ? Vec{-.0355f-.01f*float(Jog(V)),1.1015f,.31f}:Vec{Side*.19f,1.31f,.26f};
        const auto Q=Rest*(1.f-Up)+Via*(Up-U)+Wrist*U;
        Reach(Bones,Side,Local(Q+Chest.Point({})*(-1)),Local({0,-1.f+.85f*Up,Up}),Local({1,0,0}),
            float(Ease(W/.13f)),-.56f+.74f*U);
    }
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
