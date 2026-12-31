// №72. В ангаре виден только Утюг. Кейс приезжает от Антона из-за
// правого края. На звук выстрела сначала закрываются веки, потом сгибаются ноги.
#pragma once
#include "PosadkaCargoProps.h"
#include "PosadkaBenchHand.h"
#include "PosadkaStepsPose.h"

namespace PosadkaCargo
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,0.f,Friend ? 0.f:-30.f,0.f};}
inline float Crouch(const Take& V)
{
    return V.Now==Phase::After ? PosadkaFace::Beat(float(V.T),2.79f,3.34f,6.26f,9.43f):0.f;
}
inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const int I=V.Part();
    const double U=Ramp(LocalTime(V),0.f,2.4f),Duck=Crouch(V);
    const auto Close=[&](){return Shot{{119.-12.*U,42.,164.},{8.,0.,157.},47.,601};};
    const auto Wide=[&](){return Shot{{176.-13.*U,78.,155.},{9.,0.,142.-35.*Duck},62.,609};};
    const auto Line=[&](){return Shot{{35.+4.*U,41.,151.},{56.,41.,104.},48.,610};};
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{247.-27.*U,-117.+16.*U,169.},{22.,0.,134.},57.,600};
        if (I==2) return {{32.+5.*U,1.,198.},{59.,0.,108.},51.,602};
        if (I==3) return Wide();
        return Close();
    case Phase::Choose:return {{27.,-33.,181.},{55.,-35.,104.},51.,603};
    case Phase::Close:
        if (!I) return {{44.-9.*U,-147.,177.},{41.,0.,133.},76.,604};
        if (I==1) return {{38.+11.*U,-61.,176.},{60.,-44.,105.},59.,605};
        return Close();
    case Phase::Locks:return {{38.,0.,178.},{44.,0.,109.},63.,606};
    case Phase::Latch:
    {
        const double Y=V.Side==1 ? -15.:15.;
        return {{38.,Y,170.},{41.,Y,111.},54.,V.Side==1 ? 607:608};
    }
    case Phase::Alarm:
        if (!I) return {{154.-12.*U,105.,185.},{39.,0.,133.},68.,609};
        if (I==1) return Line();
        return Close();
    case Phase::Standby:case Phase::Call:return {{32.,-63.,170.},{87.,-68.,130.},51.,611};
    case Phase::After:
        if (!I) return {{96.-9.*U,59.,166.},{6.,0.,158.},47.,612};
        if (I==1)
        {
            // Камера подхватывает уход за стойку с небольшой задержкой.
            const double Low=Ramp(float(V.T),2.91f,3.87f);
            return {{204.,-119.+18.*U,155.-22.*Low},{11.,0.,140.-23.*Low},61.,613};
        }
        if (I==2) return {{92.,-101.+9.*U,129.},{19.,0.,113.},49.,614};
        if (I==3) return Wide();
        return I==4 ? Close():Line();
    default:
    {
        const double Pull=Ramp(float(V.T),0.f,3.f);
        return {{203.+42.*Pull,27.+26.*Pull,168.},{4.,0.,140.},59.,615};
    }
    }
}
inline bool Speaking(const Take& V){return V.Audible() && V.Say().Actor==Voice::Utug;}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    PosadkaFace::Cue F;
    if (!Friend) return F;
    using PosadkaFace::Beat;
    const float T=LocalTime(V),D=float(V.T);
    const bool Talk=Speaking(V),News=V.Now==Phase::After;
    const float Panic=News ? Beat(D,0.f,.24f,13.23f,14.35f):0.f;
    const float FlashBlink=News ? Beat(D,2.76f,2.83f,2.98f,3.26f):0.f;
    const float TurnAway=News ? Beat(D,2.79f,3.14f,5.12f,7.43f):0.f;
    float Read=.83f,Look=0.f;
    if (V.Now==Phase::Entry)
    {
        Read-=.73f*Beat(D,1.75f,2.64f,6.08f,7.21f);
        Look=.49f*Beat(D,0.f,.56f,2.21f,2.79f)+.76f*Beat(D,3.23f,4.22f,6.01f,6.98f)-
            .58f*Beat(D,6.92f,7.57f,8.84f,9.49f);
    }
    if (V.Now==Phase::Close) Look=-.65f*Beat(D,.03f,.44f,3.71f,4.42f);
    if (V.Now==Phase::Latch) Look=(V.Side==1 ? -.44f:.44f)*Beat(D,0.f,.28f,.78f,1.18f);
    if (V.Now==Phase::Alarm)
    {
        Read-=.72f*Beat(D,0.f,.69f,2.11f,3.15f);
        Look=.87f*Beat(D,.09f,.68f,6.06f,7.13f);
    }
    if (News)
    {
        Look=.74f*Beat(D,.02f,.22f,2.32f,2.83f)-.73f*TurnAway+.71f*Beat(D,7.71f,8.48f,13.11f,14.32f);
        Read-=.74f*Panic;
    }
    const float Word=Beat(T,.06f,.38f,1.43f,2.29f);
    F.Glance=Look;
    F.Pitch=-.59f*Read-.18f*TurnAway-.09f*Word;
    F.Tension=std::min(1.f,.58f+.42f*Word+.58f*Panic+(V.Now==Phase::Alarm ? .24f:0.f));
    F.Squint=std::min(1.f,.13f*Word+.17f*Panic+.91f*FlashBlink);
    F.Brow=std::clamp(-.22f-.32f*Word-.46f*Panic+.49f*TurnAway,-1.f,1.f);
    if (Talk)
    {
        PosadkaFace::Say(F,V.Say().Text,T-.04f,2.3f);
        F.Jaw*=News ? .97f:.75f;
        if (F.Round<0.f) F.Round*=.14f;
        F.Round+=.14f*Word;
    }
    return F;
}
inline float Reach(const Take& V,bool Left)
{
    using PosadkaFace::Beat;
    if (V.Now==Phase::Close && Left) return Beat(float(V.T),0.f,.30f,1.52f,2.29f);
    if (V.Now==Phase::Latch && V.Side==(Left ? 1:2)) return Beat(float(V.T),0.f,.4f,.64f,1.2f);
    return 0.f;
}
inline Site Pad(const Take& V,bool Left)
{
    if (V.Now==Phase::Close)
    {
        const auto H=Place(V,Cover);
        const double A=Pitch(V,Cover)*.017453292519943295;
        return {H.X-33.*std::cos(A)-4.48*std::sin(A),-16.,H.Z-33.*std::sin(A)+4.48*std::cos(A)};
    }
    const auto P=Place(V,Left ? LockL:LockR);
    return {P.X,P.Y,P.Z+1.15};
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones || !Friend) return 0.f;
    using PosadkaFace::Beat;
    const float Clock=float(std::fmod(V.Clock,2512.)),D=float(V.T),T=LocalTime(V);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,true,false);
    const auto F=Face(V,true);
    const float Duck=Crouch(V),Shield=V.Now==Phase::After ? Beat(D,2.76f,3.21f,5.62f,7.91f):0.f;
    const float Push=Reach(V,true)+Reach(V,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.81f*F.Glance;P.Shoulders=.19f*F.Glance;
    P.Pitch=F.Pitch+.35f*Duck+.22f*Push;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    if (Duck>0.f)
    {
        for (int I=0;I<25;++I)
        {
            Bones[I*12+7]-=.29f*Duck;
            Bones[I*12+11]-=.21f*Duck;
        }
        const PosadkaSteps::Stride::Motion Base{Clock,0,0,0,0,1};
        Base.Leg(Bones,1.f,true);
        Base.Leg(Bones,-1.f,true);
    }
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.051f-.16f*F.Pitch+.59f*Duck+.12f*Push);
    for (bool Left:{false,true})
    {
        const float K=Reach(V,Left),Rest=1.f-K,S=Left ? 1.f:-1.f;
        const auto A=Pad(V,Left);
        // Для захвата открытой крышки кисть проходит над ближним
        // ребром. Во время нажима дуги уже нет, траектория совпадает с петлёй.
        const float Arc=Left && V.Now==Phase::Close && D<.30f ? (.57f+.5f*Rest*Rest)*K*Rest:0.f;
        const PosadkaRig::Vec Goal{float(-A.Y*.01),float(A.Z*.01)+.26f*Rest+Arc,float(A.X*.01)};
        const float Speak=Speaking(V) && Left ? Beat(T,.04f,.68f,1.06f,1.91f):0.f;
        PosadkaBenchHand::Hand(Left,Bones,K,Goal,T,Speak,0.f);
        if (Rest>0.f)
            PosadkaReunion::Gesture::Reach(Bones,S,{S*.253f,1.162f+.04f*Speak,.074f+.032f*Speak},
                {-S*.22f,-.83f,.52f},{.38f,-S*.46f,S*.52f},Rest*Rest*(1.f-.21f*Speak),-.81f);
        if (Shield>0.f && Left)
            PosadkaReunion::Gesture::Reach(Bones,S,{.18f,1.514f,.154f},
                {-.47f,.87f,.16f},{.95f,.23f,.16f},Shield,-.58f);
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.38f*F.Glance,-.25f,.25f);
    Layer.EyePitch=.32f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
