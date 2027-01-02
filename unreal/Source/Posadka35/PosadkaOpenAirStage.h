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
// Между тремя сигналами не возвращаем взгляд в зал на границах тактов.
// Поворот головы запаздывает относительно глаз.
// На промахе продолжаем последнюю позу такта до опускания рук.
// Состояние существует только в этом дубле, без записи в журнал.
inline Take LastBeat(const Take& V)
{
    Take From=V;
    From.Now=Phase::Answer;
    From.T=V.MissAt;
    return From;
}
inline float Release(const Take& V)
{
    if (V.Now!=Phase::Miss || V.MissAt<0.) return 0.f;
    return 1.f-PosadkaFace::Ramp(float(V.T),0.f,.72f);
}
inline float Exchange(const Take& V,bool Friend,bool Eyes=false)
{
    using PosadkaFace::Beat;
    const float T=float(V.T)+(Eyes ? .12f:0.f);
    switch (V.Now)
    {
    case Phase::Entrance:return Beat(T,2.16f,2.91f,4.98f,5.96f);
    case Phase::Drop:return PosadkaFace::Ramp(T,Friend ? .13f:.22f,.82f);
    case Phase::Answer:return 1.f-PosadkaFace::Ramp(float(V.T),Eyes ? 5.51f:5.47f,6.f);
    case Phase::Miss:return 1.f-PosadkaFace::Ramp(T,1.24f,1.99f);
    case Phase::Review:return Beat(T,.16f,.84f,1.24f,1.99f);
    default:return 0.f;
    }
}
inline float Follow(const Take& V,bool Friend,float Lead=0.f)
{
    if (V.Now!=Phase::Answer && !Release(V)) return 0.f;
    const float T=Bar(V.Now==Phase::Answer ? V:LastBeat(V))+Lead;
    const float W=Friend ? PosadkaFace::Beat(T,1.02f,1.36f,1.64f,1.99f):
        PosadkaFace::Beat(T,.42f,.82f,1.19f,1.61f);
    return V.Now==Phase::Answer ? W:W*Release(V);
}
inline PosadkaFace::Cue BeatFace(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const float T=Bar(V),Emphasis=Beat(T,.09f,.54f,1.31f,1.97f);
    const int I=V.Part();
    const float Cue=Beat(T,.72f,.99f,1.03f,1.31f);
    const float Reply=V.Hits>I ? Beat(T,1.30f,1.45f,1.49f,1.79f):0.f;
    F.Pitch=-(Friend ? .09f*Cue:.09f*Reply)-.205f*Follow(V,Friend);
    F.Brow=Friend ? .46f*Cue:-.37f*Emphasis;
    F.Squint=.28f*Cue;
    F.Tension=.44f*Emphasis;
    return F;
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float S=Friend ? -1.f:1.f;
    const float T=Bar(V),Emphasis=Beat(T,.09f,.54f,1.31f,1.97f);
    const int I=V.Part();
    PosadkaFace::Cue F;
    switch (V.Now)
    {
    case Phase::Entrance:
        if (!I) F.Glance=-S*.22f*Emphasis;
        F.Brow=(Talk ? .31f:.16f)*Emphasis;
        F.Pitch=I==2 && V.Coin ? -.12f*Emphasis:0.f;
        break;
    case Phase::Check:
        F.Pitch=-.27f*Emphasis;
        F.Brow=(I ? (Friend ? .84f:-.41f):.17f)*Emphasis;
        F.Glance=S*(I ? .53f:-.21f)*Emphasis;
        F.Tension=(I ? .72f:.17f)*Emphasis;
        break;
    case Phase::Drop:case Phase::Miss:
        F.Pitch=-(Friend ? .106f:.055f)*Beat(T,.64f,.95f,1.07f,1.42f);
        F.Brow=(Friend ? .34f:-.47f)*Emphasis;
        F.Tension=(V.Now==Phase::Miss ? .67f:.36f)*Emphasis;
        F.Squint=.21f*Emphasis;
        break;
    case Phase::Answer:F=BeatFace(V,Friend);break;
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
        if (V.Deal==1) F.Smile=(Friend ? .32f:.14f)*Beat(T,.63f,1.12f,1.34f,1.92f);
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
    if (const float W=Release(V);W>0.f)
    {
        const auto Start=BeatFace(LastBeat(V),Friend);
        F.Pitch+=(Start.Pitch-F.Pitch)*W;
        F.Brow+=(Start.Brow-F.Brow)*W;
        F.Squint+=(Start.Squint-F.Squint)*W;
        F.Tension+=(Start.Tension-F.Tension)*W;
    }
    F.Glance+=S*Exchange(V,Friend)*(1.36f-.24f*Follow(V,Friend));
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

// В P35G четыре пальца делят два сустава. На свободном взмахе
// поворачиваем ладонь вниз, сгибаем фаланги и подводим большой палец.
// Хлопок сохраняет отдельную открытую позу, как и жесты других глав.
inline void FreeHand(float* Bones,float Side,float W,PosadkaRig::Vec Wrist,PosadkaRig::Vec Direction,float Curl)
{
    if (W<=0.f) return;
    Conduct(Bones,Side,W,Wrist,Direction);
    const float Weight=PosadkaFace::Ramp(W,.15f,.94f);
    if (Weight<=0.f) return;
    using namespace PosadkaReunion::Gesture;
    const bool Left=Side>0.f;
    const int I=Left ? 7:11;
    const auto Hand=Get(Bones,I);
    const auto A=Axes::Read(Hand);
    const float Roll=Side*.55f*Weight,C=std::cos(Roll),S=std::sin(Roll);
    const Axes Palm{A.X*C+A.Z*S,A.Y,A.Z*C+A.X*(-S)};
    const Vec Root{Side*.1803f,.838f,-.005f};
    const auto P=Palm.Put(Bones,I,Root,Hand.Point(Root));
    const auto Bend=[&](float Angle)
    {
        const float X=std::cos(Angle),Y=Side*std::sin(Angle);
        return Axes{Palm.X*X+Palm.Y*(-Y),Palm.Y*X+Palm.X*Y,Palm.Z};
    };
    const float Fold=Curl*Weight;
    const Vec Base{Side*.1783f,.723f,-.0027f},Tip{Side*.1673f,.6914f,-.0081f};
    const auto K=Bend(.089758f+1.1f*Fold).Put(Bones,I+1,Base,P.Point(Base));
    Bend(.21655f+2.25f*Fold).Put(Bones,Left ? 21:22,Tip,K.Point(Tip));
    const Vec Thumb{Side*.1463f,.7826f,.0413f};
    const auto T=Bend(.54f*Fold);
    const float U=std::cos(.42f*Fold),V=std::sin(.42f*Fold);
    Axes{T.X,T.Y*U+T.Z*V,T.Z*U+T.Y*(-V)}.Put(Bones,Left ? 23:24,Thumb,P.Point(Thumb));
}

// Высота кисти и разворот пальцев общие для жеста и цели взгляда.
// При хлопке смотрим в середину между ладонями.
inline float Strike(const Take& V,bool Friend)
{
    const float T=Bar(V);
    if (Friend) return PosadkaFace::Beat(T,.67f,1.f,1.05f,1.42f);
    return V.Hits>V.Part() ? PosadkaFace::Beat(T,1.30f,1.39f,1.49f,1.81f):0.f;
}
inline void Watch(const Take& V,bool Friend,const PosadkaRig::Model& Rig,float* Bones)
{
    using namespace PosadkaReunion::Gesture;
    const float W=Exchange(V,Friend,true);
    if (W<=0.f) return;
    const float S=Friend ? 1.f:-1.f;
    // Цель в локальных метрах P35G. +X направлен влево от героя.
    const Vec Eyes{S*1.19f,1.646f,.071f};
    const float Hit=Strike(Release(V)>0.f ? LastBeat(V):V,!Friend);
    const Vec Palm=!Friend && V.Single && V.Pick==1 ? Vec{S*1.32f,1.364f,.398f}:
        Vec{S*1.07f,1.397f-.157f*Hit,.29f}+Vec{0,.29f-.51f*Hit,1}.Unit()*.08f;
    const Vec Target=Eyes+(Palm+Eyes*(-1))*Follow(V,Friend,.10f);
    const auto H=Get(Bones,4);
    const auto A=Axes::Read(H);
    for (int I=0;I<2;++I)
    {
        const Vec C=Rig.Centers[I],D=Target+H.Point(C)*(-1.f);
        const float X=D.Dot(A.X),Y=D.Dot(A.Y),Z=D.Dot(A.Z);
        const float Yaw=std::clamp(std::atan2(X,Z),-.30f,.30f);
        const float Pitch=std::clamp(std::atan2(Y,std::hypot(X,Z)),-.32f,.21f);
        const float Cy=std::cos(Yaw),Sy=std::sin(Yaw),Cp=std::cos(Pitch),Sp=std::sin(Pitch);
        const Axes Aim{{Cy,0,-Sy},{-Sy*Sp,Cp,-Cy*Sp},{Sy*Cp,Sp,Cy*Cp}};
        Aim.BlendFrom(Axes::Read(Get(Bones,25+I)),W).Put(Bones,25+I,C,C);
    }
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    const float Clock=float(std::fmod(V.Clock,1100.)),T=Bar(V);
    const auto F=Face(V,Friend);
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const bool Play=V.Now==Phase::Play;
    const float Fade=Release(V);
    const Take Signal=Fade>0.f ? LastBeat(V):V;
    const float Accent=Beat(T,.1f,.46f,.87f,1.83f)*(1.f-Fade)+Beat(Bar(Signal),.1f,.46f,.87f,1.83f)*Fade;
    const float Nod=Play ? Beat(std::fmod(T,.5f),.04f,.22f,.25f,.49f):0.f;
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1;P.Pitch=F.Pitch;P.Shoulders=.26f*F.Glance;P.Turn=F.Glance-P.Shoulders;
    P.Lean+=(Friend ? -.026f:.034f)*(Nod+Accent);
    Layer.ShotEyes(F.Glance,F.Pitch);
    if (V.Now==Phase::Answer && V.Part()==2)
    {
        // Плавно выходим на направление глаз в начале куплета, без
        // случайной саккады поверх поворота головы. Моргание идёт своим ходом.
        Layer.Clock=PosadkaDuoPose::State{}.Frame(Clock+6.f-float(V.T),Friend,false).Clock;
        Layer.EyeYaw=0.f;
        Layer.EyePitch=0.f;
    }
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    // У Утюга нос уже ближе к корзине, поэтому на ударе он сильнее
    // работает плечами и меньше наклоняется вдоль оси микрофона.
    const float Lean=Play && Talk ? (Friend ? .024f:.067f)*Accent:0.f;
    PosadkaFirst::Bow(Bones,.024f-.18f*F.Pitch+(Friend ? .027f:.044f)*Nod+Lean);

    // Удерживаем кисти в поле зрения партнёра все три такта. После
    // последнего ответа опускаем руки и разворачиваемся к залу.
    const float Side=Friend ? 1.f:-1.f;
    const float LiftHands=Signal.Now==Phase::Answer ?
        Beat(float(Signal.T),Friend ? .02f:.41f,Friend ? .72f:1.18f,5.34f,5.99f)*(Fade>0.f ? Fade:1.f):0.f;
    if (Friend && V.Single && Play)
    {
        const float Lift=Beat(std::fmod(float(V.T),4.f),1.31f,2.06f,3.17f,3.97f);
        for (float A:{-1.f,1.f})
            Conduct(Bones,A,Lift,{A*(.29f+.061f*Nod),1.67f-.105f*Nod,.292f},{.12f*A,.94f,.37f});
    }
    else if (Friend && V.Single && Signal.Now==Phase::Answer && V.Pick==1)
    {
        const float Clap=Beat(Bar(Signal),.77f,1.f,1.02f,1.35f);
        for (float A:{-1.f,1.f})
            Conduct(Bones,A,LiftHands,{A*(.22f-.159f*Clap),1.355f,.319f},{.16f*A,.11f,1.f});
    }
    else if (Signal.Now==Phase::Answer)
    {
        const float Hit=Strike(Signal,Friend);
        FreeHand(Bones,Side,LiftHands,{Side*.25f,1.397f-.157f*Hit,.29f},
            {0,.29f-.51f*Hit,1.f},.39f+.16f*Hit);
    }
    else if (Talk)
    {
        const float W=V.Now==Phase::Miss ? Beat(T,.72f,1.29f,1.33f,1.97f):Beat(T,.04f,.67f,1.08f,1.94f);
        FreeHand(Bones,Side,W,{Side*(Play ? .295f:.213f),Play ? 1.42f-.11f*Nod:1.276f,.296f},
            {Side*.18f,Play ? .44f-.35f*Nod:.19f,1.f},.38f+.11f*(Play ? Nod:Accent));
    }
    Layer.Gaze(Rig,Bones,2.f);
    Watch(V,Friend,Rig,Bones);
    return Layer.Closed;
}
}
