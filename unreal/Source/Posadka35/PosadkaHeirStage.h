// №65. Точка зрения Ромы на берегу. На обратной врезке Утюг
// держит телефон тем же захватом, что и в «Ровно восемь».
#pragma once
#include "PosadkaHeirProps.h"
#include "PosadkaOpenAirStage.h"
#include "PosadkaPassenger.h"

namespace PosadkaHeir
{
using PosadkaFirst::Shot;
inline PosadkaFirst::Mark Where(const Take&,bool Friend)
{
    const auto P=Friend ? Mate:Writer;
    return {float(P.X),float(P.Y),0.f,0.f};
}
namespace Acting
{
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline float Local(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline float MeetEyes(const Take& V,bool Friend,float Delay)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)-Delay-(Friend ? .04f:.21f);
    switch (V.Now)
    {
    case Phase::Entry:return Beat(T,.32f,1.29f,1.43f,2.38f);
    case Phase::Found:return Beat(T,1.76f,2.94f,3.42f,4.71f)+Beat(T,6.66f,7.47f,8.39f,9.31f);
    case Phase::Call:return Beat(T,4.03f,5.05f,6.02f,6.95f);
    default:return 0.f;
    }
}
inline float Down(const Take& V,bool Friend,float Delay)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)-Delay;
    if (V.Now==Phase::Call) return Beat(T,.02f,.69f,3.61f,4.53f);
    if (V.Now==Phase::Desk || V.Now==Phase::Choose) return 1.f;
    if (V.Now==Phase::Play) return 1.f-.65f*Beat(T,3.17f,3.66f,4.13f,4.74f);
    if (V.Now==Phase::Entry) return Beat(T,2.57f,3.38f,5.38f,6.22f);
    if (V.Now==Phase::Found) return Beat(T,.03f,.32f,.69f,1.29f);
    if (V.Now==Phase::Copying) return Beat(T,Friend ? 1.21f:.12f,1.96f,3.79f,4.62f);
    return 0.f;
}
inline float Look(const Take& V,bool Friend,float Delay)
{
    const float Turn=MeetEyes(V,Friend,Delay),Read=Down(V,Friend,Delay);
    const float Forward=Friend ? -.39f:.01f;
    const float Aim=V.Now==Phase::Call ? (Friend ? -.012f:.94f):(Friend ? -.47f:.117f);
    return Forward+(Aim-Forward)*Read+((Friend ? -.965f:1.052f)-Forward)*Turn;
}
inline PosadkaPassenger::Mount Receiver(const Take& V)
{
    const auto P=Pocket(V);
    PosadkaPassenger::Mount Grip({0,0,0,float(Pitch(V,Phone)),0,0,0,0});
    Grip.Centre={float(Mate.Y-P.Y)*.01f,float(P.Z)*.01f,float(P.X-Mate.X)*.01f};
    return Grip;
}
}

inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const double U=Ramp(Acting::Local(V),0.f,2.4f);
    const auto Close=[&](int Cut,bool Friend)
    {
        const auto P=Friend ? Mate:Writer;
        return Shot{{P.X+119.-13.*U,Friend ? 47.-6.*U:24.-11.*U,155.+6.*U},
            {P.X+6.,P.Y+(Friend ? -6.:5.),157.5},43.,Cut};
    };
    const auto Two=[&](int Cut)
    {
        return Shot{{63.-9.*U,18.+9.*U,145.+12.*U},{-159.,44.,144.},61.,Cut};
    };
    const auto Hands=[&](int Cut,double Fov)
    {
        const auto P=Device(V,{-.96,0.,6.52});
        return Shot{{P.X+25.,P.Y-2.6,P.Z+11.2},P,Fov,Cut};
    };
    const int I=V.Part();
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{453.-83.*U,324.-65.*U,386.-77.*U},{-319.,-33.,113.},65.,463};
        if (I==1) return Hands(464,46.);
        return Close(465,false);
    case Phase::Desk:return Hands(466,37.);
    case Phase::Play:return Hands(467,36.-3.*Ramp(float(V.T),0.f,4.8f));
    case Phase::Miss:return Two(468);
    case Phase::Found:
        if (!I) return Two(469);
        if (I==1) return Close(470,false);
        if (I==2) return {{-835.-88.*U,375.+26.*U,338.-52.*U},{-3724.,437.,61.},56.,471};
        return Close(472,true);
    case Phase::Choose:return Two(473);
    case Phase::Copying:
        if (!I) return Close(474,false);
        return Hands(475,32.);
    case Phase::Call:
        if (!I) return {{-28.-13.*U,52.-9.*U,131.+6.*U},{Mate.X+19.,Mate.Y,144.},52.,476};
        if (I==1)
        {
            const auto P=Pocket(V);
            return {{P.X-18.,P.Y+.13,P.Z+8.41},P,64.,477};
        }
        return Two(478);
    default:return {{134.,23.,152.},{-154.,46.,139.},56.,479};
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using namespace Acting;
    using PosadkaFace::Beat;
    const float T=Local(V),D=float(V.T),Read=Down(V,Friend,0.f),LookAt=MeetEyes(V,Friend,0.f);
    const bool Talk=Speaking(V,Friend),Alert=V.Now==Phase::Call || V.Now==Phase::Found;
    const float K=Beat(T,.05f,.63f,1.26f,2.36f);
    const float Catch=V.Now==Phase::Play && V.Hit ? Beat(D,3.22f,3.51f,3.65f,4.59f):0.f;
    PosadkaFace::Cue F;
    F.Glance=Look(V,Friend,0.f);
    F.Pitch=-Read*(V.Now==Phase::Call && Friend ? .428f:.172f)+.102f*Catch-(Talk ? .066f*K:0.f);
    F.Brow=(Alert ? -.43f:-.17f)*K+.51f*Catch;
    F.Squint=.19f*Read+.09f*K;
    F.Tension=(Alert ? .49f:.27f)*K+.17f*LookAt+.31f*Catch;
    if (Talk)
    {
        PosadkaFace::Say(F,V.Say().Text,T-.04f,2.28f);
        F.Jaw*=Friend ? .63f:.78f;
        if (Friend && F.Round<0.f) F.Round*=.35f;
    }
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Acting;
    const auto F=Face(V,Friend);
    const float T=Local(V),Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;
    P.Turn=Look(V,Friend,.11f);
    P.Shoulders=(Friend ? .19f:.31f)*Look(V,Friend,.19f);
    P.Pitch=F.Pitch+.19f*(Down(V,Friend,0.f)-Down(V,Friend,.11f));
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.028f-.091f*P.Pitch);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    if (Friend)
    {
        const auto Mount=Receiver(V);
        for (float Side:{1.f,-1.f}) PosadkaPassenger::Grip(Mount,Bones,Side);
    }
    else if (Speaking(V,false) || V.Now==Phase::Call)
    {
        const float W=V.Now==Phase::Call ? PosadkaFace::Beat(float(V.T),5.03f,5.86f,6.26f,7.17f):
            PosadkaFace::Beat(T,.06f,.69f,1.34f,2.32f);
        const float S=V.Now==Phase::Entry ? 1.f:-1.f;
        PosadkaOpenAir::Conduct(Bones,S,W,{S*.242f,1.212f,.284f},{-.31f*S,.214f,1.f});
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.42f*F.Glance+.67f*(F.Glance-P.Turn),-.245f,.245f);
    Layer.EyePitch=.51f*F.Pitch+.49f*(F.Pitch-P.Pitch);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}

inline float Dimmer(const Take& V,int I)
{
    if (I==4) return Display(V) ? .24f:1.f;
    if (I==5) return float(.27+.73*Lift(V));
    if (I==6 || I==7) return float(1.+.17*std::sin(V.Clock*3.28+I));
    return 1.f;
}
}
