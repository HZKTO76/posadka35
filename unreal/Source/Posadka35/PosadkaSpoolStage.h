// №78. Не показываем голоса с плёнки в аппаратной. Основная ось камеры —
// от места ведущего к лицам двух друзей, затем сверху на транспорт.
#pragma once
#include "PosadkaSpoolProps.h"
#include "PosadkaSilenceStage.h"

namespace PosadkaSpool
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take&,bool Friend)
{
    return {0.f,Friend ? 46.f:-43.f,0.f,0.f};
}
inline bool Speaking(const Take& V,bool Friend)
{
    return V.Audible() && V.Say().Actor==(Friend ? Voice::Utug:Voice::Tsarev);
}
inline Shot Camera(const Take& V)
{
    using PosadkaFace::Ramp;
    const double K=Ramp(LocalTime(V),0.f,float(Seconds));
    const int I=V.Part();
    const auto Portrait=[&](bool Friend,int Cut)
    {
        if (Friend) return Shot{{116.-7.*K,-23.+5.*K,149.+6.*K},{12.,43.,154.},49.,Cut};
        return Shot{{110.-7.*K,22.+5.*K,152.+3.*K},{10.,-43.,154.},53.,Cut};
    };
    const auto Tape=[&](int Cut)
    {
        return Shot{{46.+4.*K,20.4+1.4*K,126.4-1.2*K},{57.,22.,110.},53.,Cut};
    };
    const auto Line=[&](int Cut)
    {
        return Shot{{44.+3.*K,-18.72,120.},{58.,-16.,100.8},49.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return {{195.-34.*K,-32.+14.*K,152.},{11.,-.24,142.},62.,699};
        return Portrait(I==1,I==1 ? 700:701);
    case Phase::Choice:return {{58.,0.,229.},{61.,0.,101.},62.,702};
    case Phase::Source:
        if (!I) return Portrait(true,703);
        if (V.Pick==1 && V.Recorded)
            return {{46.+4.*K,-17.,126.},{79.,-41.,108.},59.,704};
        return Line(705);
    case Phase::Listen:
        return {{43.,35.,153.},{43.,23.,109.},66.,706};
    case Phase::After:
        if (!I) return V.Pick==1 && V.Recorded ? Tape(707):Line(708);
        if (I==1) return Portrait(false,709);
        if (I==2) return Portrait(true,710);
        if (I==3) return Portrait(false,711);
        return {{136.-8.*K,-5.,150.},{16.,43.,152.},47.,712};
    case Phase::Review:
    {
        const auto Drift=Ramp(float(V.T),0.f,5.f);
        return {{-129.-24.*Drift,167.+18.*Drift,158.},{34.,1.,134.},66.,713};
    }
    default:return {{196.,9.,160.},{17.,2.,139.},66.,714};
    }
}
inline float ReachKey(const Take& V)
{
    if (V.Now==Phase::Listen) return 1.f;
    if (V.Now==Phase::Source) return PosadkaFace::Ramp(float(V.T),4.68f,5.6f);
    if (V.Now==Phase::After) return 1.f-PosadkaFace::Ramp(float(V.T),0.f,.93f);
    return 0.f;
}
inline float Tap(const Take& V)
{
    if (V.Now!=Phase::Listen || !V.Caught || V.Hit<0.) return 0.f;
    return PosadkaFace::Beat(float(V.T-V.Hit),0.f,Contact,Release,.52f);
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Ramp;
    using PosadkaFace::Beat;
    const float T=float(V.T),A=LocalTime(V),Clock=float(V.Clock);
    const float Talk=Speaking(V,Friend) ? Beat(A,.03f,.28f,2.26f,2.76f):0.f;
    const float Listen=V.Now==Phase::After ? Beat(T,.07f,.89f,4.76f,5.81f):0.f;
    const float Alarm=V.Now==Phase::After ? Beat(T,4.77f,5.71f,6.42f,7.63f):0.f;
    // Движение к деке ещё может продолжаться на первом слоге реплики.
    // Сохраняем скорость взгляда в точке выбора и гасим за 200 мс.
    const float Coast=1.f-std::min(1.f,T/.20f);
    float Down=V.Now==Phase::Entry ? .33f+.51f*Beat(T,0.f,.36f,1.14f,2.63f):
        V.Now==Phase::Source ? .23f+(V.SourceFrom-.23f)*(1.f-Ramp(T,0.f,.55f))+
            V.LookRate*T*Coast*Coast+.71f*Ramp(T,1.37f,3.31f):
        V.Now==Phase::Choice ? V.ChoiceDown():V.Now==Phase::Listen ? .94f:
        V.Now==Phase::After ? .94f*(1.f-Ramp(T,.12f,2.88f))+.33f*Listen+.19f*Ramp(T,13.1f,13.96f):.19f;
    Down=std::min(1.f,Down);
    const float S=Friend ? -1.f:1.f;
    PosadkaFace::Cue F;
    F.Glance=S*(.89f-.53f*Down-.28f*Listen-.18f*Alarm)+.034f*std::sin(Clock*1.61f);
    F.Pitch=-.024f-.66f*Down+.041f*std::sin(Clock*1.94f)-.057f*Talk+.082f*Alarm;
    F.Squint=.14f+.17f*Listen+.09f*Talk-.081f*Alarm;
    F.Tension=Friend ? .90f+.10f*Talk:.56f+.21f*Listen+.19f*Alarm;
    F.Brow=-.43f-.25f*Talk-.14f*Listen+.97f*Alarm;
    if (Speaking(V,Friend))
    {
        PosadkaFace::Say(F,V.Say().Text,A-.04f,2.67f);
        F.Round=std::clamp(.16f*Talk+.58f*F.Round,0.f,1.f);
        F.Jaw=std::min(F.Jaw,Friend ? .45f:.54f);
    }
    if (Friend && V.Now==Phase::After)
    {
        // Вдох на словах о седьмой будке. Челюсть не застывает в улыбке
        // между гласными, глаза ищут реакцию Царёва.
        const float Strain=Beat(T,4.95f,5.55f,8.42f,9.04f)+Beat(T,10.65f,11.2f,13.48f,14.f);
        const float Weight=Beat(T,0.f,.43f,13.55f,14.f);
        F.Pitch+=.098f*Strain;
        F.Tension+=Weight*(1.f-F.Tension);
        F.Brow+=Weight*(-.78f+.61f*Alarm-.15f*Strain-F.Brow);
        F.Squint+=Weight*(.14f+.038f*Strain-.091f*Alarm-F.Squint);
        F.Round*=.31f;
        // Усиливаем раскрытие на гласных, оставляем губам возможность
        // сомкнуться на согласной и перед ответом Царёва.
        F.Jaw=std::min(.54f,F.Jaw*(1.f+.24f*Strain));
    }
    return F;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    using PosadkaReunion::Gesture::Reach;
    const float Clock=float(std::fmod(V.Clock,2512.));
    const auto F=Face(V,Friend);
    const float W=ReachKey(V);
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.85f*F.Glance;P.Pitch=F.Pitch;P.Shoulders=.12f*F.Glance;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.045f-.067f*F.Pitch+.058f*W);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    if (Friend)
    {
        const auto Q=Place(V,CueKey);
        const auto Tip=PosadkaFirst::Local(Where(V,true),
            {float(Q.X),float(Q.Y),float(Q.Z+1.825)+3.5f*(1.f-Tap(V))});
        PosadkaBenchHand::Hand(true,Bones,W,Tip,float(V.T),0.f,0.f);
        PosadkaSilence::LowerElbow(true,true,Bones);
    }
    else
    {
        // Царёв прикрывает правое ухо, когда в шуме проступает голос.
        const float Hold=V.Now==Phase::After ? Beat(float(V.T),.06f,1.71f,4.62f,5.92f):0.f;
        Reach(Bones,-1.f,{-.137f,1.469f,.095f},{.30f,.89f,-.16f},
            {-.97f,.19f,.06f},Hold,-.32f);
    }
    Layer.Clock=0.f;Layer.EyeYaw=.21f*F.Glance;Layer.EyePitch=.18f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
