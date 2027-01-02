// №37. Пробный ролик у киоска. Ключи в секундах от начала каждого плана.
// Голос принадлежит актёру даже тогда, когда он отвечает за прибор.
#pragma once
#include "PosadkaWarmRun.h"
#include "PosadkaStepsPose.h"

namespace PosadkaWarm::Acting
{
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    PosadkaFace::Cue F;
    const float T=float(std::min(30.,V.T));
    const float Clock=float(std::fmod(V.Clock,1100.));
    F.Glance=(Friend ? .17f:-.14f)+.019f*std::sin(Clock*1.8f);
    F.Pitch=-.04f+.012f*std::sin(Clock*1.3f);
    F.Squint=.075f;
    F.Tension=.13f;
    if (Friend) F.Downturn=.69f;
    switch (V.Now)
    {
    case Phase::Greeting:
        if (!Friend)
        {
            const float Wave=Beat(T,.04f,.39f,2.67f,3.16f);
            F.Glance+=.16f*Wave;
            F.Brow=.58f*Wave;
            F.Smile=.81f*Wave;
            F.Squint+=.4f*Beat(T,.68f,.82f,.85f,1.04f);
            F.Pitch+=.094f*Wave-.21f*Beat(T,.51f,.82f,.88f,1.25f);
        }
        break;
    case Phase::Unbox:
        {
            const float Soft=Friend ? Beat(T,2.28f,2.72f,4.57f,5.14f):Beat(T,.08f,.6f,1.99f,2.68f);
            const float Reply=Beat(T,2.33f,2.94f,4.22f,5.05f);
            F.Glance+=(Friend ? .38f:-.49f)*Reply;
            F.Pitch-=.27f*Beat(T,0.f,.55f,2.28f,3.01f);
            F.Brow=.41f*Soft;
            F.Smile=(Friend ? .9f:.55f)*Soft;
            F.Downturn*=1.f-Soft;
            F.Squint+=.16f*Soft;
        }
        break;
    case Phase::Ponder:
        if (!Friend)
        {
            const float Think=Beat(T,.09f,.77f,2.94f,3.74f);
            F.Glance+=.49f*Think;
            F.Pitch+=.19f*Think;
            F.Brow=-.32f*Think+.52f*Beat(T,1.67f,1.94f,2.24f,2.59f);
            F.Squint+=.23f*Think;
            F.Tension+=.32f*Think;
        }
        break;
    case Phase::Vow:
        if (Friend)
        {
            const float No=Beat(T,.17f,.49f,2.26f,3.12f);
            F.Glance+=No*(.54f+.15f*std::sin(8.8f*T));
            F.Pitch+=.11f*No;
            F.Brow=-.56f*No;
            F.Tension+=.56f*No;
            F.Squint+=.12f*No;
        }
        break;
    case Phase::Call:
        if (Friend)
        {
            const float Ring=Beat(T,.06f,.31f,.42f,.87f);
            const float Dive=Beat(T,.48f,.83f,2.34f,3.13f);
            F.Glance+=.38f*Dive;
            F.Pitch+=.15f*Ring-.31f*Dive;
            F.Brow=.85f*Ring+.38f*Dive;
            F.Smile=.69f*Dive;
            F.Downturn*=1.f-Dive;
        }
        break;
    case Phase::Squint:
        if (!Friend)
        {
            // Сначала глаза, затем голова. Зубы остаются видны в немой паузе.
            const float Turn=Beat(T,.02f,.41f,1.81f,2.34f);
            const float Grit=Beat(T,.27f,.62f,1.64f,2.17f);
            F.Glance-=.76f*Turn;
            F.Pitch+=.096f*Turn;
            F.Brow=.54f*Beat(T,0.f,.19f,.28f,.46f)-.57f*Grit;
            F.Tension+=.85f*Grit;
            F.Squint+=.32f*Grit;
            F.Jaw=.43f*Grit;
            F.Round=-.79f*Grit;
            F.Smile=.22f*Grit;
        }
        break;
    case Phase::TakeOne:
        F.Brow=.26f*Beat(T,.16f,.41f,.83f,1.31f);
        F.Smile=.36f*Beat(T,.74f,1.23f,2.65f,3.53f);
        break;
    default:break;
    }
    if (V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev))
        PosadkaFace::Say(F,V.Line(),V.SpeechTime(),V.SpeechLength());
    return F;
}

