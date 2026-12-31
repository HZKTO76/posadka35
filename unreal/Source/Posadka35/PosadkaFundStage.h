// №59 «Общак». По одну сторону оси друзей. Между двумя взглядами
// Утюг сам подвигает договор, Царёв нажимает клавишу подсчёта.
#pragma once
#include "PosadkaFundProps.h"
#include "PosadkaBenchHand.h"

namespace PosadkaFund
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,Friend ? 50.f:-50.f,0.f,0.f};}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-2.4*V.Part(),0.,2.4));}
inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const double U=Ramp(LocalTime(V),0.f,2.4f);
    const auto Close=[&](bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{107.-11.*U,-28.*S,163.-3.*U},{6.,44.*S,157.},42.,Friend ? 363:362};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!V.Part()) return {{222.-23.*U,41.-25.*U,161.+10.*U},{5.,0.,142.},55.,361};
        return Close(V.Part()==2);
    case Phase::Bench:return {{36.,0.,245.},{67.,0.,98.},52.,364};
    case Phase::Inspect:
        if (V.Part()) return Close(V.Item==1);
        if (V.Item==1) return {{47.+6.*U,-51.+8.*U,169.},{60.,-32.,106.},48.,365};
        return {{49.+7.*U,55.-10.*U,158.},{60.,32.,94.},49.,366};
    case Phase::Choose:return {{27.,-5.,206.},{62.,0.,98.},66.,367};
    case Phase::Answer:
        if (!V.Part()) return {{39.+10.*U,-6.+4.*U,167.},{60.,0.,96.5},60.,368};
        if (V.Part()==1)
        {
            // Малый ход камеры помогает увидеть, в какую сторону пошёл ключ.
            const double Y=32.+.38*Slide(V);
            return {{48.+8.*U,Y+5.,166.},{59.,Y,94.},59.,369};
        }
        return Close(false);
    case Phase::Review:
        if (!V.Part())
        {
            const auto P=Place(V,Ledger);
            return {{59.+5.*U,P.Y*.5,179.},{65.,P.Y*.5,94.},57.,370};
        }
        // Отъезд завершается на двух лицах. Давать ответ можно без таймера.
        return {{179.+22.*U,-21.+18.*U,167.-4.*U},{10.,0.,143.},58.,371};
    default:return {{215.,0.,145.},{8.,0.,145.},56.,361};
    }
}

inline bool Speaking(const Take& V,bool Friend)
{
    return V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}

inline float Meet(const Take& V,float Delay)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)-Delay;
    switch (V.Now)
    {
    case Phase::Entry:return Beat(T,1.57f,2.29f,6.04f,6.98f);
    case Phase::Inspect:return Beat(T,1.82f,2.54f,3.64f,4.58f);
    case Phase::Answer:return Beat(T,4.11f,4.89f,6.02f,6.98f);
    case Phase::Review:return Beat(T,1.81f,2.61f,3.82f,4.65f);
    default:return 0.f;
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const bool Talk=Speaking(V,Friend);
    const float T=LocalTime(V),D=float(V.T),S=Friend ? -1.f:1.f;
    const float Listen=Meet(V,0.f);
    const float W=Beat(T,.04f,.36f,1.62f,2.33f);
    const bool Decided=V.Now==Phase::Answer || V.Now==Phase::Review;
    const bool Short=Decided && V.Amount()<2000000;
    const bool Together=Decided && V.Pick==3;
    const float Furrow=Short && !Together ? .56f:.19f;
    const float Read=V.Now==Phase::Answer ? Beat(D,0.f,.47f,1.59f,2.31f):0.f;
    const float Desk=.27f+.35f*Read;
    F.Glance=S*(Desk+(.99f-Desk)*Listen);
    F.Pitch=-.52f*(1.f-Listen);
    const float Nod=Beat(T,.56f,.83f,.95f,1.33f);
    F.Pitch-=(Talk ? .076f:.042f)*Nod;
    F.Tension=Furrow*W;
    F.Brow=Talk ? (.16f-Furrow)*W+.34f*Nod:(Friend ? -.57f:.31f)*W;
    F.Squint=(.045f+.19f*Furrow)*W;
    if (Together)
    {
        const float Grin=V.Now==Phase::Review ? Beat(D,1.68f,2.83f,3.56f,4.66f):
            Beat(D,4.39f,5.12f,5.61f,6.79f);
        F.Smile=(Friend ? .42f:.26f)*Grin;
        F.Squint+=.12f*Grin;
        F.Brow+=.22f*Grin;
    }
    if (Talk) PosadkaFace::Say(F,V.Say().Text,T-.04f,2.30f);
    return F;
}

inline float Press(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float D=float(V.T);
    if (V.Now==Phase::Inspect && (V.Item==2)==Friend)
        return Friend ? Beat(D,.03f,.82f,1.64f,2.31f):Beat(D,.02f,.70f,1.50f,2.19f);
    if (V.Now==Phase::Answer)
        return Friend ? Beat(D,1.61f,2.32f,3.68f,4.39f):Beat(D,.02f,.68f,.95f,1.54f);
    return 0.f;
}
inline PosadkaRig::Vec Pad(const Take& V,bool Friend)
{
    if (Friend)
    {
        const auto A=Place(V,Key);
        return {float(A.X),float(A.Y),float(A.Z+1.32)};
    }
    return V.Now==Phase::Answer ? PosadkaRig::Vec{49.f,0.f,96.5f}:PosadkaRig::Vec{56.f,-32.f,106.f};
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    const float K=Press(V,Friend),S=Friend ? -1.f:1.f;
    const float D=float(V.T),T=LocalTime(V);
    // Глаза опережают шею на 120 мс. Плечо запаздывает ещё на 60 мс.
    const float Head=Meet(V,.12f),Chest=Meet(V,.18f);
    const float Desk=.27f+(V.Now==Phase::Answer ? .35f*Beat(D,.09f,.56f,1.68f,2.40f):0.f);
    auto& P=Layer.Posture;
    P.Focus=1.f; P.Turn=S*(Desk+(.99f-Desk)*Head);
    P.Shoulders=S*(.09f*(1.f-Chest)+.36f*Chest);
    P.Pitch=F.Pitch+.52f*(Head-Meet(V,0.f))+.09f*K;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.035f-.17f*P.Pitch+.14f*K);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const auto A=Pad(V,Friend);
    const PosadkaRig::Vec Goal{(Where(Friend).Y-A.Y)*.01f,A.Z*.01f,A.X*.01f};
    const bool Gesture=V.Now!=Phase::Inspect && V.Now!=Phase::Answer && Speaking(V,Friend);
    const float Speak=Gesture ? Beat(T,.04f,.68f,1.06f,1.91f):0.f;
    const float Pull=Friend && V.Now==Phase::Review ? Beat(D,1.16f,1.68f,1.93f,2.35f):0.f;
    PosadkaBenchHand::Hand(Friend,Bones,K,Goal,T,Speak,Pull);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.44f*F.Glance+.72f*S*(Meet(V,0.f)-Head),-.245f,.245f);
    Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
