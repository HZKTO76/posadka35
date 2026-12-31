// №41. Касса у закрытой двери и сцена ДК. Координаты в сантиметрах UE.
#pragma once
#include "PosadkaDuetRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaDuet
{
using PosadkaFirst::Mark;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
enum Piece {Hall,Lobby,Table,Mics,Phone,Incoming,Strip1,Strip2,Strip3,Docket,Trace,RefundSlip,Total};
inline Mark Where(bool Friend){return {0.f,Friend ? 66.f:-66.f,0.f,0.f};}
inline bool Backstage(const Take& V){return !V.Pick || V.Private();}
inline double Ease(double U){U=std::clamp(U,0.,1.);return U*U*(3.-2.*U);}
inline bool Show(const Take& V,int I)
{
    if (I==Lobby) return Backstage(V);
    if (I==Hall || I==Mics) return !Backstage(V);
    if (I==Incoming) return V.Now==Phase::Call || V.Now==Phase::Close;
    if (I>=Strip1 && I<=Strip3) return V.Hits>I-Strip1;
    if (I==Trace) return V.Mark;
    if (I==RefundSlip) return V.Receipt;
    return I>=0 && I<Total;
}
inline Point PiecePosition(const Take& V,int I)
{
    if (I==Phone || I==Incoming) return {44.,0.,100.07};
    if (I==Docket) return {52.,22.,100.09};
    if (I==Trace) return {49.,-21.,100.12};
    if (I==RefundSlip) return {62.5,-17.,100.04};
    if (I>=Strip1 && I<=Strip3) return {44.,(V.Partner ? 66.:-66.)+8.*(I-Strip2),102.18};
    return {};
}
inline double Pulse(const Take& V)
{
    if (V.Now==Phase::Start)
    {
        double Peak=0.;
        for (int I=0;I<3;++I)
        {
            if (V.Assist && I>=V.Hits) break;
            const double D=V.T-(V.Assist ? V.Press[I]+.34:Foley::CueMs(I)*.001);
            if (D>=0. && D<.33) Peak=1.-Ease(D/.33);
        }
        return Peak;
    }
    if (V.Now!=Phase::Play || V.Private()) return 0.;
    return .5-.5*std::cos(2.*3.141592653589793*V.T/.65);
}
inline Shot CloseUp(bool Utug,double U)
{
    const double S=Utug ? 1.:-1.;
    return {{111.-U*8.,S*27.,161.+U*3.},{0.,66.*S,162.},47.,Utug ? 181:182};
}
inline Shot Camera(const Take& V)
{
    const double U=Ease(V.T/3.2);
    const double S=V.Partner ? 1.:-1.;
    switch (V.Now)
    {
    case Phase::Arrival:
        if (V.T<1.27) return {{257.,-60.+65.*U,175.},{-118.,0.,145.},69.,183};
        return CloseUp(V.Partner,U);
    case Phase::Choose:return {{166.,0.,177.},{4.,0.,145.},70.,184};
    case Phase::Brief:
        if (V.T<1.46 && !V.Private()) return {{517.-U*168.,85.,153.},{-65.,0.,173.},59.,185};
        return CloseUp(!V.Partner,U);
    case Phase::Start:return {{29.,66.*S,150.},{44.,66.*S,102.},56.,186};
    case Phase::Miss:return CloseUp(!V.Partner,U);
    case Phase::Play:
        switch (V.Part())
        {
        case 0:return CloseUp(false,U);
        case 1:
            if (V.Ending()==Event::Read) return CloseUp(true,U);
            if (V.Ending()==Event::Remix) return {{395.,-93.+176.*U,128.},{-72.,0.,183.},69.,187};
            if (V.Ending()==Event::Refund) return {{49.,-15.,136.},{62.5,-17.,100.},58.,188};
            return {{20.,6.,161.},{49.,5.,100.},66.,188};
        case 2:return CloseUp(V.Ending()!=Event::Read,U);
        default:
            if (V.Private()) return {{-78.,16.,172.},{25.,0.,139.},97.,189};
            return {{285.+93.*Ease((V.T-6.)/2.),118.,152.},{-61.,0.,172.},63.,190};
        }
    case Phase::Call:
        if (V.T<1.4) return {{27.,0.,131.},{44.,0.,101.},39.,191};
        return CloseUp(true,U);
    case Phase::Close:return CloseUp(V.Edit==2,U);
    default:return {{174.,0.,164.},{0.,0.,148.},70.,192};
    }
}
inline float LocalTime(const Take& V)
{
    return float(std::min(9.,V.T-(V.Now==Phase::Play ? V.Part()*(V.Private() ? 1.6:2.):0.)));
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const bool Down=V.Now==Phase::Start || V.Now==Phase::Call;
    const bool Scene=V.Now==Phase::Play;
    const float T=LocalTime(V);
    const float Answer=Beat(T,.08f,.35f,1.75f,2.94f);
    PosadkaFace::Cue F;
    F.Glance=(Friend ? -.52f:.52f)*(Scene && !V.Private() ? .21f:.33f+.63f*Answer);
    F.Pitch=Down ? -.43f+.21f*Answer:Scene ? -.05f+.19f*Answer:-.18f;
    F.Brow=V.Now==Phase::Call && Friend ? .83f*Answer:V.Now==Phase::Miss ? -.48f*Answer:.22f*Answer;
    F.Tension=V.Now==Phase::Miss ? .75f:Scene ? .46f:.22f;
    F.Squint=Scene ? .21f+.19f*Answer:.12f;
    if (V.Now==Phase::Close && Friend && V.Edit==1) F.Smile=.36f*Beat(T,.46f,.86f,1.86f,3.15f);
    if (Talk) PosadkaFace::Say(F,V.Line(),T-.06f,Scene ? (V.Private() ? 1.41f:1.82f):2.92f);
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
    P.Lean+=float(.048*Pulse(V))+.032f*PosadkaFace::Beat(T,.08f,.29f,.63f,1.04f);
    Layer.EyeYaw=F.Glance;Layer.EyePitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.038f-.18f*F.Pitch);
    using namespace PosadkaReunion::Gesture;
    const bool Tap=V.Now==Phase::Start && V.Partner==Friend;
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
        const int Index=V.Assist ? V.GestureIndex():std::clamp(int((T-.35f)/1.3f),0,2);
        const float Rel=V.Assist ? float(V.T-V.Press[Index])-.34f:T-Foley::CueMs(Index)*.001f;
        const float W=Tap ? PosadkaFace::Beat(Rel,-.34f,-.035f,.08f,.54f):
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
