// №48. Сорванный куплет. Сценическая ось X, зал впереди, координаты UE в см.
#pragma once
#include "PosadkaOpenAirRun.h"
#include "PosadkaStepsPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaOpenAir
{
using PosadkaFirst::Mark;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
inline Mark Where(bool Friend){return {0.f,Friend ? 66.f:-66.f,0.f,0.f};}

inline Shot Camera(const Take& V)
{
    const int I=V.Part();
    const auto Ease=[](double T){T=std::clamp(T,0.,1.);return T*T*(3.-2.*T);};
    const double U=Ease((V.T-2.*I)*.5);
    // Крупные планы из просвета между стойками. Оставляем воздух со
    // стороны взгляда, сохраняем направление через обе обратные точки.
    const auto Portrait=[&](bool Friend)
    {
        const double S=Friend ? 1.:-1.;
        return Shot{{107.-10.*U,18.*S,158.+4.*U},{5.,62.*S,161.},43.,Friend ? 241:242};
    };
    switch (V.Now)
    {
    case Phase::Entrance:
        if (!I) return {{385.-96.*U,-122.+40.*U,132.+17.*U},{-39.,6.,168.},64.,240};
        return Portrait(I==1);
    case Phase::Choose:return {{201.,0.,157.},{0.,0.,145.},63.,243};
    case Phase::Check:
        if (!I) return {{278.,98.-105.*U,134.},{-15.,0.,144.},61.,244};
        return Portrait(true);
    case Phase::Drop:return {{180.-17.*U,-43.,153.},{0.,3.,148.},69.,245};
    case Phase::Answer:
        // Один непрерывный проезд на все три сигнала. Не сбивать игрока склейками.
        return {{216.,54.-108.*Ease(V.T/6.),159.},{1.,0.,143.},62.,246};
    case Phase::Miss:return Portrait(true);
    case Phase::Play:
        if (I==0) return Portrait(false);
        if (I==1 && !V.Single) return Portrait(true);
        if (I==1) return {{217.-24.*U,-56.+52.*U,120.},{0.,19.,152.},69.,247};
        if (I==2) return {{155.,15.-32.*U,137.},{0.,-47.,150.},52.,248};
        return {{245.+127.*U,63.+45.*U,119.+43.*U},{-22.,0.,169.},65.,249};
    case Phase::Offer:
        if (!I) return Portrait(false);
        if (I==1) return Portrait(true);
        return {{189.+11.*U,-20.,171.},{0.,0.,151.},63.,250};
    default:return {{215.,41.,162.},{0.,0.,150.},64.,251};
    }
}

inline float Bar(const Take& V){return float(std::clamp(V.T-2.*V.Part(),0.,2.));}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float S=Friend ? -1.f:1.f;
    const float T=Bar(V),Emphasis=Beat(T,.07f,.37f,1.31f,1.93f);
    const int I=V.Part();
    PosadkaFace::Cue F;
    switch (V.Now)
    {
    case Phase::Entrance:
        F.Glance=S*(I ? .77f:-.22f)*Emphasis;
        F.Brow=(Talk ? .31f:.16f)*Emphasis;
        F.Pitch=I==2 && V.Coin ? -.26f*Emphasis:0.f;
        break;
    case Phase::Check:
        F.Pitch=-.27f*Emphasis;
        F.Brow=(I ? (Friend ? .84f:-.41f):.17f)*Emphasis;
        F.Glance=S*(I ? .53f:-.21f)*Emphasis;
        F.Tension=(I ? .72f:.17f)*Emphasis;
        break;
    case Phase::Drop:case Phase::Miss:
        F.Glance=S*.87f*Emphasis;
        F.Pitch=-(Friend ? .21f:.29f)*Beat(T,.64f,.95f,1.07f,1.42f);
        F.Brow=(Friend ? .34f:-.47f)*Emphasis;
        F.Tension=(V.Now==Phase::Miss ? .67f:.36f)*Emphasis;
        F.Squint=.21f*Emphasis;
        break;
    case Phase::Answer:
    {
        const float Cue=Beat(T,.72f,.99f,1.03f,1.31f);
        const float Reply=V.Hits>I ? Beat(T,1.30f,1.45f,1.49f,1.79f):0.f;
        F.Glance=S*(Friend ? .72f:.52f)*Emphasis;
        F.Pitch=-(Friend ? .19f*Cue:.18f*Reply+.09f*Cue);
        F.Brow=Friend ? .46f*Cue:-.37f*Emphasis;
        F.Squint=.28f*Cue;
        F.Tension=.44f*Emphasis;
        break;
    }
    case Phase::Play:
        F.Pitch=(Friend && V.Single ? .12f:-.055f)*Emphasis-.12f*Beat(T,.33f,.53f,.56f,.82f);
        F.Glance=S*(Talk ? -.11f:Friend && V.Single ? -.28f:.54f)*Emphasis;
        if (I==3 && Friend && !V.Single && V.Pick==1) F.Glance=S*.73f*Emphasis;
        F.Tension=(Talk ? .47f:.18f)*Emphasis;
        F.Squint=(Talk ? .31f:.18f)*Emphasis;
        F.Brow=(I%2 ? .55f:-.23f)*Emphasis;
        if (I==3) F.Smile=(Friend ? .41f:.27f)*Beat(T,.31f,.82f,1.24f,1.97f);
        break;
    case Phase::Review:
        F.Glance=S*(V.Deal==1 ? .58f:.81f)*Emphasis;
        F.Brow=(V.Deal==1 ? .29f:-.42f)*Emphasis;
        F.Tension=(V.Deal==1 ? .24f:.53f)*Emphasis;
        F.Pitch=Friend ? -.18f*Beat(T,1.12f,1.36f,1.42f,1.85f):0.f;
        break;
    case Phase::Offer:
        F.Glance=S*(I==1 ? .63f:-.12f)*Emphasis;
        F.Brow=(Friend && I==1 ? .47f:-.33f)*Emphasis;
        F.Tension=(Friend ? .31f:.65f)*Emphasis;
        F.Squint=.19f*Emphasis;
        break;
    default:break;
    }
    if (Talk) PosadkaFace::Say(F,V.Line(),T-.06f,1.82f);
    return F;
}

