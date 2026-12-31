// №71. «Слишком громко». Положение друзей как в предыдущем гаражном
// эпизоде. Голоса Антона и Бпанчика идут через динамик пульта.
#pragma once
#include "PosadkaRelayProps.h"
#include "PosadkaBenchHand.h"

namespace PosadkaRelay
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,Friend ? 50.f:-50.f,0.f,0.f};}
inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const int I=V.Part();
    const double U=Ramp(LocalTime(V),0.f,2.4f);
    const auto Close=[&](bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{109.-12.*U,-29.*S,161.-3.*U},{6.,44.*S,159.},47.,Friend ? 585:586};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{284.-48.*U,-66.+14.*U,161.+11.*U},{-36.,3.,139.},54.,584};
        if (I==3) return {{171.-12.*U,8.+22.*U,156.},{5.,0.,146.},67.,587};
        return Close(I==1);
    case Phase::Dial:return {{32.,-31.,179.},{60.,-31.,106.},60.,588};
    case Phase::Listen:
        if (V.Band!=V.Code || V.T+.000001<.79)
            return {{27.+4.*Ramp(float(V.T),0.f,.79f),-31.,174.},{58.,-31.,107.},63.,589};
        if (V.T+.000001<1.55) return {{40.+2.*U,41.,167.},{45.,41.,104.},59.,590};
        return {{35.,-31.,154.},{69.,-31.,105.},51.,591};
    case Phase::Miss:return {{123.,-48.,161.},{7.,44.,158.},43.,592};
    case Phase::Find:
        if (!I) return {{161.+26.*U,-14.,173.-6.*U},{5.,0.,146.},68.,593};
        if (I==1) return {{35.+3.*U,-48.,161.},{59.,-40.,105.},51.,594};
        return Close(I!=3);
    case Phase::Choose:return {{31.,0.,213.},{54.,0.,104.},58.,595};
    case Phase::Answer:
        if (!I) return V.Pick==1 ? Shot{{26.+3.*U,-19.,169.},{47.,-19.,106.},57.,596}:
            Shot{{24.+4.*U,21.,168.},{49.,21.,107.},55.,597};
        if ((V.Pick==2 && I==4) || (V.Pick==1 && (I==2 || I==4)))
            return {{175.+13.*U,-3.+21.*U,158.},{4.,0.,144.},64.,598};
        return Close(I==5 || (V.Pick==1 ? I==4:I==1 || I==3));
    case Phase::Review:
    {
        const double Pull=Ramp(float(V.T),0.f,3.2f);
        return {{189.+43.*Pull,-3.-34.*Pull,164.+16.*Pull},{5.,0.,144.},61.,599};
    }
    default:return {{220.,0.,152.},{6.,0.,144.},56.,584};
    }
}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline float Meet(const Take& V,float Delay)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)-Delay;
    switch (V.Now)
    {
    case Phase::Entry:return Beat(T,.73f,1.61f,5.25f,6.98f)+Beat(T,7.15f,7.92f,8.42f,9.32f);
    case Phase::Miss:return Beat(T,.09f,.54f,1.4f,2.14f);
    case Phase::Find:return Beat(T,3.68f,4.87f,5.95f,6.87f)+Beat(T,9.21f,9.96f,10.97f,11.7f);
    case Phase::Answer:return Beat(T,5.76f,6.97f,8.27f,9.34f)+Beat(T,11.94f,12.55f,13.31f,14.06f);
    case Phase::Review:return PosadkaFace::Ramp(T,.37f,1.62f);
    default:return 0.f;
    }
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const bool Talk=Speaking(V,Friend);
    const float T=LocalTime(V),D=float(V.T),S=Friend ? -1.f:1.f;
    const float Listen=Meet(V,0.f),Word=Beat(T,.04f,.36f,1.62f,2.3f);
    const bool Radio=V.Say().Actor==Voice::Anton || V.Say().Actor==Voice::Bpanchik;
    const float News=V.Now==Phase::Find ? Beat(D,7.17f,8.14f,10.69f,11.93f):
        V.Now==Phase::Answer ? Beat(D,2.23f,2.84f,11.45f,14.11f):0.f;
    const float Desk=Friend && Radio ? .74f:V.Now==Phase::Listen ? .25f:.37f;
    F.Glance=S*(Desk+(.99f-Desk)*Listen);
    const float Nod=Beat(T,.54f,.88f,1.13f,1.52f);
    F.Pitch=-.47f*(1.f-Listen)-(Talk ? .068f:.029f)*Nod+.051f*News;
    F.Tension=(Friend ? .34f:.23f)+.28f*Word+.35f*News;
    F.Brow=Talk ? (.22f-F.Tension)*Word+.25f*Nod:(Friend ? -.44f:.26f)*Word-.32f*News;
    F.Squint=.18f*Word+.13f*News;
    if (Talk) PosadkaFace::Say(F,V.Say().Text,T-.04f,2.30f);
    F.Jaw*=.77f;
    if (Friend && F.Round<0.f) F.Round*=.32f;
    if (Friend && V.Now==Phase::Find)
    {
        // При словах о фальшивках Утюг проверяет взгляд Царёва.
        // Сжатые углы губ, сведённые брови, выдох после приказа лететь.
        const float Shock=Beat(D,3.61f,4.78f,11.46f,11.94f);
        F.Tension+=Shock*(1.f-F.Tension);
        F.Brow=std::max(-1.f,F.Brow-.42f*Shock);
        F.Pitch-=.19f*Shock;
        F.Round+=.18f*Shock;
        if (!Talk) F.Jaw=.105f*Beat(D,9.65f,10.19f,10.92f,11.55f);
    }
    return F;
}

