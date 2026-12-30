// №38. Между Царёвым у стойки и Утюгом у двери. Камеры в см UE.
#pragma once
#include "PosadkaMarketRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaMarket
{
inline PosadkaFirst::Mark Where(bool Friend)
{
    return Friend ? PosadkaFirst::Mark{141.f,54.f,0.f,0.f}:PosadkaFirst::Mark{92.f,-46.f,0.f,76.f};
}
enum Piece {Row,Counter,Sketch,Recorder,Copy,Refund,Total};
inline bool Show(const Take& V,int I)
{
    if (I==Copy) return V.Pick==2 && (V.Now==Phase::Deal || V.Now==Phase::Review);
    if (I==Refund) return V.Clue==2;
    if (I==Recorder) return V.Clue==3;
    return I>=0 && I<Total;
}
inline PosadkaFirst::Shot Camera(const Take& V)
{
    const double T=std::clamp(V.T/3.,0.,1.),D=T*T*(3.-2.*T);
    switch (V.Now)
    {
    case Phase::Arrival:
        if (V.T<1.2) return {{-615.+114.*D,-17.,135.},{150.,0.,168.},79.,124};
        if (V.Partner) return {{178.,176.,159.},{147.,54.,157.},46.,125};
        return {{62.+12.*D,47.,151.},{93.,-36.,158.},49.,126};
    case Phase::Clue:
        if (V.T<1.57 && V.Clue==2) return {{25.+3.*D,-115.,146.},{53.,-115.,112.},48.,127};
        if (V.T<1.57 || V.Clue==3) return {{25.+3.*D,-110.,146.},{53.,-110.,112.},48.,127};
        if (V.Clue==1) return {{138.,118.,123.},{175.,103.,124.},56.,128};
        return {{127.,3.,179.},{211.,0.,180.},42.,129};
    case Phase::Search:
        return {{-549.,0.,191.},{160.,0.,206.},72.,130};
    case Phase::Inspect:
    {
        const double Y=(V.Focus-2)*330.;
        return {{-118.+18.*D,Y-37.+31.*D,212.},{174.,Y,242.},49.,130+V.Focus};
    }
    case Phase::Wrong:
    case Phase::Miss:
        if (!V.Partner) return {{192.,179.,161.},{146.,54.,157.},41.,134};
        return {{56.,43.,155.},{95.,-36.,158.},49.,135};
    case Phase::Choose:
        return {{-95.,3.,159.},{112.,0.,146.},61.,136};
    case Phase::Buzzer:
        return {{167.,115.-6.*D,150.},{208.,74.,149.},60.,137};
    case Phase::Knock:
        return {{175.,102.,148.},{208.,74.,143.},49.,138};
    case Phase::Request:
        return {{190.-1.*D,112.,158.},{143.,51.,158.},64.,139};
    case Phase::Line:
        return {{164.,110.,161.+3.*D},{210.,74.,155.},47.,140};
    case Phase::Deal:
        if (V.Pick==2 && V.T<1.14) return {{27.,-89.,143.},{53.,-90.,112.},57.,141};
        return {{68.+8.*D,42.,155.},{94.,-35.,158.},49.,142};
    default:
        return {{-223.-107.*D,-50.+39.*D,126.+19.*D},{131.,0.,167.},63.,143};
    }
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(std::min(V.T,12.));
    const bool Say=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const bool Miss=V.Now==Phase::Miss || V.Now==Phase::Wrong;
    const bool Door=V.Now==Phase::Buzzer || V.Now==Phase::Knock || V.Now==Phase::Line || V.Now==Phase::Request;
    const bool Sign=V.Now==Phase::Inspect || V.Now==Phase::Search;
    const float Shift=Beat(T,.06f,.19f,.84f,1.28f);
    PosadkaFace::Cue F;
    F.Glance=(Friend ? (Door ? .19f:-.42f):-.21f)+.107f*Shift;
    if (Sign) F.Glance=std::clamp(.50f*float(V.Focus-2)-.12f,-.54f,.49f);
    F.Pitch=Sign ? .32f:Friend && Door ? -.19f:V.Now==Phase::Clue ? -.38f:-.06f+.05f*Shift;
    F.Brow=(Miss ? -.58f:Sign ? -.31f:Say ? .41f:.13f)*Shift;
    F.Squint=.09f+(Miss ? .43f:Sign ? .31f:.12f)*Shift;
    F.Tension=Miss ? .67f:Door ? .48f:.17f;
    F.Smile=V.Now==Phase::Review || V.Now==Phase::Deal ?
        (Friend ? .34f:.24f)*Beat(T,.16f,.51f,1.24f,2.39f):0.f;
    if (Say) PosadkaFace::Say(F,V.Line(),T-.06f,Miss ? 1.55f:2.56f);
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const auto F=Face(V,Friend);
    const float Clock=float(std::fmod(V.Clock,1100.)),T=float(std::min(V.T,12.)),S=Friend ? 1.f:-1.f;
    const float Nod=PosadkaFace::Beat(T,.16f,.47f,.54f,.88f);
    const float Signal=PosadkaFace::Beat(T,.1f,.54f,1.14f,1.92f);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=F.Pitch-.084f*Nod;P.Turn=F.Glance*.93f;
    P.Lean+=S*.03f*Signal;P.Shoulders+=S*.087f*Signal;
    Layer.EyeYaw=F.Glance;Layer.EyePitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.05f+.08f*std::max(0.f,-F.Pitch));
    using PosadkaReunion::Gesture::Reach;
    if (Friend && V.Now==Phase::Knock)
    {
        const float Tap=PosadkaFace::Beat(T,.03f,.46f,.64f,1.16f);
        // Кнопка привязана к двери. Обратный поворот грудной клетки
        // отделяет нажатие от дыхания и момента ответа игрока.
        using namespace PosadkaReunion::Gesture;
        const auto Chest=Get(Bones,2);
        const auto Basis=Axes::Read(Chest);
        const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Basis.X),Q.Dot(Basis.Y),Q.Dot(Basis.Z)};};
        const Vec Wrist{-.19475f,1.3808f,.4695f-.032f*std::sqrt(1.f-Tap)-.08f*(1.f-Tap)};
        Reach(Bones,-1.f,Local(Wrist+Chest.Point({})*(-1)),Local({0,0,1}),Local({0,1,0}),Tap,.24f);
    }
    else if (V.Now==Phase::Inspect && V.Partner==Friend)
        Reach(Bones,S,{.26f*S,1.58f,.43f},{0,.69f,.7f},{0,.7f,-.7f},Signal,.21f);
    else if (V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev))
        Reach(Bones,S,{.25f*S,1.28f,.36f},{.77f*S,.28f,.32f},{0,.82f,-.23f},Signal,.24f);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