// Взмах через промежуточное положение запястья. Кисть приходит в точку
// сцены независимо от разворота плеч. Плечо и предплечье сохраняют длину.
inline void Conduct(float* Bones,float Side,float W,PosadkaRig::Vec Wrist,PosadkaRig::Vec Fingers)
{
    if (W<=0.f) return;
    using namespace PosadkaReunion::Gesture;
    const auto Chest=Get(Bones,2);
    const auto Ax=Axes::Read(Chest);
    const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
    const auto Start=Get(Bones,Side>0.f ? 7:11).Point({Side*.1803f,.838f,-.005f});
    const float Up=PosadkaFace::Ramp(W,0.f,.46f),Out=PosadkaFace::Ramp(W,.34f,1.f);
    const Vec Via{Side*.237f,1.19f,.205f};
    const Vec Q=Start*(1.f-Up)+Via*(Up-Out)+Wrist*Out;
    const Vec Direction=Vec{0,-1,0}*(1.f-Up)+Vec{0,-.11f,1.f}*(Up-Out)+Fingers*Out;
    Reach(Bones,Side,Local(Q+Chest.Point({})*(-1)),Local(Direction),Local({1,0,0}),
        PosadkaFace::Ramp(W,0.f,.15f),-.64f+.39f*Out);
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    const float Clock=float(std::fmod(V.Clock,1100.)),T=Bar(V);
    const auto F=Face(V,Friend);
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const bool Play=V.Now==Phase::Play;
    const float Accent=Beat(T,.1f,.46f,.87f,1.83f);
    const float Nod=Play ? Beat(std::fmod(T,.5f),.04f,.22f,.25f,.49f):0.f;
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=F.Pitch;P.Turn=F.Glance*.94f;P.Shoulders=.21f*F.Glance;
    P.Lean+=(Friend ? -.026f:.034f)*(Nod+Accent);
    Layer.EyeYaw=std::clamp(F.Glance*.55f,-.24f,.24f);Layer.EyePitch=.32f*F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    // У Утюга нос уже ближе к корзине, поэтому на ударе он сильнее
    // работает плечами и меньше наклоняется вдоль оси микрофона.
    const float Lean=Play && Talk ? (Friend ? .024f:.067f)*Accent:0.f;
    PosadkaFirst::Bow(Bones,.024f-.18f*F.Pitch+(Friend ? .027f:.044f)*Nod+Lean);

    // Внешняя рука остаётся у стойки. При единственном микрофоне обе
    // руки Утюга свободны, он отбивает вступление и поднимает зал на ответах.
    const float Side=Friend ? 1.f:-1.f;
    if (Friend && V.Single && Play)
    {
        const float Lift=Beat(std::fmod(float(V.T),4.f),1.31f,2.06f,3.17f,3.97f);
        for (float A:{-1.f,1.f})
            Conduct(Bones,A,Lift,{A*(.29f+.061f*Nod),1.67f-.105f*Nod,.292f},{.12f*A,.94f,.37f});
    }
    else if (Friend && V.Single && V.Now==Phase::Answer && V.Pick==1)
    {
        const float Clap=Beat(T,.77f,1.f,1.02f,1.35f);
        for (float A:{-1.f,1.f})
            Conduct(Bones,A,Beat(T,.02f,.68f,1.39f,1.98f),{A*(.22f-.159f*Clap),1.355f,.319f},{.16f*A,.11f,1.f});
    }
    else if (V.Now==Phase::Answer)
    {
        const float Cue=Beat(T,.67f,1.f,1.05f,1.42f);
        const bool Reply=!Friend && V.Hits>V.Part();
        const float W=Friend ? Beat(T,.04f,.63f,1.39f,1.98f):Beat(T,.44f,1.16f,1.42f,1.99f);
        const float Hit=Friend ? Cue:Reply ? Beat(T,1.30f,1.44f,1.49f,1.81f):0.f;
        Conduct(Bones,Side,W,{Side*.25f,1.397f-.157f*Hit,.29f},{0,.29f-.51f*Hit,1.f});
    }
    else if (Talk)
    {
        const float W=Beat(T,.04f,.67f,1.08f,1.94f);
        Conduct(Bones,Side,W,{Side*(Play ? .295f:.213f),Play ? 1.42f-.11f*Nod:1.276f,.296f},
            {Side*.18f,Play ? .44f-.35f*Nod:.19f,1.f});
    }
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
