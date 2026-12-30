// №39. Механические весы, перенос одного и того же зимородка и реакции дуэта.
#pragma once
#include "PosadkaAppraisalRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaAppraisal
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
using PosadkaFirst::Point;
inline Mark Where(bool Friend){return {-49.f,Friend ? 36.f:-36.f,0.f,0.f};}
enum Piece {Shop,Base,Needle,Pan,Carrier,Bronze,Pad,Trace,Copy,Mic,Handset,Total};
inline double Ease(double A)
{
    A=std::clamp(A,0.,1.);
    return A*A*(3.-2.*A);
}
inline bool Taken(const Take& V){return V.Now>=Phase::Choose;}
inline double Load(const Take& V)
{
    // Пружина опускается на 9 мм и отыгрывает после снятия лотка.
    if (Taken(V) || V.Now==Phase::Shop || V.Now==Phase::Idle) return 0.;
    if (V.Now==Phase::Lower) return Ease((V.T-.95)/.09);
    // До полного разгружения чаша поднимается ровно вместе с лотком.
    if (V.Now==Phase::Lift) return std::max(0.,1.-(10./.9)*Ease((V.T-.48)/.35));
    return 1.;
}
inline double Angle(const Take& V)
{
    // Дуга в 120 градусов. Разметка 0..6 кг, до стабилизации стрелка
    // колеблется около деления 3,6. Обе подсказки работают и без звука.
    if (V.Now==Phase::Weigh && !V.Assist)
        return 78.+19.*std::sin(13.*V.T)*std::exp(-.78*V.T)*(1.-Ease((V.T-1.72)/.28));
    if (V.Now==Phase::Lower) return 150.-72.*Ease((V.T-.95)/.65);
    return 150.-72.*Load(V);
}
inline Point Tray(const Take& V)
{
    // Справа под лотком остаётся фетровая подкладка на прилавке.
    if (Taken(V)) return {-2.,34.,100.54};
    if (V.Now==Phase::Lift)
    {
        const double U=Ease((V.T-.48)/.35),Move=Ease((V.T-.70)/.65),Set=Ease((V.T-1.20)/.40);
        return {-2.,34.*Move,116.1+10.*U-25.56*Set};
    }
    const double Start=V.Now==Phase::Lower ? 1.-Ease(V.T/.95):V.Now==Phase::Shop ? 1.:0.;
    return {-2.,-8.*Start,117.-.9*Load(V)+10.*Start};
}
inline bool Show(const Take& V,int I)
{
    if (I==Trace) return V.Step==2 || (V.Now==Phase::Stamp && V.T+1.e-6>=.8);
    if (I==Copy) return V.Offer==2;
    if (I==Mic) return V.Offer==3;
    return I>=0 && I<Total;
}
inline Shot Camera(const Take& V)
{
    const double D=Ease(V.T/3.);
    switch(V.Now)
    {
    case Phase::Shop:
        if (V.T<1.35) return {{-308.+103.*D,-112.,151.},{-9.,1.,132.},68.,144};
        return {{40.,17.,151.},{-41.,-34.,160.},55.,145};
    case Phase::Lower:return {{-42.,-5.,161.+8.*D},{-4.,0.,129.},82.,146};
    case Phase::Weigh:
        // В режиме помощи предплечье проходит мимо циферблата. Держим
        // руку Утюга и ручку в кадре сверху, когда таймера уже нет.
        if (V.Assist) return {{-24.,-9.,150.},{-2.,11.,125.},78.,147};
        return {{-35.+1.5*D,0.,111.},{-17.,0.,108.},96.,147};
    case Phase::Miss:return {{26.,-16.,155.},{-39.,34.,157.},56.,148};
    case Phase::Check:return {{-19.,-29.,144.},{-6.,-30.,100.},42.,149};
    case Phase::Stamp:return {{-12.+5.*D,-33.,145.},{-6.,-30.,100.},33.,150};
    case Phase::Alarm:
        if (V.T<1.55) return {{-33.+6.*D,2.,156.},{49.,0.,150.},43.,151};
        return {{35.,0.,169.},{-45.,0.,154.},79.,152};
    case Phase::Lift:return {{-40.,1.,168.},{-1.,Tray(V).Y*.72,126.-7.*D},84.,153};
    case Phase::Choose:return {{30.,-3.,170.},{-43.,0.,154.},85.,154};
    case Phase::Answer:
        if (V.Pick==3 && V.T<1.34) return {{-11.,-45.,138.},{-4.,-51.,100.},47.,155};
        if (V.Pick==2) return {{27.,-2.,154.},{-44.,-36.,157.},54.,156};
        return {{25.-7.*D,-11.,157.},{-41.,-37.,161.},62.,157};
    case Phase::Reply:
        if (V.Pick==1) return {{-23.,-9.,161.},{50.,0.,150.},42.,158};
        if (V.Pick==3 && V.T<1.55) return {{-13.,-46.,139.},{-4.,-51.,100.},42.,159};
        return {{30.-5.*D,9.,158.},{-41.,36.,160.},61.,160};
    case Phase::Close:return {{32.,-9.,157.},{-41.,35.,160.},51.,161};
    default:return {{-194.-35.*D,104.,155.},{-1.,22.,126.},66.,162};
    }
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=float(std::min(V.T,10.));
    const bool Say=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const bool Alarm=V.Now==Phase::Alarm;
    const bool Talk=V.Now>=Phase::Choose && V.Now!=Phase::Review;
    const bool Receiver=V.Pick==3 && V.Now==Phase::Reply && T<1.65;
    const float Up=Beat(T,.08f,.28f,.83f,1.26f);
    PosadkaFace::Cue F;
    F.Glance=(Friend ? -.43f:.43f)*(Talk ? .93f:.64f);
    if (Alarm) F.Glance*=.58f;
    if (Receiver) F.Glance=Friend ? -.56f:-.17f;
    F.Pitch=Alarm ? -.07f:Talk && !Receiver ? -.02f:-.42f;
    F.Tension=Alarm ? .83f:Talk ? .53f:.26f;
    F.Brow=Alarm ? .86f*Up:Talk ? -.42f*Up:-.18f;
    F.Squint=Alarm ? .45f*(1.f-Up):.14f+.12f*Up;
    if (V.Now==Phase::Close && V.Pick==3 && Friend) F.Smile=.25f*Beat(T,.66f,.95f,1.44f,2.25f);
    if (Say) PosadkaFace::Say(F,V.Line(),T-.05f,V.Now==Phase::Lift ? 1.03f:V.Now==Phase::Miss ? 1.62f:2.42f);
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,1100.)),T=float(std::min(10.,V.T));
    const auto F=Face(V,Friend);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=F.Pitch;P.Turn=.97f*F.Glance;
    P.Lean+=.046f*PosadkaFace::Beat(T,.08f,.57f,.74f,1.47f);
    Layer.EyeYaw=F.Glance;Layer.EyePitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.035f-.17f*F.Pitch);
    using namespace PosadkaReunion::Gesture;
    const auto Chest=Get(Bones,2);
    const auto Ax=Axes::Read(Chest);
    const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
    // Сначала поднять кисть над кромкой и только затем тянуть к
    // предмету. Прямое смешивание покоя и хвата протаскивает пальцы
    // сквозь витрину в середине движения.
    const auto At=[&](float Side,Vec Wrist,float Weight,bool Carry=false)
    {
        const Vec Rest=Get(Bones,Side>0 ? 7:11).Point({Side*.1803f,.838f,-.005f});
        const float Up=float(Ease(Weight/.49f)),U=float(Ease((Weight-.49f)/.51f));
        const Vec Via{Side*.218f,1.285f,.126f};
        const Vec Target=Rest*(1.f-Up)+Via*(Up-U)+Wrist*U;
        // Развернуть ладонь над дужкой и поочерёдно согнуть фаланги вокруг рукояти.
        const float Clasp=Carry ? float(Ease((Weight-.68f)/.32f)):0.f;
        const Vec Fingers=Local({0,-1.f+.85f*Up,Up});
        const Vec Outside=Local({1.f-Clasp,Side*Clasp,0});
        Reach(Bones,Side,Local(Target+Chest.Point({})*(-1)),Fingers,Outside,
            float(Ease(Weight/.13f)),-.56f+.74f*U);
        if (Clasp<=0.f) return;
        const bool Left=Side>0;
        const auto Bend=[&](int Id,Vec Bind,Vec Aim,Vec Normal,const Transform& Parent)
        {
            return Axes::Aim(Aim,Normal).BlendFrom(Axes::Read(Get(Bones,Id)),Clasp).Put(Bones,Id,Bind,Parent.Point(Bind));
        };
        const auto Knuckle=Bend(Left ? 8:12,{Side*.1783f,.723f,-.0027f},{0,-1,.25f},{0,0,Side},Get(Bones,Left ? 7:11));
        Bend(Left ? 21:22,{Side*.1673f,.6914f,-.0081f},{0,-.4f,-1},{0,-Side,0},Knuckle);
    };
    const Point A=Tray(V);
    const float Side=Friend ? 1.f:-1.f;
    const auto Origin=Where(Friend);
    const float Put=V.Now==Phase::Shop ? 1.f:V.Now==Phase::Lower ? float(1.-Ease((T-1.13)/.47)):0.f;
    const float Hold=Friend ? float(Ease(V.Support())):Put;
    if (Hold>0.f)
        At(Side,{float((Origin.Y-A.Y-17.*Side)*.01),float((A.Z+10.3)*.01),.329f},Hold,true);
    else if (!Friend && V.Now==Phase::Stamp)
        At(Side,{-.065f,1.080f,.31f},PosadkaFace::Beat(T,.05f,.71f,1.34f,2.08f));
    else if (!Friend && V.Now==Phase::Answer && V.Pick==3)
        At(1.f,{.215f,1.084f,.281f},PosadkaFace::Beat(T,.03f,.46f,.66f,1.1f));
    else if (V.Now==Phase::Close || (V.Now==Phase::Answer && !Friend) || (V.Now==Phase::Miss && Friend))
        At(Side,{Side*.19f,1.31f,.26f},PosadkaFace::Beat(T,.12f,.51f,.83f,1.53f));
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
