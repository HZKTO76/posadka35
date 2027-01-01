// №77. Первая половина у двери 405, смена оси через крупный план телефона.
#pragma once
#include "PosadkaLotProps.h"
#include "PosadkaBenchHand.h"
#include "PosadkaPassenger.h"

namespace PosadkaLot
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take&,bool Friend)
{
    const auto A=Friend ? Mate:Writer;
    return {float(A.X),float(A.Y),0.f,0.f};
}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline PosadkaPassenger::Mount Receiver(const Take& V,bool Friend)
{
    const int I=Friend ? Recorder:Phone;
    const auto A=Where(V,Friend);
    const auto P=Place(V,I);
    PosadkaPassenger::Mount H({0,0,0,float(Pitch(V,I)),0,0,0,0});
    H.Centre={float(A.Y-P.Y)*.01f,float(P.Z)*.01f,float(P.X-A.X)*.01f};
    return H;
}

inline Shot Camera(const Take& V)
{
    const double K=PosadkaFace::Ramp(LocalTime(V),0.f,float(Seconds));
    const int I=V.Part();
    const auto Close=[&](bool Friend,int Cut)
    {
        if (Friend) return Shot{{89.-5.*K,-19.+7.*K,160.},{24.,51.,157.},57.,Cut};
        return Shot{{91.-6.*K,15.-9.*K,150.+4.*K},{8.,-54.,155.},57.,Cut};
    };
    const auto Insert=[&](int Cut,bool Friend=false)
    {
        const auto P=Place(V,Friend ? Recorder:Phone);
        const double A=Pitch(V,Friend ? Recorder:Phone)*PosadkaPassenger::Rad;
        return Shot{{P.X-16.6*std::cos(A),P.Y+.25,P.Z-16.6*std::sin(A)},P,70.,Cut};
    };
    const auto Edge=[&](int Cut)
    {
        return Shot{{40.+6.*K,-83.+8.*K,98.},{98.,-36.,102.},47.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{-124.+16.*K,-249.+47.*K,138.},{29.,5.,132.},63.,679};
        if (I==1) return Close(false,680);
        return {{24.+6.*K,-39.+6.*K,159.},{98.,0.,164.},57.,681};
    case Phase::Buzz: return Insert(682);
    case Phase::Reveal:
        if (!I) return V.Muted ? Edge(683):Shot{{25.,13.,11.},{103.,-22.,1.5},53.,684};
        if (I==1) return Close(false,685);
        return Close(true,686);
    case Phase::Choice: return {{-144.,15.,158.},{36.,-2.,141.},67.,687};
    case Phase::After:
        if (V.Pick==1)
        {
            if (I==1) return Insert(689);
            if (I==2) return {{81.,-154.+14.*K,140.},{21.,-51.,147.},60.,690};
            if (I==3) return Insert(691);
            return Close(I==4,I ? 692:688);
        }
        if (!I) return Edge(693);
        if (I==1 && V.Muted && LocalTime(V)>1.11f) return Insert(694,true);
        if (I==3) return Insert(696);
        return Close(I==1,I==1 ? 695:697);
    default:
        return {{-113.,206.+31.*K,141.},{28.,-4.,140.},63.,698};
    }
}
inline float Hush(const Take& V)
{
    return V.Now==Phase::Entry ? PosadkaFace::Beat(float(V.T),2.41f,3.24f,4.62f,5.42f):0.f;
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    PosadkaFace::Cue F;
    const float T=float(V.T),A=LocalTime(V),K=Lift(V);
    const float Speak=Speaking(V,Friend) ? Beat(A,0.f,.32f,2.22f,2.72f):0.f;
    const float W=V.Now==Phase::Entry ? Beat(T,.4f,1.31f,4.04f,5.64f):
        V.Now==Phase::Reveal ? Ramp(T,4.86f,6.25f):V.Now==Phase::Choice ? 1.f:
        V.Now==Phase::After ? 1.f-Ramp(T,.02f,.64f)+Beat(T,10.45f,11.73f,13.01f,14.f):0.f;
    const float Jump=V.Now==Phase::Reveal && !V.Muted ? Beat(T,0.f,.34f,.95f,2.15f):0.f;
    const float Read=std::max(K,ShowTape(V));
    const float Breath=float(std::sin(1.76*V.Clock));
    F.Glance=(Friend ? -1.f:1.f)*(.39f+.64f*W+.10f*Jump-.40f*Read+.034f*Breath);
    F.Pitch=-.042f-(Friend ? .42f:.54f)*Read+.027f*Breath-.08f*Speak;
    F.Squint=.14f+.12f*Speak+.05f*Breath-.12f*Jump;
    F.Tension=(Friend ? .79f:.52f)+.18f*Speak;
    F.Brow=-.31f-.21f*Speak+.54f*Jump+.10f*Breath;
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,A-.04f,2.67f);
        F.Round=std::clamp(.34f*Speak+.55f*F.Round,0.f,1.f);
        F.Jaw=std::min(F.Jaw,Friend ? .45f:.54f);
        if (!Friend) F.Jaw*=1.f-.52f*Hush(V);
    }
    if (Friend)
    {
        // На «капитану» взгляд отскакивает от двери, затем брови
        // сходятся, а на обрыве связи Утюг пытается ещё раз вдохнуть.
        const bool Alarm=V.Now==Phase::Reveal || V.Now==Phase::After;
        const float Start=V.Now==Phase::Reveal ? 5.35f:V.Pick==1 ? 10.88f:2.55f;
        const float Shock=Alarm ? Beat(T,Start,Start+.38f,Start+.99f,Start+2.69f):0.f;
        const float Frost=Alarm ? Beat(T,Start+.37f,Start+1.07f,Start+2.25f,Start+2.93f):0.f;
        F.Tension=Alarm ? 1.f:.87f;
        F.Brow=std::clamp(-.76f+1.34f*Shock-.17f*Frost,-1.f,1.f);
        F.Squint=.17f-.12f*Shock+.031f*Breath;
        F.Round*=.36f;
        F.Pitch+=.072f+.073f*Frost;
        F.Glance+=.62f*Frost;
        if (Speaking(V,true)) F.Jaw=std::max(F.Jaw,.31f*Frost);
    }
    return F;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace PosadkaReunion::Gesture;
    const auto F=Face(V,Friend);
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.84f*F.Glance;P.Pitch=F.Pitch;P.Shoulders=.12f*F.Glance;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.055f+.05f*(V.Now==Phase::Reveal ? PosadkaFace::Beat(float(V.T),0.f,.68f,4.46f,5.79f):0.f));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    if (!Friend)
    {
        const auto H=Receiver(V,false);
        auto Contact=H;
        Contact.Centre=H.Point(-.154f,0.f,0.f);
        PosadkaPassenger::Grip(Contact,Bones,-1.f);
        const auto Thumb=Get(Bones,24);
        const Vec Bind{-.1463f,.7826f,.0413f};
        const auto A=Axes::Read(Thumb);
        const float Angle=.081f-.120f*Touch(V);
        const float C=std::cos(Angle),S=std::sin(Angle);
        const float Roll=.52f*(1.f-Touch(V));
        const auto Tilt=[&](Vec P0)
        {
            return P0*std::cos(Roll)+Cross(H.Forward,P0)*std::sin(Roll)
                +H.Forward*(H.Forward.Dot(P0)*(1.f-std::cos(Roll)));
        };
        Axes{Tilt(A.X*C+A.Y*S),Tilt(A.Y*C+A.X*(-S)),Tilt(A.Z)}.Put(Bones,24,Bind,Thumb.Point(Bind));
        // Левая ладонь вполоборота к Утюгу. Правая остаётся на телефоне.
        Reach(Bones,1.f,{-.044f,1.354f,.226f},{.19f,.98f,.09f},
            {-.44f,.08f,.89f},Hush(V),-.7f);
    }
    else
    {
        if (Report(V))
        {
            auto Contact=Receiver(V,true);
            Contact.Centre=Contact.Point(-.173f,0.f,0.f);
            PosadkaPassenger::Grip(Contact,Bones,1.f);
            const auto Thumb=Get(Bones,23);
            const Vec Bind{.1463f,.7826f,.0413f};
            const auto A=Axes::Read(Thumb);
            const float C=std::cos(.0478f),S=std::sin(.0478f);
            Axes{A.X*C+A.Y*S,A.Y*C+A.X*(-S),A.Z}.Put(Bones,23,Bind,Thumb.Point(Bind));
        }
        const float Wait=V.Now==Phase::Reveal ? PosadkaFace::Beat(float(V.T),4.83f,5.84f,7.24f,8.37f):0.f;
        Reach(Bones,-1.f,{.026f,1.284f,.243f},{.69f,.15f,.47f},{.13f,-.81f,.38f},Wait,-.52f);
    }
    Layer.Clock=0.f;Layer.EyeYaw=.19f*F.Glance;Layer.EyePitch=.14f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