inline float TuneTime(const Take& V)
{
    return float(V.Now==Phase::Listen ? V.T:V.Now==Phase::Find ? V.Heard+V.T:V.Now==Phase::Miss ? V.Heard:3.);
}
inline float Reach(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    if (V.Now==Phase::Listen || V.Now==Phase::Find || V.Now==Phase::Miss)
    {
        // Раннее E не должно возвращать обе кисти в покой за один кадр.
        const float T=TuneTime(V);
        const float Fade=V.Now==Phase::Miss ? 1.f-PosadkaFace::Ramp(float(V.T),0.f,.56f):1.f;
        if (!Friend) return Fade*Beat(T,0.f,.24f,.63f,1.24f);
        if (V.Band==V.Code) return Fade*Beat(T,.25f,.86f,1.56f,2.23f);
    }
    if (V.Now==Phase::Answer && (V.Pick==2)==Friend)
        return Beat(float(V.T),0.f,.28f,1.4f,2.21f);
    return 0.f;
}
inline Site Pad(const Take& V,bool Friend)
{
    if (V.Now==Phase::Answer)
    {
        if (Friend) return Place(V,RecordLamp);
        const auto A=Place(V,Button);
        return {A.X,A.Y,A.Z+1.51};
    }
    if (Friend)
    {
        // Два коротких контакта с дубовой столешницей за 400 мс.
        const float T=TuneTime(V);
        const double Drop=PosadkaFace::Beat(T,.87f,1.f,1.04f,1.16f)+PosadkaFace::Beat(T,1.27f,1.4f,1.44f,1.56f);
        return {49.,42.,100.+3.42*(1.-Drop)};
    }
    const double A=Rotation(V,Wheel)*.017453292519943295;
    return {49.-2.48*std::sin(A),-31.+2.48*std::cos(A),109.24};
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    const float K=Reach(V,Friend),S=Friend ? -1.f:1.f;
    const float T=LocalTime(V);
    const float Head=Meet(V,.12f),Chest=Meet(V,.18f),Eyes=Meet(V,0.f);
    auto& P=Layer.Posture;
    P.Focus=1.f; P.Turn=F.Glance+.7f*S*(Head-Eyes);
    P.Shoulders=S*(.09f*(1.f-Chest)+.36f*Chest);
    P.Pitch=F.Pitch+.47f*(Head-Eyes)+.09f*K;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.035f-.17f*P.Pitch+.15f*K);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const auto A=Pad(V,Friend);
    const float Rest=1.f-K;
    const PosadkaRig::Vec Goal{float((Where(Friend).Y-A.Y)*.01),float(A.Z*.01)+.203f*Rest,float(A.X*.01)};
    const float Speak=Speaking(V,Friend) ? Beat(T,.04f,.68f,1.06f,1.91f):0.f;
    PosadkaBenchHand::Hand(Friend,Bones,K,Goal,T,Speak,0.f);
    if (Rest>0.f)
        PosadkaReunion::Gesture::Reach(Bones,-S,{-S*.239f,1.13f+.047f*Speak,.094f+.038f*Speak},
            {S*.22f,-.83f,.52f},{.38f,S*.46f,-S*.52f},Rest*Rest*(1.f-.22f*Speak),-.85f);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.44f*F.Glance+.72f*S*(Eyes-Head),-.245f,.245f);
    Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
