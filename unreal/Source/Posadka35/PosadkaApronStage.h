// №73. Кадр с указателем всегда смотрит с той же стороны сетки, что и Царёв.
#pragma once
#include "PosadkaApronProps.h"
#include "PosadkaBenchHand.h"

namespace PosadkaApron
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,0.f,Friend ? -30.f:0.f,0.f};}
inline float Flinch(const Take& V)
{
    return V.Now==Phase::Call ? PosadkaFace::Beat(float(V.T),2.78f,3.17f,3.59f,4.96f):0.f;
}
inline float Silence(const Take& V)
{
    return V.Now==Phase::After ? PosadkaFace::Beat(float(V.T),6.82f,7.71f,9.12f,10.07f):0.f;
}
inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const int I=V.Part();
    const double U=Ramp(LocalTime(V),0.f,2.4f);
    const auto Close=[&](){return Shot{{119.-14.*U,42.,165.},{8.,0.,159.},49.,617};};
    const auto Board=[&](){return Shot{{35.,18.,168.},{46.,18.,104.},56.,619};};
    const auto Fence=[&](){return Shot{{-92.+17.*U,129.,174.},{106.,-56.,144.},61.,622};};
    const auto Listen=[&](){return Shot{{111.-12.*U,-59.,163.},{10.,0.,156.},51.,621};};
    const auto Across=[&](){return Shot{{148.-14.*U,86.,155.},{17.,0.,144.},64.,629};};
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{196.-25.*U,124.-21.*U,166.},{20.,-8.,139.},61.,616};
        if (I==1) return Close();
        return {{35.+4.*U,-47.,155.},{52.,-45.,103.},52.,618};
    case Phase::Standby:case Phase::Signal:return Board();
    case Phase::Cut:
        if (!I) return {{34.,19.,164.},{40.,18.,104.},51.,620};
        return I==1 ? Listen():Fence();
    case Phase::Guide:case Phase::Turn:
        return {{22.,-83.,152.},{185.,-83.,149.},78.,
            V.Now==Phase::Guide ? 623:V.Side==1 ? 624:625};
    case Phase::Call:
        if (!I) return Fence();
        if (I==1) return {{156.-9.*U,89.,151.},{-7.,-22.,135.},65.,626};
        if (I==2) return Listen();
        return {{94.-6.*U,33.,159.},{8.,0.,159.},52.,627};
    case Phase::Choose:return {{174.,-93.,151.},{16.,-12.,139.},62.,628};
    case Phase::After:
        if (!I) return Across();
        if (I==1) return Fence();
        if (I==2) return Close();
        if (I==3) return {{123.-14.*U,54.,148.},{15.,0.,145.},51.,630};
        return Listen();
    default:
    {
        const double Pull=Ramp(float(V.T),0.f,4.f);
        return {{-121.-37.*Pull,93.+29.*Pull,181.},{51.,-30.,142.},65.,631};
    }
    }
}
inline bool Speaking(const Take& V){return V.Audible() && V.Say().Actor==Voice::Tsarev;}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    using PosadkaFace::Ramp;
    PosadkaFace::Cue F;
    if (Friend) return F;
    const float T=LocalTime(V),D=float(V.T);
    const float Turn=V.Exit()==1 ? -1.f:1.f;
    const float Shock=V.Now==Phase::Call ? Beat(D,2.73f,2.84f,3.23f,3.59f):0.f;
    const float Loss=V.Now==Phase::Call ? Ramp(D,7.53f,8.25f):
        V.Now==Phase::Choose ? 1.f:V.Now==Phase::After ? 1.f-Ramp(D,0.f,.99f):0.f;
    const float Plea=V.Now==Phase::Call ? Beat(D,4.53f,5.17f,6.61f,7.28f):0.f;
    const float Still=Silence(V);
    const float Word=Speaking(V) ? Beat(T,.06f,.38f,1.43f,2.29f):0.f;
    F.Pitch=-.52f;
    if (V.Now==Phase::Entry)
    {
        F.Pitch+=.56f*Beat(D,.03f,.67f,4.12f,5.52f);
        F.Glance=Turn*.77f*Beat(D,.04f,.61f,3.26f,4.28f);
    }
    if (V.Now==Phase::Cut)
    {
        F.Pitch+=.59f*Ramp(D,.99f,3.02f);
        F.Glance=Turn*.76f*Ramp(D,4.17f,5.11f);
    }
    if (V.Now==Phase::Guide || V.Now==Phase::Turn)
    {
        F.Glance=Turn*.76f;
        F.Pitch=.07f;
    }
    if (V.Now==Phase::Call)
    {
        F.Glance=Turn*.76f*(1.f-Ramp(D,1.18f,2.26f))-.73f*Beat(D,2.74f,3.54f,4.22f,5.28f)-.31f*Plea;
        F.Pitch=.07f-.35f*Flinch(V)-.19f*Plea-.43f*Loss;
    }
    if (V.Now==Phase::Choose) F.Pitch=-.36f;
    if (V.Now==Phase::After)
    {
        F.Pitch=-.36f+.46f*Beat(D,.06f,.53f,1.76f,3.07f)-.23f*Still;
        F.Glance=Turn*.71f*Beat(D,.19f,.7f,1.96f,3.24f)+.32f*Beat(D,9.69f,10.31f,11.38f,12.f);
    }
    F.Pitch-=.06f*Word;
    F.Tension=std::min(1.f,.37f+.32f*Word+.49f*Plea+.61f*Loss+.58f*Shock+.42f*Still);
    F.Brow=std::clamp(-.26f-.36f*Word+.67f*Plea+.79f*Loss-.34f*Still,-1.f,1.f);
    F.Squint=std::max({.04f+.12f*Word+.14f*Loss+.12f*Still,Shock,
        V.Now==Phase::After ? Beat(D,7.68f,8.04f,8.41f,8.97f):0.f});
    if (Speaking(V))
    {
        PosadkaFace::Say(F,V.Say().Text,T-.04f,2.3f);
        if (F.Round<0.f) F.Round*=.19f;
    }
    return F;
}
inline float Reach(const Take& V)
{
    return V.Now==Phase::Cut ? PosadkaFace::Beat(float(V.T),0.f,.18f,.66f,1.36f):0.f;
}
inline Site Pad(const Take& V)
{
    const auto P=Place(V,Button);
    return {P.X,P.Y,P.Z+1.25};
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones || Friend) return 0.f;
    using PosadkaFace::Beat;
    const float Clock=float(std::fmod(V.Clock,2512.)),D=float(V.T),T=LocalTime(V);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,false,false);
    const auto F=Face(V,false);
    const float Duck=Flinch(V),Still=Silence(V),Push=Reach(V);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.84f*F.Glance;P.Shoulders=.19f*F.Glance;
    P.Pitch=F.Pitch+.18f*Push+.07f*Still;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.047f-.18f*F.Pitch+.36f*Duck+.13f*Push+.32f*Still);
    // Царёв прижимает ладонь к уху, пытаясь разобрать ответ на фоне музыки.
    // После очереди рука задерживается там, затем медленно опускается.
    const float Ear=V.Now==Phase::Cut ? Beat(D,1.21f,2.13f,4.26f,5.42f):
        V.Now==Phase::Call ? Beat(D,4.87f,5.61f,7.48f,9.42f):0.f;
    for (bool Left:{true,false})
    {
        const float K=Left ? 0.f:Push,Rest=1.f-K,S=Left ? 1.f:-1.f;
        const auto A=Pad(V);
        const PosadkaRig::Vec Goal{float(-A.Y*.01),float(A.Z*.01)+.19f*Rest,float(A.X*.01)};
        const float Speak=Speaking(V) && !Left ? Beat(T,.04f,.68f,1.06f,1.91f):0.f;
        PosadkaBenchHand::Hand(Left,Bones,K,Goal,T,Speak,0.f);
        if (Rest>0.f)
            PosadkaReunion::Gesture::Reach(Bones,S,{S*.253f,1.162f+.04f*Speak,.074f+.032f*Speak},
                {-S*.22f,-.83f,.52f},{.38f,-S*.46f,S*.52f},Rest*Rest*(1.f-.21f*Speak),-.81f);
        if (Left && Ear>0.f)
            PosadkaReunion::Gesture::Reach(Bones,S,{.149f+.16f*(1.f-Ear),1.495f,.090f},
                {-.13f,.94f,-.23f},{-.93f,-.27f,.17f},Ear,-.47f);
        if (Left && Duck>0.f)
            PosadkaReunion::Gesture::Reach(Bones,S,{.21f,1.51f,.265f},
                {-.44f,.87f,.16f},{.91f,.21f,.14f},Duck,-.54f);
        if (!Left && Still>0.f)
        {
            // Сначала отводит руку от клавиш и только потом закрывает глаза.
            const float Up=PosadkaFace::Ramp(Still,0.f,.54f);
            PosadkaReunion::Gesture::Reach(Bones,S,{-.196f,1.347f,.118f},
                {.28f,.85f,.46f},{.16f,-.57f,.83f},Up,-.72f);
            PosadkaReunion::Gesture::Reach(Bones,S,{-.101f,1.49f,.286f},
                {.63f,.72f,-.27f},{.37f,-.28f,.94f},PosadkaFace::Ramp(Still,.43f,1.f),-.31f);
        }
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.38f*F.Glance,-.25f,.25f);
    Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