// Кисть у подбородка. Запястье идёт по дуге, в конце следует за
// головой. Направление сгиба локтя задаём около корпуса, ладонь
// и последние фаланги разворачиваются только на подходе к лицу.
inline void Think(float* B,float W,float Jaw)
{
    if (W<=0.f) return;
    using namespace PosadkaReunion::Gesture;
    const Vec Shoulder{-.1803f,1.383f,-.005f},Elbow{-.1803f,1.093f,-.005f},Wrist{-.1803f,.838f,-.005f};
    const auto H=Get(B,4);
    const Vec Base=Get(B,2).Point(Shoulder),Rest=Get(B,11).Point(Wrist);
    const Vec Via{-.08f,0,.29f};
    // Челюсть смещается от артикуляции. Следуем за краем подбородка.
    const Vec Anchor=H.Point({-.069f,1.38f,.2306f+.00198f*Jaw});
    const auto To=Rest*(1.f-W)+Anchor*W+Via*(4.f*W*(1.f-W))+Base*(-1.f);
    const float D=std::clamp(std::sqrt(To.Size2()),.0351f,.5449f);
    const auto Axis=To.Unit();
    const auto Start=Get(B,9).Point(Elbow)+Base*(-1.f);
    const auto A0=(Rest+Base*(-1.f)).Unit();
    const auto Side=(Start+A0*(-Start.Dot(A0))).Unit();
    const auto Pole=Side*(1.f-W)+Vec{-.43f,-1.f,.58f}*W;
    const auto Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float Along=(D*D+.29f*.29f-.255f*.255f)/(2.f*D);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along);
    const Vec Lower=Axis*D+Upper*(-1.f);
    const Vec Hinge=Cross(Lower,Upper).Unit();
    const float Curl=PosadkaFace::Ramp(W,.15f,1.f);
    const auto Palm=Axes::Aim({.43f,.90f,.06f},{0,0,-1}).InChest(H).BlendFrom(Axes::Read(Get(B,11)),Curl);
    const auto Arm=Axes::Aim(Upper,Hinge*W+Axes::Read(Get(B,9)).X*(1.f-W)).Put(B,9,Shoulder,Base);
    const auto Fore=Axes::Aim(Lower,(Hinge*.46f+Palm.X*.54f)*W+Axes::Read(Get(B,10)).X*(1.f-W))
        .Put(B,10,Elbow,Arm.Point(Elbow));
    const auto Hand=Palm.Put(B,11,Wrist,Fore.Point(Wrist));
    const auto Digits=[&](int K,Vec At,const Transform& Parent,Vec Direction)
    {
        return Axes::Aim(Direction,{0,0,-1}).InChest(H).BlendFrom(Axes::Read(Get(B,K)),Curl)
            .Put(B,K,At,Parent.Point(At));
    };
    const auto Mid=Digits(12,{-.1783f,.723f,-.0027f},Hand,{.38f,.51f,-.73f});
    Digits(22,{-.1673f,.6914f,-.0081f},Mid,{.39f,-.15f,-.91f});
    Digits(24,{-.1463f,.7826f,.0413f},Hand,{.12f,.98f,-.17f});
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using PosadkaFace::Beat;
    using PosadkaReunion::Gesture::Reach;
    const float T=float(std::min(V.T,30.)),Clock=float(std::fmod(V.Clock,1100.));
    const auto F=Acting::Face(V,Friend);
    const float OfferHand=Friend && V.Now==Phase::Call ? Beat(T,.55f,1.64f,2.27f,3.18f):0.f;
    const float Dive=Friend && V.Now==Phase::Call ? Beat(T,1.08f,1.86f,2.02f,2.8f):0.f;
    const float Hello=!Friend && V.Now==Phase::Greeting ? Beat(T,.08f,.77f,2.29f,3.14f):0.f;
    const float Grin=!Friend && V.Now==Phase::Squint ? Beat(T,.14f,.58f,1.81f,2.34f):0.f;
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;
    P.Turn=F.Glance*.81f;
    P.Pitch=F.Pitch+.12f*Dive;
    P.Shoulders+=.14f*Dive-.24f*Grin;
    P.Lean+=.052f*Hello-.046f*Grin;
    Layer.ShotEyes(F.Glance,F.Pitch);
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    PosadkaFirst::Bow(Bones,.054f+.37f*Dive-.068f*Grin);
    if (Hello>0.f)
    {
        // Размахивать только при поднятой кисти. Иначе короткая дуга
        // ориентации пальцев меняет знак ещё на подъёме руки.
        const float Wave=.28f*Beat(T,.78f,1.f,2.03f,2.28f)*std::sin((T-.78f)*9.f);
        Reach(Bones,-1.f,{-.248f,1.499f,.252f},{Wave,.96f,.29f},{0,0,1.f},Hello,.31f);
    }
    else if (V.Now==Phase::Ponder && !Friend) Think(Bones,Beat(T,.03f,.98f,2.79f,3.76f),F.Jaw);
    else if (OfferHand>0.f)
    {
        // К краю столика сначала поднимается рука, затем наклоняется корпус.
        const float Over=1.f-Dive;
        Reach(Bones,-1.f,{-.313f,1.369f+.181f*Over,.506f-.15f*Over},
              {-.34f,-.11f+.30f*Over,.93f},{.12f,.94f,.2f},OfferHand,.33f);
    }
    else if (V.Now==Phase::Vow && Friend)
        Reach(Bones,1.f,{.29f,1.305f,.335f},{.12f,.94f,.24f},{0,0,1},Beat(T,.11f,.61f,1.68f,2.79f),.06f);
    else if (V.Now==Phase::Unbox)
    {
        const float Side=Friend ? 1.f:-1.f;
        const float Offer=Friend ? Beat(T,2.32f,2.95f,4.11f,5.04f):Beat(T,.21f,.96f,1.86f,2.58f);
        Reach(Bones,Side,{.32f*Side,1.167f,.406f},{-.31f*Side,.11f,.91f},{0,-1,0},Offer,-.38f);
    }
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
