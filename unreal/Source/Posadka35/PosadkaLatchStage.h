// №44. Сторона выдачи. Утюг у створки, Царёв у выхода во двор.
#pragma once
#include "PosadkaLatchRun.h"
#include "PosadkaLetterStage.h"
#include "PosadkaWardPose.h"

namespace PosadkaLatch
{
using PosadkaMothersYard::Where;
using PosadkaMothersYard::Ease;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
enum Piece {Workshop,Counter,Tray,Total};
inline bool Show(const Take&,int I){return I>=0 && I<Total;}
inline Point PiecePosition(const Take& V,int I)
{
    if (I!=Tray) return {};
    const double Stop=.001*Foley::CueMs(Event::Tray);
    const double Q=V.Now==Phase::Tray ? Ease((V.T-.6)/(Stop-.6)):V.Now==Phase::Exit || V.Now==Phase::Review;
    return {80.-36.*Q,80.,101.};
}
inline Shot Camera(const Take& V)
{
    const double T=V.T-2.*V.Part(),U=Ease(T*.5);
    const Shot Friend{{59.,22.+U*5.,163.},{0.,55.,161.},76.,214};
    const Shot Writer{{103.-U*9.,-32.,163.},{0.,-69.,161.},46.,215};
    const Shot Panel{{26.-2.*U,93.,128.},{62.,80.,126.},56.,216};
    const Shot Both{{145.,-110.,166.},{-5.,-6.,148.},70.,217};
    const Shot Hands{{32.,17.,127.},{42.,55.,109.},59.,218};
    switch (V.Now)
    {
    case Phase::Arrival:return !V.Part() ? Panel:V.Part()==1 ? Friend:Writer;
    case Phase::Choose:case Phase::Replay:case Phase::Review:return Both;
    case Phase::Wait:case Phase::First:case Phase::Second:return Hands;
    case Phase::Miss:return Writer;
    case Phase::Warn:return Friend;
    case Phase::Answer:
        if (V.Pick==2 && !V.Part())
        {
            const double Kick=std::sin(58.*T)*std::exp(-5.*std::max(.0,T-.48))*(T>.48);
            return {{30.,88.+.54*Kick,104.6+Kick},{62.,80.,105.},56.,219};
        }
        if (V.Speaker()==Voice::Utug) return Friend;
        if (V.Speaker()==Voice::Tsarev) return Writer;
        if (V.Speaker()==Voice::Viper) return Panel;
        return {{142.,-128.,171.},{-25.,16.,147.},55.,220};
    case Phase::Tray:
        if (!V.Part()) return {{32.,53.,119.+7.*U},{62.-14.*U,80.,103.},54.,221};
        return {{28.+2.*U,77.,135.-2.*U},{44.,80.,102.},52.,222};
    case Phase::Exit:return !V.Part() ? Friend:Writer;
    default:return Both;
    }
}
inline float LocalTime(const Take& V){return float(V.T-2.*V.Part());}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const float T=LocalTime(V);
    const bool Keys=V.Now==Phase::Tray || V.Signal();
    const bool Conflict=V.Now==Phase::Warn || (V.Pick==2 && V.Now==Phase::Answer);
    const bool Reply=V.Now==Phase::Exit;
    const float Look=Beat(T,.12f,.36f,.92f,1.66f);
    F.Glance=(Friend ? -.39f:.34f)*(Keys ? .1f:Reply ? 1.f:.4f+.35f*Look);
    F.Pitch=Keys ? -.47f-.09f*Look:Reply && V.Pick==2 ? -.22f:-.025f-.044f*Look;
    F.Brow=Look*(Conflict ? -.86f:Reply ? .3f:.49f);
    F.Tension=Conflict ? .96f:V.Pick==2 ? .73f:Reply ? .16f:.52f;
    F.Squint=.025f+(Conflict ? .24f:.087f)*Look;
    if (Reply && V.Pick!=2 && V.Honest) F.Smile=Look*(Friend ? .26f:.19f);
    if (V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev))
        PosadkaFace::Say(F,V.Line(),T-.055f,1.88f);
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
    const bool Hit=V.Now==Phase::Answer && V.Pick==2 && !V.Part();
    P.Lean+=Hit ? -.13f*PosadkaFace::Beat(T,.42f,.59f,.73f,1.54f):
        .034f*PosadkaFace::Beat(T,.09f,.39f,.71f,1.12f);
    Layer.EyeYaw=F.Glance;Layer.EyePitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.038f-.18f*F.Pitch);
    using namespace PosadkaReunion::Gesture;
    const bool Lift=V.Now==Phase::Arrival && V.Part()==2;
    const bool Lower=V.Now==Phase::Answer && !V.Part();
    const bool Tap=V.Signal() || V.Now==Phase::Miss || V.Now==Phase::Choose ||
        V.Now==Phase::Replay || V.Now==Phase::Warn;
    if (Friend && (Lift || Tap || Lower))
    {
        // Подготовить руку заранее. Между двумя ударами кисть возвращается
        // на несколько сантиметров, а не к бедру.
        const float W=Lift ? PosadkaFace::Ramp(T,1.2f,1.94f):Lower ? 1.f-PosadkaFace::Ramp(T,.04f,.71f):1.f;
        const float Press=V.Now==Phase::First || V.Now==Phase::Second ?
            PosadkaFace::Beat(T,.017f,.139f,.169f,.297f):0.f;
        const auto Rest=Get(Bones,7).Point({.1803f,.838f,-.005f});
        const Vec Via{.20f,1.275f,.136f};
        const Vec Ready{.023f,1.168f-Press*.07425f,.317f};
        const float Up=PosadkaFace::Ramp(W,0.f,.5f),Far=PosadkaFace::Ramp(W,.5f,1.f);
        const auto Q=Rest*(1.f-Up)+Via*(Up-Far)+Ready*Far;
        PosadkaWard::Patient::Arm(Bones,true,Q,{0,-1.f+.85f*Up,Up},{1,0,0},Up*.94f);
    }
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    if (Talk && !(Friend && (Lift || Tap || Lower)))
    {
        const auto Chest=Get(Bones,2);
        const auto Ax=Axes::Read(Chest);
        const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
        const float Side=Friend ? 1.f:-1.f;
        const auto Rest=Get(Bones,Friend ? 7:11).Point({Side*.1803f,.838f,-.005f});
        const float W=PosadkaFace::Beat(T,.13f,.45f,.94f,1.51f);
        const float Up=float(Ease(W/.49f)),U=float(Ease((W-.49f)/.51f));
        const Vec Via{Side*.218f,1.285f,.126f};
        const Vec Wrist=Vec{Side*.19f,1.32f,.217f};
        const auto Q=Rest*(1.f-Up)+Via*(Up-U)+Wrist*U;
        Reach(Bones,Side,Local(Q+Chest.Point({})*(-1)),Local({0,-1.f+.85f*Up,Up}),Local({1,0,0}),
            float(Ease(W/.13f)),-.56f+.74f*U);
    }
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
