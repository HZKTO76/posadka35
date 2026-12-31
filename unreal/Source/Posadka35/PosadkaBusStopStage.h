// №54 «До звонка». Утюг ведёт съёмку рейса, Царёв принимает решение.
// Оси сцены в см UE. Полка X=44..72, актёры лицом к +X. Риг в метрах.
#pragma once
#include "PosadkaBusStopDesk.h"
#include "PosadkaBusStopProps.h"
#include "PosadkaFirstPose.h"
#include "PosadkaBenchHand.h"

namespace PosadkaBusStop
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,Friend ? 38.f:-38.f,0.f,0.f};}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-2.*V.Part(),0.,2.));}

inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const double U=Ramp(LocalTime(V),0.f,2.f);
    const int I=V.Part();
    const auto Close=[&](bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{98.-8.*U,-13.*S,158.+6.*U},{9.,S*37.,158.},42.,Friend ? 321:322};
    };
    const auto Phone=[](double K)
    {
        return Shot{{39.+5.*K,16.+4.*K,146.-7.*K},{55.,20.,102.8},53.,323};
    };
    const auto Page=[](double K)
    {
        return Shot{{38.+3.*K,-21.+K,163.-7.*K},{57.5,-20.,102.},65.,324};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        // Оба силуэта обрамляют номер рейса. Вика вступает с телефона.
        if (!I) return {{-76.+12.*U,-3.+3.*U,173.-3.*U},{275.,-4.,159.},68.,318};
        if (I==1) return {{157.-16.*U,42.-16.*U,150.+5.*U},{2.,0.,148.},61.,319};
        return Close(false);
    case Phase::Observe:return V.Call || !V.Seal ? Phone(0.):Page(0.);
    case Phase::Check:
        if (!I) return V.Call || !V.Seal ? Phone(U):Page(U);
        return Close(V.Speaker()==Voice::Utug);
    case Phase::Choose:return {{168.,-44.,175.},{12.,0.,140.},65.,320};
    case Phase::Answer:
        if (!I) return Close(false);
        if (I==1)
        {
            if (V.Pick==1) return Close(true);
            return V.Pick==3 && !V.Call ? Page(U):Phone(U);
        }
        return V.Pick==1 ? Close(false):Close(true);
    case Phase::Signal:
    {
        // Кадр регистратора. Оптика мягко приходит в точку вместе с фокусом.
        const double K=V.Misses>=2 ? 1.:Ramp(float(V.T),0.f,float(V.Open()));
        return {{79.,-41.,116.},{275.,-16.+12.*K,152.+13.*K},45.-13.*K,325};
    }
    case Phase::Miss:return Close(true);
    case Phase::Depart:
        if (V.T<1.2 && V.Pick>1) return Phone(Ramp(float(V.T),0.f,1.2f));
        if (V.T<2.55)
        {
            const double K=Ramp(float(V.T),.2f,2.55f);
            return {{118.,6.+21.*K,104.-12.*K},{275.,104.+Travel(V.T),98.},68.,326};
        }
        if (V.T<5.25)
        {
            // Задние колёса пересекают метку знакомого знака. Камера ждёт,
            // пока через просвет вновь станет видна противоположная сторона.
            const double K=Ramp(float(V.T),2.55f,5.25f);
            return {{-72.+10.*K,4.-4.*K,180.},{275.,-12.+102.*K,151.},69.,327};
        }
        if (V.T<6.27) return {{154.,17.,152.},{0.,0.,148.},64.,328};
        return Close(false);
    case Phase::Review:return {{154.,17.,152.},{0.,0.,148.},64.,328};
    default:return {{168.,-44.,175.},{12.,0.,140.},65.,320};
    }
}

inline float Press(const Take& V,bool Friend)
{
    if (V.Now==Phase::Check && Friend==(V.Call || !V.Seal))
        return PosadkaFace::Beat(float(V.T),.04f,.69f,1.22f,1.93f);
    if (V.Now==Phase::Depart && V.Pick>1 && Friend)
        return PosadkaFace::Beat(float(V.T),0.f,.68f,.85f,1.52f);
    return 0.f;
}

