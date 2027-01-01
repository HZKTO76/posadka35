// №93. Кабинет. Движение ладоней и диска в общей системе стола, см UE.
#pragma once
#include "PosadkaSummitRun.h"
#include "PosadkaExpression.h"
#include "PosadkaFirstPose.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaDisc
{
inline PosadkaFirst::Mark Where(const PosadkaSummit::Take&,bool Friend)
{
    return Friend ? PosadkaFirst::Mark{0.f,-47.f,0.f,9.f}:PosadkaFirst::Mark{0.f,47.f,0.f,0.f};
}

namespace Motion
{
using PosadkaSummit::Take;
using PosadkaSummit::Phase;
using PosadkaFace::Beat;
using PosadkaFace::Ramp;
inline float Time(const Take& V){return V.Now==Phase::Done ? 9.f:float(V.T);}
inline float GripTime(const Take& V)
{
    return V.Now==Phase::Grab ? Time(V):V.Now==Phase::Leave || V.Now==Phase::Done ? 6.f:0.f;
}
inline float SinceShot(const Take& V,bool Friend)
{
    if (V.DealMade || V.Now!=Phase::Leave) return -2.f;
    return Time(V)-(Friend ? 1.017f:1.061f);
}
inline float Flinch(const Take& V,bool Friend)
{
    return Beat(SinceShot(V,Friend),0.f,.19f,.28f,.87f);
}
inline float Signal(const Take& V)
{
    // Утюг поднимает руку, но даёт знак только по принятому вводу.
    if (V.Now!=Phase::Chime || !V.Signal) return 0.f;
    return Beat(float(V.T-V.SignalAt),0.f,.23f,.32f,.69f);
}

// Возврат к нейтральному взгляду в конце реплики и боя часов позволяет
// сколько угодно ждать на выборе и повторять попытку без скачка шеи.
inline PosadkaFace::Cue Expression(const Take& V,bool Friend)
{
    const float T=Time(V),G=GripTime(V),L=T-(Friend ? 0.f:.21f);
    const bool Office=V.Now==Phase::Office,Chime=V.Now==Phase::Chime,Grab=V.Now==Phase::Grab;
    const bool Leave=V.Now==Phase::Leave || V.Now==Phase::Done;
    const float Jolt=Flinch(V,Friend);
    const float Shock=Beat(SinceShot(V,Friend),.08f,.38f,1.07f,2.83f);
    const float Cue=Friend ? Signal(V):0.f;
    const float Trust=Grab && !V.Distract ? Beat(T,.01f,.61f,.89f,1.52f):0.f;
    const float Nod=Grab && !V.Distract ? Beat(T-(Friend ? 0.f:.27f),.04f,.27f,.32f,.66f):0.f;
    const float Ask=Office ? Beat(L,5.51f,6.46f,7.97f,8.77f):
        Chime ? Beat(T,.03f,.94f,1.95f,2.93f):
        Grab ? Trust:Leave ? (V.DealMade ? Beat(L,5.13f,6.02f,7.12f,8.52f):
            Beat(L,2.32f,3.26f,4.76f,5.88f)):0.f;
    const float Down=Office ? Beat(L,.47f,1.13f,1.92f,2.71f):
        Grab ? (Friend ? Beat(G,1.82f,2.67f,3.02f,3.96f):Beat(G,.96f,1.83f,3.62f,4.64f)):
        Leave && !V.DealMade ? Beat(L,1.36f,1.99f,2.28f,2.94f)+Beat(L,5.22f,6.22f,6.96f,8.37f):0.f;
    const float Alarm=Grab && !V.DealMade ? Ramp(T,3.91f,4.79f):
        Leave && !V.DealMade ? 1.f-Ramp(T,1.f,2.04f):0.f;
    const float Listen=Grab && V.Distract && Friend ? Beat(T,.14f,.58f,1.77f,2.89f):0.f;
    const float Small=.021f*std::sin(float(std::fmod(V.Clock,2512.))*1.81f+(Friend ? 1.2f:0.f));
    const float Front=Friend ? .392f:.263f;
    const float Other=Friend ? .94f:-.97f;
    PosadkaFace::Cue F;
    F.Glance=Front+(Other-Front)*Ask+((Friend ? .73f:-.32f)-Front)*Down+Small;
    F.Pitch=.031f-.048f*Ask-(Friend ? .293f:.564f)*Down-.193f*Cue-.147f*Nod+
        .07f*Alarm-.137f*Jolt-.042f*Shock+.06f*Listen;
    F.Brow=-.21f+.17f*Ask-.18f*Down+.27f*Trust+.49f*Alarm+.64f*Shock+
        (V.Protocol ? -.21f:.4f)*Listen;
    F.Squint=.135f+.14f*Down+.10f*Cue-.08f*Alarm+.24f*Jolt;
    F.Downturn=(Friend ? .43f:.18f)+.23f*Shock+.14f*Alarm-.12f*Trust;
    F.Tension=.48f+.08f*Down+.21f*Alarm+.21f*Jolt+.13f*Shock-.17f*Trust;
    F.Smile=Trust*(Friend ? .085f:.12f);
    if (V.Speak().Actor==(Friend ? 1:0))
    {
        PosadkaFace::Say(F,V.Speak().Text,float(std::fmod(V.T,3.)),PosadkaSummit::LimitMs*.001f);
        F.Jaw*=.66f;F.Round*=.67f;
    }
    return F;
}
}

inline PosadkaFace::Cue Face(const PosadkaSummit::Take& V,bool Friend)
{
    return Motion::Expression(V,Friend);
}

inline PosadkaFirst::Point DiskPlace(const PosadkaSummit::Take& V)
{
    using namespace Motion;
    const float G=GripTime(V);
    const double Draw=Ramp(G,2.4f,3.f),Raise=Ramp(G,3.41f,4.76f),Jolt=Flinch(V,false);
    const double Settle=Beat(G,3.62f,4.56f,4.67f,5.34f);
    const double Rock=Raise*std::sin(std::fmod(V.Clock,2512.)*1.63);
    return {47.-9.*Draw+2.4*Raise+1.6*Settle+1.4*Jolt,
            28.+9.*Draw+4.7*Raise+1.7*Jolt+.19*Rock,
            95.+20.*Raise+2.4*Settle-5.2*Jolt+.38*Rock};
}

namespace Motion
{
// Подъём в два этапа. Сначала кисть проходит вверх возле корпуса,
// затем над передним краем стола. Повороты локтей в системе грудной клетки.
inline void Gesture(float* B,float Side,PosadkaRig::Vec Target,PosadkaRig::Vec Fingers,
                    PosadkaRig::Vec Back,float Weight,float Pole)
{
    if (Weight<=0.f) return;
    using PosadkaReunion::Gesture::Reach;
    Reach(B,Side,{Side*.245f,1.15f,.081f},{Side*.16f,-.042f,.76f},{Side,0.f,-.15f},
          Ramp(Weight,0.f,.67f),-.59f);
    Reach(B,Side,Target,Fingers,Back,Ramp(Weight,.37f,1.f),Pole);
}

// Левая кисть тянет диск двумя пальцами, как в №83. Когда за ближним
// краем стола покажется разъём, правая подхватывает плату снизу. Обе
// точки контакта привязаны к корпусу диска вплоть до последнего кадра.
inline void Carry(const Take& V,float* B)
{
    using namespace PosadkaReunion::Gesture;
    const float G=GripTime(V);
    if (G<=.71f) return;
    const auto Chest=Get(B,2);
    const auto Ax=Axes::Read(Chest);
    const auto Local=[&](Vec Q)->Vec{return {Q.Dot(Ax.X),Q.Dot(Ax.Y),Q.Dot(Ax.Z)};};
    const auto D=DiskPlace(V);
    const auto Wrist=[&](float X,float Y,float Z)
    {
        return PosadkaFirst::Local(Where(V,false),{float(D.X)+X,float(D.Y)+Y,float(D.Z)+Z});
    };
    const float Lift=Ramp(G,.71f,1.41f),Move=Ramp(G,1.41f,2.36f);
    const auto Rest=Get(B,7).Point({.1803f,.838f,-.005f});
    const auto Goal=Wrist(-14.37f,-1.31f,10.39f);
    const auto Aim=Rest*(1.f-Lift)+Vec{.265f,1.183f,.212f}*(Lift-Move)+Goal*Move;
    Reach(B,1.f,Local(Aim+Chest.Point({})*(-1)),Local({.09f*Lift,-1.f+.79f*Lift,Lift}),
          Local({1.f-.975f*Move,Move,0.f}),Ramp(G,.71f,1.06f),-.61f+.75f*Move-2.34f*Ramp(G,2.12f,3.04f));
    if (G<=2.14f) return;
    const auto Under=Wrist(-12.1f,17.85f,-3.195f);
    const float Catch=Ramp(G,2.46f,3.35f);
    const auto Cup=Vec{-.264f,.921f,.227f}*(1.f-Catch)+Under*Catch;
    Reach(B,-1.f,Local(Cup+Chest.Point({})*(-1)),Local({.99f,-.06f-.66f*(1.f-Catch),.056f}),
          Local({-.01f,.96f,.28f}),Ramp(G,2.14f,2.95f),-.64f);
    // Отводим большой палец над кантом, пока остальные заходят снизу.
    const auto Hand=Get(B,11);
    const auto Palm=Axes::Read(Hand);
    const float Angle=.98f*Ramp(G,2.3f,2.92f);
    const float C=std::cos(Angle),S=std::sin(Angle);
    const Axes Thumb{Palm.X*C+Palm.Z*(-S),Palm.Y,Palm.X*S+Palm.Z*C};
    const Vec Base{-.1463f,.7826f,.0413f};
    Thumb.Put(B,24,Base,Hand.Point(Base));
}
}

inline float Pose(const PosadkaSummit::Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    using namespace Motion;
    const float T=Time(V),G=GripTime(V),Jolt=Flinch(V,Friend);
    const auto F=Face(V,Friend);
    const float Clock=float(std::fmod(V.Clock,2512.));
    const float Bend=Ramp(G,.72f,2.19f)-Ramp(G,3.39f,4.79f);
    const float Talk=V.Speak().Actor==(Friend ? 1:0) ? Beat(float(std::fmod(V.T,3.)),.06f,.78f,1.4f,2.66f):0.f;
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=.91f*F.Glance;P.Pitch=F.Pitch;
    P.Shoulders=.18f*F.Glance-(Friend ? 0.f:.101f*Ramp(G,.7f,2.24f));
    P.Lean+=(Friend ? .058f:-.04f)*Jolt;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.037f+.023f*Talk+(Friend ? .15f*Jolt:.164f*Bend-.09f*Beat(G,2.4f,2.95f,3.48f,4.48f)-.068f*Jolt));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    if (Friend)
    {
        const float Cue=Signal(V);
        const float Hand=V.Now==Phase::Chime ? Beat(T,.075f,1.21f,2.27f,2.98f):
            V.Now==Phase::Grab && V.Distract ? Beat(T,.03f,1.17f,1.73f,2.98f):
            V.Now==Phase::Office ? .7f*Talk:0.f;
        Gesture(Bones,-1.f,{-.258f,1.357f-.098f*Cue,.231f+.038f*Cue},
                {-.29f,.53f-.53f*Cue,.82f},{-.51f,.35f,-.75f},Hand,-.45f);
    }
    else
    {
        if (V.Now==Phase::Office)
            Gesture(Bones,-1.f,{-.238f,1.21f,.186f},{.42f,.24f,.88f},{.76f,-.34f,-.36f},.86f*Talk,-.42f);
        Carry(V,Bones);
    }
    Layer.Clock=0.f;Layer.EyeYaw=.25f*F.Glance;Layer.EyePitch=.34f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return std::max(Layer.Closed,Beat(SinceShot(V,Friend),0.f,.054f,.133f,.274f));
}
}
