// №62 «Тур за один день». Царёв смотрит в окно, пока Утюг не решит
// открыть ему правду. Ось съёмки со стороны стола. Единицы сцены — см UE.
#pragma once
#include "PosadkaTourProps.h"
#include "PosadkaSuiteStage.h"

namespace PosadkaTour
{
inline PosadkaFirst::Mark Where(const Take&,bool Friend)
{
    return {0.f,Friend ? 50.f:-50.f,0.f,0.f};
}

namespace Acting
{
inline float Local(const Take& V){return float(std::clamp(V.T-2.4*V.Part(),0.,2.4));}

inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}

inline bool Shared(const Take& V){return V.Pick==1 || V.Pick==3;}

// Глаза переводятся первыми, голова и плечи догоняют. Пока Утюг
// говорит с Викой втайне от друга, Царёв не читает и не реагирует.
inline float Meet(const Take& V,bool Friend,float Delay)
{
    using PosadkaFace::Beat;
    const float D=float(V.T)-Delay;
    switch (V.Now)
    {
    case Phase::Entry:return Friend ? Beat(D,2.62f,3.42f,4.92f,6.18f):0.f;
    case Phase::Quiet:return Friend ? Beat(D,.32f,1.26f,1.47f,2.19f):0.f;
    case Phase::Warn:case Phase::Joint:
        return Beat(D,Friend ? .02f:.38f,Friend ? .88f:1.97f,4.57f,5.87f);
    case Phase::Torn:return Shared(V) ? Beat(D,.51f,1.85f,3.31f,4.54f):0.f;
    case Phase::Review:return Shared(V) ? Beat(D,0.f,.93f,3.29f,4.54f):0.f;
    default:return 0.f;
    }
}

inline float Window(const Take& V,float Delay)
{
    if (V.Now==Phase::Warn || V.Now==Phase::Joint)
        return 1.f-PosadkaFace::Ramp(float(V.T)-Delay,.38f,1.97f);
    return Shared(V) && V.Now>=Phase::Stamp ? 0.f:1.f;
}

inline float Read(const Take& V)
{
    using PosadkaFace::Beat;
    const float D=float(V.T);
    switch (V.Now)
    {
    case Phase::Phone:return -.54f*Beat(D,.04f,.69f,3.37f,4.54f);
    case Phase::Ledger:return -.29f*Beat(D,.04f,.69f,2.38f,3.67f);
    case Phase::Reveal:return -.28f*Beat(D,.15f,.86f,1.66f,2.17f);
    default:return 0.f;
    }
}

inline float Yaw(const Take& V,bool Friend,float Delay)
{
    const float Look=Meet(V,Friend,Delay);
    const float Away=Friend ? 0.f:Window(V,Delay);
    const float Page=Friend ? -.01f+Read(V):.27f;
    return Away*(-.74f)+Look*(Friend ? -.99f:.99f)+(1.f-Look-Away)*Page;
}

inline float Touch(const Take& V)
{
    const float D=float(V.T);
    if (V.Now!=Phase::Poster && V.Now!=Phase::Ledger && V.Now!=Phase::Phone) return 0.f;
    return PosadkaFace::Beat(D,.04f,.74f,V.Now==Phase::Ledger ? 1.65f:1.15f,2.28f);
}

inline float Push(const Take& V)
{
    using PosadkaFace::Ramp;
    switch (V.Now)
    {
    case Phase::Warn:case Phase::Quiet:case Phase::Joint:return Ramp(float(V.T),6.18f,7.17f);
    case Phase::Stamp:return 1.f;
    case Phase::Lost:case Phase::Torn:return 1.f-Ramp(float(V.T),.07f,.93f);
    default:return 0.f;
    }
}

inline PosadkaRig::Vec Spot(const Take& V)
{
    if (V.Now==Phase::Phone) return {46.f,-4.f,74.9f};
    if (V.Now==Phase::Ledger) return {50.f+9.f*PosadkaFace::Ramp(float(V.T),.80f,1.58f),19.f,74.08f};
    return {48.f,45.f,74.08f};
}

inline PosadkaRig::Vec Button(const Take& V)
{
    const auto P=Head(V);
    return {float(P.X),float(P.Y),float(P.Z)};
}
}

