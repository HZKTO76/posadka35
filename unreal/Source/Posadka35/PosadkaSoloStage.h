// №63. Царёв ведёт концерт. Смотрим из партера, не пересекая ось дуэта.
// Движения камеры и жесты привязаны к отсчёту внутри каждой сцены.
#pragma once
#include "PosadkaSoloProps.h"
#include "PosadkaOpenAirStage.h"

namespace PosadkaSolo
{
using PosadkaFirst::Shot;
inline PosadkaFirst::Mark Where(const Take&,bool Friend){return PosadkaOpenAir::Where(Friend);}

namespace Acting
{
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline float Local(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline float Meet(const Take& V,bool Friend,float Delay)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)-Delay;
    switch (V.Now)
    {
    case Phase::Entry:return Beat(T,Friend ? 1.39f:2.51f,Friend ? 2.59f:3.58f,4.81f,6.08f);
    case Phase::Till:return V.Pick==3 ? 0.f:Beat(T,1.73f,2.93f,3.55f,4.56f);
    case Phase::Count:return Beat(T,Friend ? .02f:.39f,Friend ? 1.08f:1.47f,3.26f,4.52f);
    case Phase::Live:return Beat(T,1.34f,2.57f,3.39f,4.71f);
    case Phase::Miss:return Beat(T,.04f,.87f,1.32f,2.16f);
    case Phase::Verse:
        if (V.Shared) return Friend ? Beat(T,.33f,1.17f,1.51f,2.35f):Beat(T,2.36f,3.63f,4.31f,5.41f);
        return Beat(T,3.71f,5.31f,7.19f,8.91f);
    case Phase::Call:return Beat(T,.02f,.97f,1.76f,2.81f);
    default:return 0.f;
    }
}
// Утюг замечает входящий звонок чуть позже. Сначала к экрану идут глаза.
inline float Read(const Take& V,bool Friend,float Delay)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)-Delay-(Friend ? .21f:0.f);
    switch (V.Now)
    {
    case Phase::Till:return Beat(T,.02f,.64f,1.19f,1.71f);
    case Phase::Call:return Beat(T,2.83f,3.73f,5.18f,6.73f);
    default:return 0.f;
    }
}
inline float Yaw(const Take& V,bool Friend,float Delay)
{
    const float MeetEyes=Meet(V,Friend,Delay),PhoneLook=Read(V,Friend,Delay);
    const float Side=Friend ? -1.f:1.f;
    const float Row=V.Now==Phase::Entry || (V.Now==Phase::Till && V.Pick==3) ? -.21f:.05f*Side;
    return Side*MeetEyes*1.01f-(Friend ? .95f:.45f)*PhoneLook+(1.f-MeetEyes-PhoneLook)*Row;
}
inline float Pulse(const Take& V)
{
    if (V.Now!=Phase::Verse && V.Now!=Phase::Live) return 0.f;
    return PosadkaFace::Beat(std::fmod(float(V.T),.6f),.03f,.28f,.32f,.57f);
}
}

inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const double U=Ramp(Acting::Local(V),0.f,2.4f);
    const int I=V.Part();
    const auto Close=[&](int Cut,bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{110.-13.*U,S*(8.+7.*U),156.+5.*U},{6.,S*62.,160.},42.,Cut};
    };
    const auto PhoneShot=[&](int Cut)
    {
        return Shot{{29.+3.*U,-101.,162.-3.*U},{44.35,-101.,112.},43.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{432.-77.*U,16.-23.*U,130.+18.*U},{-43.,0.,174.},57.,421};
        return I==1 ? Close(422,true):Close(423,false);
    case Phase::Choose:return {{202.,-11.,161.},{5.,0.,147.},62.,424};
    case Phase::Till:
        if (!I) return PhoneShot(425);
        if (V.Pick!=3) return Close(426,true);
        return {{516.+27.*U,-17.,119.-9.*U},{-5.,-12.,157.},51.,427};
    case Phase::Count:return I ? Close(429,V.Assist):Close(428,true);
    case Phase::Live:
    {
        // Склейка в середине отсчёта сбила бы игрока с доли.
        const double Pan=Ramp(float(V.T),0.f,float(Take::LiveDuration));
        return {{226.-32.*Pan,-48.+96.*Pan,141.+18.*Pan},{1.,0.,143.},64.,430};
    }
    case Phase::Miss:return Close(431,V.Hits!=2);
    case Phase::Retry:return {{197.,11.,157.},{2.,0.,146.},63.,432};
    case Phase::Verse:
        if (!I) return {{128.-20.*U,0.,138.-9.*U},{5.,-56.,158.5},44.,433};
        if (I==1) return V.Shared ? Close(434,true):
            Shot{{179.+11.*U,34.,145.},{5.,-3.,152.},64.,435};
        if (I==2) return Close(436,!V.Shared);
        return {{482.+112.*U,-12.+34.*U,122.-14.*U},{-21.,0.,157.},56.,437};
    case Phase::Call:
        if (!I) return Close(438,false);
        if (I==1) return PhoneShot(439);
        return {{193.-16.*U,14.-17.*U,159.},{0.,-5.,153.},64.,440};
    default:return {{343.,0.,133.},{-18.,0.,172.},62.,441};
    }
}

inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    using namespace Acting;
    const float T=Local(V),D=float(V.T),Look=Meet(V,Friend,0.f),Readout=Read(V,Friend,0.f);
    const bool Talk=Speaking(V,Friend);
    const bool Music=V.Now==Phase::Verse;
    const float Emphasis=Beat(T,.04f,.52f,1.67f,2.36f);
    const float Stress=Talk ? Beat(T,.4f,.73f,.94f,1.39f):0.f;
    const float Nod=Pulse(V);
    PosadkaFace::Cue F;
    F.Glance=Yaw(V,Friend,0.f);
    F.Pitch=-(Friend ? .18f:.54f)*Readout-.071f*Nod-.035f*Stress;
    if (V.Now==Phase::Entry || V.Now==Phase::Till)
        F.Pitch-=.12f*(1.f-Look-Readout);
    const bool Worry=V.Now==Phase::Entry || V.Now==Phase::Miss || (V.Now==Phase::Till && V.Pick!=3) ||
        (V.Now==Phase::Verse && !V.Shared && V.Part()>=2);
    F.Tension=(Worry ? .54f:Music ? .37f:.23f)*Emphasis+.13f*Look;
    F.Brow=(Worry ? -.39f:Music && V.Part()%2 ? .38f:.13f)*Emphasis+.28f*Stress;
    F.Squint=(Music ? .16f:.09f)*Emphasis+.11f*Stress;
    if (V.Now==Phase::Live && Friend)
    {
        F.Pitch-=.14f*Nod;
        F.Brow=.34f*Nod;
    }
    if (Music && V.Shared)
        F.Smile=(Friend ? .24f:.17f)*Beat(D,7.59f,8.46f,8.88f,9.54f);
    if (V.Now==Phase::Till && V.Pick==3 && Friend) F.Brow+=.47f*Emphasis;
    if (V.Now==Phase::Call && V.Part()==2)
    {
        F.Brow-=.45f*Emphasis;
        F.Tension+=.34f*Emphasis;
    }
    if (Talk)
    {
        PosadkaFace::Say(F,V.Say().Text,T-.04f,2.29f);
        F.Jaw*=Music && (!Friend || V.Shared) ? .94f:Friend ? .61f:.76f;
        if (Friend && F.Round<0.f) F.Round*=.46f;
    }
    return F;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Acting;
    using PosadkaFace::Beat;
    const auto F=Face(V,Friend);
    const float D=float(V.T),T=Local(V),Clock=float(std::fmod(V.Clock,2512.));
    const float S=Friend ? 1.f:-1.f,Nod=Pulse(V);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;
    P.Turn=Yaw(V,Friend,.112f);
    P.Shoulders=.35f*Yaw(V,Friend,.185f);
    P.Pitch=F.Pitch+(Friend ? .18f:.54f)*(Read(V,Friend,0.f)-Read(V,Friend,.103f));
    P.Lean+=S*.027f*Nod;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const bool Perform=V.Now==Phase::Verse && Speaking(V,Friend) && (!Friend || V.Shared);
    const float Accent=Beat(T,.02f,.74f,1.51f,2.37f);
    PosadkaFirst::Bow(Bones,.019f-.063f*P.Pitch+.024f*Nod+(Perform ? .052f*Accent:0.f));
    // Кнопка лежит с внешней стороны стойки. Свободная рука показывает
    // партнёру вступление между микрофонами, не заслоняя капсюль.
    if (!Friend && V.Now==Phase::Till)
    {
        const float Touch=Beat(D,.03f,.84f,.96f,1.87f);
        const float Arc=Touch*(1.f-Touch);
        PosadkaFirst::TouchPadIK(Bones,Touch,
            PosadkaFirst::Local(Where(V,false),{float(Key.X)-73.f*Arc,float(Key.Y),float(Key.Z)+65.f*Arc}));
    }
    if (V.Now==Phase::Live)
    {
        const float U=std::fmod(D,2.4f);
        const float Hand=Friend ? Beat(U,.02f,.74f,1.27f,2.12f):Beat(U,.33f,1.16f,1.53f,2.38f);
        const float Down=Beat(U-(Friend ? 0.f:.37f),.57f,.9f,.94f,1.28f);
        const float Height=Friend ? 1.42f:1.30f;
        PosadkaOpenAir::Conduct(Bones,S,Hand,{S*.28f,Height-.15f*Down,.277f},{.14f*S,.31f-.54f*Down,1.f});
    }
    else if (V.Now==Phase::Verse)
    {
        const float Lift=Beat(D,5.61f,7.46f,8.62f,9.55f);
        const float K=Perform ? Accent:0.f;
        const float High=V.Shared ? Lift:0.f;
        PosadkaOpenAir::Conduct(Bones,S,std::max(K,High),
            {S*(.28f+.08f*High),1.36f+.33f*High-.098f*Nod,.277f-.061f*High},
            {.19f*S,.37f+.68f*High-.39f*Nod,1.f-.68f*High});
    }
    else if (Speaking(V,Friend) && V.Now!=Phase::Till)
        PosadkaOpenAir::Conduct(Bones,S,Accent,{S*.24f,1.197f,.267f},{-.19f*S,.19f,.96f});
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.41f*F.Glance+.77f*(F.Glance-P.Turn),-.245f,.245f);
    Layer.EyePitch=.53f*F.Pitch+.51f*(F.Pitch-P.Pitch);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