inline PosadkaRig::Vec Target(bool Friend)
{
    return Friend ? PosadkaRig::Vec{.18f,float(Desk::GlassZ*.01),float(Desk::ShutterX*.01)}:
        PosadkaRig::Vec{-.18f,float((Desk::SheetZ+.001)*.01),float(Desk::FingerX*.01)};
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=LocalTime(V),D=float(V.T),S=Friend ? -1.f:1.f;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float W=Beat(T,.02f,.41f,1.33f,1.97f);
    const float K=Press(V,Friend);
    const float Meet=V.Now==Phase::Entry ? Beat(D,3.12f,4.02f,5.22f,5.96f):
        V.Now==Phase::Check ? Beat(D,1.64f,2.33f,3.22f,3.96f):
        V.Now==Phase::Answer && V.Pick==1 ? Beat(D,1.5f,2.13f,4.8f,5.92f):
        V.Now==Phase::Depart ? Beat(D,5.07f,5.78f,7.03f,7.92f):
        V.Now==Phase::Miss ? Beat(D,.33f,.91f,1.33f,1.91f):0.f;
    const float Read=V.Now==Phase::Entry ? Beat(D,1.47f,2.12f,2.95f,3.87f):
        V.Now==Phase::Answer && V.Pick!=1 ? Beat(D,.23f,.89f,3.61f,4.53f):
        V.Now==Phase::Check ? Beat(D,.03f,.47f,1.51f,2.23f):
        V.Now==Phase::Depart && Friend && V.Pick>1 ? Beat(D,.03f,.42f,.91f,1.53f):0.f;
    // После закрытия дверей оба провожают рейс вправо, затем встречаются глазами.
    const float Follow=V.Now==Phase::Depart ? Beat(D,2.21f,4.31f,4.95f,5.68f):0.f;
    const float Loss=(V.Now==Phase::Answer && V.Pick==1) ||
        (V.Now==Phase::Depart && !V.Paid() && V.T<4.) ? 1.f:0.f;
    const float Flinch=V.Now==Phase::Miss ? Beat(D,.04f,.25f,.67f,1.54f):0.f;
    PosadkaFace::Cue F;
    const float LookAt=S*(.15f+.19f*Read)+Follow*.63f;
    F.Glance=std::lerp(LookAt,S*.994f,Meet);
    F.Pitch=-.03f-.43f*Read-.083f*K-.12f*Flinch;
    F.Brow=(Talk ? .14f:-.12f)*W-.44f*Loss*W-.41f*Flinch;
    F.Squint=.12f*Read+.096f*Follow+.37f*Flinch;
    F.Tension=(.13f+.46f*Loss)*W+.49f*Flinch;
    if (V.Now==Phase::Depart && V.Paid()) F.Smile=Meet*(Friend ? .39f:.26f);
    if (V.Now==Phase::Answer && V.Pick==1 && Friend) F.Smile=.18f*Beat(D,4.43f,4.93f,5.24f,5.91f);
    if (Talk)
    {
        F.Pitch-=.064f*Beat(T,.28f,.58f,.68f,.98f);
        PosadkaFace::Say(F,V.Line(),T-.04f,1.86f);
    }
    return F;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    const float K=Press(V,Friend);
    auto& P=Layer.Posture;
    P.Focus=1.f; P.Turn=F.Glance; P.Shoulders=F.Glance*(.36f-.28f*K);
    P.Pitch=F.Pitch+.093f*K;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.029f-.182f*F.Pitch+.093f*K);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const float T=LocalTime(V);
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float Speak=Talk && V.Now!=Phase::Check ? PosadkaFace::Beat(T,.02f,.49f,.9f,1.81f):0.f;
    const float Pull=Friend && V.Now==Phase::Miss ? PosadkaFace::Beat(T,.04f,.48f,.92f,1.78f):0.f;
    PosadkaBenchHand::Hand(Friend,Bones,K,Target(Friend),T,Speak,Pull);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.43f*F.Glance,-.25f,.25f);
    Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
