// №67 «Ниже некуда». Держим ось показа. Читырка и судья слева,
// соперник и Бпанчик справа. В кадре только настоящий риг Утюга.
#pragma once
#include "PosadkaMeetProps.h"
#include "PosadkaContractStage.h"
#include "PosadkaBenchHand.h"

namespace PosadkaMeet
{
using PosadkaFirst::Shot;
inline PosadkaFirst::Mark Where(const Take&,bool Friend)
{
    return Friend ? PosadkaFirst::Mark{-178.f,-12.f,0.f,180.f}:
                    PosadkaFirst::Mark{0.f,0.f,0.f,0.f};
}

namespace Acting
{
inline float Local(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline bool Speaking(const Take& V){return V.Audible() && V.Say().Actor==Voice::Utug;}
// Глаз опережает голову, плечи следуют за поворотом. При ответе
// сохраняем адресата, при паузе переводим взгляд на пульт.
inline float Aim(const Take& V,int I)
{
    Voice A=V.Say(I).Actor;
    if (A==Voice::Utug)
    {
        if (I) A=V.Say(I-1).Actor;
        else if (V.Now==Phase::Answer) A=V.Pick==2 ? Voice::Engineer:Voice::Bpanchik;
    }
    return A==Voice::Engineer ? .48f:A==Voice::Bpanchik ? -.51f:-.055f;
}
inline float Down(const Take& V,float Delay)
{
    const float T=float(V.T)-Delay;
    switch (V.Now)
    {
    case Phase::Entry:return PosadkaFace::Ramp(T,7.43f,8.13f);
    case Phase::Dial:case Phase::Miss:return 1.f;
    case Phase::Mark:return 1.f-PosadkaFace::Ramp(T,.09f,.57f);
    case Phase::Choose:return PosadkaFace::Ramp(T,.17f,.92f)*.58f;
    case Phase::Answer:return .58f*(1.f-PosadkaFace::Ramp(T,.02f,.55f));
    default:return 0.f;
    }
}
inline float Look(const Take& V,float Delay)
{
    const float L=Local(V)-Delay;
    const float A=Aim(V,V.Part()-1),B=Aim(V,V.Part());
    const float D=Down(V,Delay);
    return (A+(B-A)*PosadkaFace::Ramp(L,.02f,.37f))*(1.f-D)-.27f*D;
}
inline float Hold(const Take& V)
{
    if (V.Now==Phase::Entry) return PosadkaFace::Ramp(float(V.T),7.46f,8.36f);
    if (V.Now==Phase::Mark) return 1.f-PosadkaFace::Ramp(float(V.T),.18f,1.27f);
    return V.Now==Phase::Dial || V.Now==Phase::Miss ? 1.f:0.f;
}
}

inline Shot Camera(const Take& V)
{
    const auto I=V.Part();
    const double U=PosadkaFace::Ramp(Acting::Local(V),0.f,float(Seconds));
    const auto Close=[&](int Cut,double Angle,double Fov)
    {
        const auto Direction=Acting::Aim(V,I);
        const double Y=Direction>.2f ? -23.:Direction<-.2f ? -.5:-8.;
        return Shot{{-296.+11.*U,-12.+Angle,157.+2.*U},{-187.,Y,160.8},Fov,Cut};
    };
    const auto Gauge=[](int Cut)
    {
        // Неподвижная камера. Десятая доля сантиметра на шкале соответствует
        // миллиметру хода, направление делений совпадает с ходом кузова.
        return Shot{Sill(66.,132.,16.25),Sill(66.,90.,15.27),38.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I && V.T<1.04) return {{-888.+65.*U,-47.,185.-34.*U},{21.,0.,138.},79.,506};
        if (!I) return Close(507,-24.,41.);
        if (I==1) return {{-476.+24.*U,-138.-38.*U,76.-24.*U},{-18.,-323.,74.},63.,508};
        if (I==2) return {Sill(112.-16.*U,226.,43.-14.*U),Sill(75.,83.,29.),53.,518};
        return {{-261.+7.*U,39.,138.},{-217.,6.,108.},49.,509};
    case Phase::Dial:return Gauge(510);
    case Phase::Miss:return Gauge(511);
    case Phase::Mark:
        if (!I) return V.Measured ?
            Shot{Sill(98.+23.*U,214.,20.),Sill(92.,82.,26.),56.,512}:Close(519,-39.,41.);
        if (I==1) return {{Crack.X-48.+12.*U,Crack.Y-23.,21.-7.*U},{Crack.X,Crack.Y,4.},43.,513};
        return {{-499.+22.*U,118.+45.*U,67.},{2.,317.,66.},60.,514};
    case Phase::Choose:return {{-379.,31.,146.},{-197.,-14.,139.},59.,515};
    case Phase::Answer:
        if (!I) return Close(516,V.Pick==2 ? -30.:36.,43.);
        if (I==1)
        {
            if (V.Pick==2) return {{Cup.X-77.+6.*U,Cup.Y-33.,121.},{Cup.X,Cup.Y,116.4},57.,517};
            if (V.Pick==3) return {{-187.+32.*U,110.,155.},{387.,311.,162.},52.,520};
            return {{-394.+31.*U,239.,44.+11.*U},{-151.,259.,52.},56.,521};
        }
        return Close(522,25.,39.);
    case Phase::Kin:
        if (!I) return {{-374.+16.*U,-81.,142.},{-189.,-18.,140.},47.,523};
        if (I==1) return Close(524,23.,39.);
        if (I==2) return {{-403.+22.*U,74.,164.},{-192.,-1.,141.},46.,525};
        return Close(526,-12.,41.);
    default:return {{-856.,61.,145.},{18.,0.,122.},78.,527};
    }
}

inline float Dimmer(const Take& V,int I)
{
    using PosadkaFace::Beat;
    if (I==6) return V.Now==Phase::Dial || V.Now==Phase::Miss ? 1.f:.6f;
    if (I==7) return V.Now==Phase::Mark ? .47f+.58f*Beat(float(V.T),1.96f,2.48f,4.55f,5.52f):.47f;
    if (I==8) return V.Now==Phase::Kin ? 1.f+.33f*Beat(float(V.T),2.12f,3.39f,8.71f,9.56f):1.f;
    return 1.f;
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using namespace Acting;
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    if (!Friend) return F;
    const float T=Local(V),D=float(V.T),Read=Down(V,0.f);
    const float Stress=Beat(T,.085f,.53f,1.17f,2.29f);
    const float Surprise=V.Now==Phase::Kin ? Beat(D,2.56f,3.01f,3.58f,4.51f):
        V.Now==Phase::Mark ? Beat(D,2.49f,2.87f,3.31f,4.21f):0.f;
    const float Grin=V.Now==Phase::Kin ? Beat(D,3.31f,4.31f,5.17f,6.97f):
        V.Now==Phase::Answer && V.Pick==2 ? Beat(D,3.21f,4.21f,4.68f,6.03f):0.f;
    F.Glance=Look(V,0.f);F.Pitch=-.51f*Read+.13f*Surprise-.054f*Stress;
    F.Squint=.16f*Read+.15f*Grin+.079f*Stress;
    F.Tension=.17f+.33f*Stress+.17f*Read;
    F.Brow=-.29f*Stress+.86f*Surprise-.26f*Read;
    F.Smile=.39f*Grin;
    if (Speaking(V))
    {
        PosadkaFace::Say(F,V.Say().Text,T-.04f,2.28f);
        F.Jaw*=.64f;
        if (F.Round<0.f) F.Round*=.35f;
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
    if (Friend)
    {
        P.Turn=Look(V,.113f);
        P.Shoulders=.21f*Look(V,.19f);
        P.Pitch=F.Pitch+.51f*(Down(V,0.f)-Down(V,.117f));
    }
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.024f-.171f*P.Pitch);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    if (Friend)
    {
        if (Speaking(V))
            PosadkaContract::Indicate(Bones,-1.f,PosadkaFace::Beat(T,.13f,.8f,1.24f,2.19f),
                V.Now==Phase::Answer,V.Now==Phase::Kin);
        // Кончик среднего пальца следует за качающейся кнопкой в мировых
        // координатах. Локальные оси рига в метрах соответствуют Y,Z,-X.
        const auto H=Place(V,Valve);
        const auto A=Where(V,true);
        PosadkaBenchHand::Hand(true,Bones,Hold(V),{.01f*float(H.Y-A.Y),.01f*float(H.Z),
            .01f*float(A.X-H.X)},T,Speaking(V) ? .43f*PosadkaFace::Beat(T,.12f,.93f,1.14f,2.13f):0.f,0.f);
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.39f*F.Glance+.69f*(F.Glance-P.Turn),-.246f,.246f);
    Layer.EyePitch=.51f*F.Pitch+.49f*(F.Pitch-P.Pitch);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