inline PosadkaFirst::Shot Camera(const Take& V)
{
    const double U=PosadkaFace::Ramp(Acting::Local(V),0.f,2.4f);
    using Shot=PosadkaFirst::Shot;
    const auto Two=[&](int Cut)
    {
        return Shot{{201.-19.*U,13.-11.*U,131.-5.*U},{13.,0.,117.},54.,Cut};
    };
    const auto Quiet=[&](int Cut)
    {
        return Shot{{122.-8.*U,13.,92.+7.*U},{21.,49.,120.},43.,Cut};
    };
    const auto Close=[&](bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{119.-13.*U,-31.*S,116.+4.*U},{15.,47.*S,125.},45.,Friend ? 413:412};
    };
    const auto Insert=[&](int Item,double Z,double Fov,int Cut)
    {
        const auto P=Place(V,Item);
        return Shot{{P.X-5.+2.*U,P.Y,Z-4.*U},{P.X,P.Y,74.},Fov,Cut};
    };
    const int I=V.Part();
    switch (V.Now)
    {
    case Phase::Entry:
        if (I==1) return {{112.-10.*U,-2.-13.*U,119.},{11.,-57.,124.},48.,402};
        return I ? Quiet(403):Two(401);
    case Phase::Desk:case Phase::Decide:return {{45.,29.,211.},{53.,29.,74.},43.,404};
    case Phase::Poster:return I ? Quiet(403):Insert(Poster,177.,43.,405);
    case Phase::Ledger:return I ? Quiet(403):Insert(Ledger,183.,42.,406);
    case Phase::Phone:return I ? Quiet(403):Insert(Cell,134.,46.,407);
    case Phase::Match:return {{48.,24.,190.},{55.,24.,74.},43.,408};
    case Phase::Wrong:return Quiet(409);
    case Phase::Reveal:
        if (I==1) return Insert(Cell,134.,46.,407);
        if (I==2) return {{69.-5.*U,46.,136.},{54.,62.,78.},52.,410};
        return Quiet(409);
    case Phase::Quiet:return I==1 ? Insert(Cell,134.,46.,407):Quiet(414);
    case Phase::Warn:case Phase::Joint:
        if (!I) return Two(411);
        if (I==1) return Close(false);
        return V.Now==Phase::Joint ? Insert(Ledger,183.,42.,406):Close(true);
    case Phase::Stamp:return {{82.,32.,110.},{52.,62.,80.},64.,415};
    case Phase::Torn:case Phase::Lost:
        if (!I) return {{79.+3.*U,94.,104.+5.*U},{52.,62.,79.},62.,416};
        return Acting::Shared(V) ? Two(411):Insert(Cell,134.,46.,407);
    case Phase::Review:
        if (!Acting::Shared(V)) return I ? Two(418):Quiet(414);
        return I ? Two(417):Close(V.Say().Actor==Voice::Utug);
    default:return Two(401);
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float T=Acting::Local(V),D=float(V.T);
    const float Look=Acting::Meet(V,Friend,0.f),Away=Friend ? 0.f:Acting::Window(V,0.f);
    const float Scan=Beat(T,.09f,.38f,1.72f,2.32f);
    const bool Speaking=Acting::Speaking(V,Friend);
    const bool Alarm=V.Now==Phase::Wrong || V.Now==Phase::Reveal || V.Now==Phase::Lost ||
        V.Now==Phase::Warn || V.Now==Phase::Joint;
    const float Emphasis=Scan*(1.f-Away);
    const float Jolt=Speaking ? Beat(T,.39f,.74f,.86f,1.33f):0.f;
    PosadkaFace::Cue F;
    F.Glance=Acting::Yaw(V,Friend,0.f);
    F.Pitch=.04f*Away-.54f*(1.f-Look-Away)-.061f*Jolt;
    F.Tension=(Alarm ? .58f:.28f)*Emphasis;
    F.Squint=.11f*Emphasis+.04f*Jolt;
    F.Brow=(Alarm ? -.48f:.08f)*Emphasis+.24f*Jolt;
    if (V.Now==Phase::Entry && !Friend) F.Smile=.17f*Beat(D,2.55f,3.42f,3.95f,4.77f);
    if (V.Now==Phase::Review && Acting::Shared(V) && V.Slip==1)
        F.Smile=(Friend ? .16f:.11f)*Beat(D,.81f,1.91f,3.26f,4.57f);
    if (Speaking)
    {
        PosadkaFace::Say(F,V.Say().Text,T-.04f,2.30f);
        // За соседними столиками люди. Утюг проговаривает цифры вполголоса,
        // сдерживает челюсть и не растягивает уголки губ на «и» и «е».
        F.Jaw*=Friend ? .48f:.76f;
        if (Friend && F.Round<0.f) F.Round*=.32f;
        if (Friend && Alarm) F.Tension+=.34f*Scan;
    }
    return F;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Acting;
    const auto F=Face(V,Friend);
    const float Clock=float(std::fmod(V.Clock,2512.));
    const float T=Local(V),S=Friend ? -1.f:1.f;
    const float Contact=Friend ? Touch(V):0.f,Handle=Friend ? Push(V):0.f;
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;
    P.Turn=Yaw(V,Friend,.105f);
    P.Shoulders=.36f*Yaw(V,Friend,.17f);
    // Приподнимает подбородок на реплике, взгляд остаётся на бумагах.
    const float Lift=Friend && Speaking(V,true) ? .24f*PosadkaFace::Beat(T,.04f,.34f,2.10f,2.36f)*(1.f-Meet(V,true,.1f)):0.f;
    P.Pitch=F.Pitch+.035f*Contact+Lift;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaSuite::Sit(Bones,Friend);
    PosadkaFirst::Bow(Bones,.048f-.17f*P.Pitch+.12f*Contact+.05f*Handle);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);

    // Утюг ведёт пальцем по ведомости левой рукой, правой нажимает
    // пружинную кнопку. Перенос над бумагой идёт по дуге.
    using PosadkaRig::Vec;
    const auto M=Where(V,Friend);
    const auto Hand=[&](bool Left,float K,Vec Rest,Vec Point,float Arch)
    {
        const Vec Goal=PosadkaFirst::Local(M,Point);
        const Vec To=Rest*(1.f-K)+Goal*K+Vec{0,Arch*4.f*K*(1.f-K),0};
        PosadkaBenchHand::Hand(Left,Bones,1.f,To,T,0.f,0.f);
    };
    const float Accent=Speaking(V,Friend) ? PosadkaFace::Beat(T,.14f,.73f,1.16f,2.14f):0.f;
    Hand(Friend,Contact,{-S*.18f,.742f+.043f*Accent,.395f},Spot(V),.052f);
    Hand(!Friend,Handle,{S*.128f,.742f,.39f},Button(V),.088f);

    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.44f*F.Glance+.72f*(F.Glance-P.Turn),-.245f,.245f);
    Layer.EyePitch=.62f*F.Pitch-.37f*Lift;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
