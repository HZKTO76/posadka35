// №21. Царёв на каталке. В P35G +X влево от актёра, +Y к голове, +Z вперёд.
// В конце укладываем весь скелет на спину. Оси и ноль компонента как у Gurney(false).
#pragma once
#include "PosadkaReunionPose.h"
#include "PosadkaExpression.h"

namespace PosadkaWard
{
inline constexpr const char* Plea="Ты вторую строчку забыл.";

namespace Patient
{
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Axes;
using PosadkaReunion::Gesture::Get;
using PosadkaFace::Beat;
using PosadkaFace::Ramp;
inline float Clock(float T){return std::isfinite(T) ? std::clamp(T,0.f,7.f):0.f;}
inline float Tap(float T)
{
    return Beat(T,1.015f,1.15f,1.16f,1.282f)+Beat(T,1.301f,1.43f,1.44f,1.61f);
}
inline float Shock(float T){return Beat(T,3.45f,3.552f,3.58f,3.93f);}
// При промахе в Rescue::Travel рама откатывается к изголовью с 5 до 5,3 с.
// Рука отстаёт в сторону ног, при торможении уходит обратно и успокаивается.
inline float Recoil(float T,bool Caught)
{
    return Caught ? 0.f:Beat(T,5.f,5.11f,5.14f,5.31f)-.48f*Beat(T,5.22f,5.34f,5.37f,5.62f);
}
inline float Flinch(float T,bool Caught)
{
    return Caught ? 0.f:Beat(T,5.043f,5.118f,5.183f,5.31f);
}
inline float Brace(float T,bool Caught)
{
    return Ramp(T,3.45f,3.66f)*(1.f-(Caught ? .96f:.53f)*Ramp(T,5.f,6.29f));
}
inline float Call(float T){return Beat(T,.16f,.86f,3.15f,3.63f);}

// Запястье правой руки тянется к ближнему поручню, левой — к животу.
// Локоть на пересечении сфер двух костей руки, сгиб не меняет длину костей.
inline void Arm(float* Bones,bool Left,Vec Target,Vec Fingers,Vec Back,float Curl)
{
    const float Side=Left ? 1.f:-1.f;
    const int I=Left ? 5:9;
    const auto Chest=Get(Bones,2);
    const Vec Shoulder{.1803f*Side,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const Vec Delta=Target+Chest.Point(Shoulder)*(-1.f);
    const float D=std::clamp(std::sqrt(Delta.Size2()),.0351f,.5449f);
    const Vec Direction=Delta.Unit();
    const Vec Pole=Left ? Vec{.93f,-.52f,-.47f}:Vec{-.24f,0,-1.f};
    const Vec Bend=(Pole+Direction*(-Direction.Dot(Pole))).Unit();
    const float Reach=(D*D+.29f*.29f-.255f*.255f)/(2*D);
    const Vec Upper=Left ? Direction*Reach+Bend*std::sqrt(std::max(0.f,.29f*.29f-Reach*Reach)):
        (Vec{-.295f,1.10f,-.057f}+Chest.Point(Shoulder)*(-1)).Unit()*.29f;
    const Vec Forearm=(Delta+Upper*(-1.f)).Unit()*.255f;
    const Vec Hinge=PosadkaReunion::Gesture::Cross(Forearm,Upper).Unit();
    const auto Palm=Axes::Aim(Fingers,Back);
    const auto A=Axes::Aim(Upper,Hinge).Put(Bones,I,Shoulder,Chest.Point(Shoulder));
    const auto B=Axes::Aim(Forearm,Hinge*.39f+Palm.X*.61f).Put(Bones,I+1,Elbow,A.Point(Elbow));
    const auto Hand=Palm.Put(Bones,I+2,Wrist,B.Point(Wrist));
    const auto Fold=[&](float Angle)
    {
        const float S=std::sin(Angle)*Side,C=std::cos(Angle);
        return Axes{Palm.X*C+Palm.Y*(-S),Palm.Y*C+Palm.X*S,Palm.Z};
    };
    const Vec Finger{Side*.1783f,.723f,-.0027f},Tip{Side*.1673f,.6914f,-.0081f};
    const auto Knuckle=Fold(.12f+.91f*Curl).Put(Bones,I+3,Finger,Hand.Point(Finger));
    Fold(.19f+1.82f*Curl).Put(Bones,Left ? 21:22,Tip,Knuckle.Point(Tip));
    const Vec Thumb{Side*.1463f,.7826f,.0413f};
    const float Opposition=(Left ? .53f:.94f)*Curl;
    const float S=std::sin(Opposition),C=std::cos(Opposition);
    // При сжатии правой кисти большой палец проходит поперёк
    // указательного поверх фаланг, не сквозь них.
    const float CrossOver=Left ? 0.f:.51f*Curl;
    const float U=std::sin(CrossOver),V=std::cos(CrossOver);
    const Vec ThumbX=Palm.X*V+Palm.Y*U,ThumbY=Palm.Y*V+Palm.X*(-U);
    Axes{ThumbX,ThumbY*C+Palm.Z*S,Palm.Z*C+ThumbY*(-S)}.Put(Bones,Left ? 23:24,Thumb,Hand.Point(Thumb));
}
}

inline PosadkaFace::Cue Face(float Seconds,bool Caught)
{
    using namespace Patient;
    const float T=Clock(Seconds),Jolt=Shock(T),Hold=Brace(T,Caught),Seek=Call(T);
    const float Reflex=Flinch(T,Caught);
    const float Release=Beat(T,5.f,5.43f,5.67f,6.58f)*(Caught ? 1.f:.44f);
    PosadkaFace::Cue C;
    C.Tension=.45f+.19f*Seek+.13f*Tap(T)+.36f*Hold+.18f*Jolt-.25f*Release+.12f*Reflex;
    C.Brow=-.32f+.46f*Beat(T,1.68f,2.12f,2.52f,3.28f)-.43f*Hold-.21f*Jolt+.22f*Release-.13f*Reflex;
    C.Squint=.29f-.17f*Seek+.30f*Hold+.17f*Jolt+.14f*Release;
    C.Jaw=.042f*(1.f-Hold)+.25f*Release;
    C.Round=.21f*Release;
    C.Glance=.06f+.151f*Beat(T,.02f,.22f,1.46f,1.67f)-.123f*Beat(T,1.47f,1.68f,3.27f,3.52f)+.08f*Ramp(T,4.38f,4.56f)-.033f*Beat(T,4.01f,4.12f,4.28f,4.46f);
    C.Pitch=-.094f*Beat(T,.38f,.66f,1.45f,1.67f)+.121f*Beat(T,1.47f,1.7f,3.28f,3.51f);
    PosadkaFace::Say(C,Plea,T-1.9f,1.3f);
    return C;
}

inline float Pose(float Seconds,bool Caught,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Avatar,float* Bones,
                  const PosadkaFace::Cue* Riding=nullptr,float ClockTime=0.f,float Relax=0.f,float HeadTurn=0.f)
{
    using namespace Patient;
    if (!Bones) return 0;
    const float T=Clock(Seconds),Kick=Shock(T),Hold=Brace(T,Caught),Seek=Call(T);
    const float Breath=(.49f+.49f*std::sin(2.88f*(Riding ? ClockTime:T)-.71f))*(1.f-.89f*Hold);
    const float Inhale=Beat(T,1.42f,1.79f,1.96f,2.96f);
    const float Lift=Beat(T,.27f,.91f,1.73f,2.59f);
    const float Exhale=Ramp(T,5.f,6.42f)*(Caught ? 1.f:.42f);
    // Неподвижная опора таза. Независимые повороты поясницы, груди,
    // шеи и затылка. После стука взгляд приходит к Утюгу раньше головы.
    float Q[25][4]{};
    const auto Turn=[&](int I,float Pitch,float Yaw)
    {
        const float CX=std::cos(Pitch*.5f),SX=std::sin(Pitch*.5f);
        const float CY=std::cos(Yaw*.5f),SY=std::sin(Yaw*.5f);
        Q[I][0]=SX*CY; Q[I][1]=SY*CX; Q[I][2]=SX*SY; Q[I][3]=CX*CY;
    };
    for (auto& R:Q) R[3]=1;
    const float Rise=.023f*Breath+.018f*Inhale+.046f*Kick+.016f*Hold+.0017f*Hold*std::sin(21.f*T);
    const float Appeal=Beat(T,1.56f,2.15f,3.3f,3.62f);
    Turn(1,.002f+Rise,-.008f*Seek);
    Turn(2,.051f*Appeal+.039f-1.21f*Rise,-.014f*Seek-.031f*Kick);
    const float Look=.442f*Appeal-.24f-.41f*Seek+.32f*Kick+.14f*Hold+.12f*Exhale+HeadTurn;
    Turn(3,.138f*Appeal+.119f-1.35f*Rise-.011f*Hold+.018f*(1.f-Seek)*(1.f-Hold),.43f*Look);
    Turn(4,-.498f*Appeal+.049f+.043f*Lift+.118f*Kick+.03f*Hold-.043f*Exhale,.57f*Look);
    // Левая нога слегка поджата, стопы расходятся под своим весом.
    for (int I:{13,17})
    {
        const bool Left=I==13;
        const float Bend=Left ? .305f+.034f*Hold+.05f*Kick:.118f+.014f*Kick;
        const float Angle=Left ? .24f:-.19f;
        Turn(I,-Bend,-.36f*Angle);
        Turn(I+1,Bend+(Left ? .196f:.185f)+1.06f*Bend,0);
        Turn(I+2,-.195f-1.06f*Bend-.245f+.044f*Hold,Angle*1.66f);
    }
    if (!Gait.Keyframe(.94f,Q,Bones)) Gait.Sample(0,0,0,0,0,0,2,Bones);
    const float Lag=Riding ? 0.f:Recoil(T,Caught);
    const float Reflex=Riding ? 0.f:Flinch(T,Caught);
    const float PalmHeight=.276f+.007f*Breath+.002f*Appeal+.018f*Hold+.019f*Kick;
    Arm(Bones,true,{.14f,1.084f-.012f*Lag,PalmHeight+.006f*Reflex},
        {-.98f,-.37f,-.063f},{0,0,1},Riding ? .944f-.856f*Relax:.082f+.226f*Hold+.17f*Reflex);
    Arm(Bones,false,{-.285f+.011f*Lift-.04877f*Tap(T),.88f+.015f*Lift+.033f*Kick,
        -.01f+.064f*Lift+.064f*Kick+.020f*Hold},{-.05f-.245f*Lift-.314f*Tap(T),-1,.04f+.23f*Lift},{1,0,0},.19f+.69f*Lift+.4f*Hold);
    // В UE (+X, +Y, +Z) = (левая рука, ноги, лицо). Глаза остаются
    // в системе головы, как у направленных сцен UPosadkaHero.
    for (int I=0;I<25;++I)
    {
        const auto A=Get(Bones,I);
        for (int J=0;J<4;++J)
        {
            auto* V=Bones+I*12+J;
            V[0]=A.M[4+J]-(J==3 ? .94f:0.f);
            V[4]=A.M[8+J]+(J==3 ? .978f:0.f);
            V[8]=A.M[J];
        }
    }
    const auto Cue=Riding ? *Riding:Face(T,Caught);
    PosadkaDuoPose::Layer Layer;
    Layer.EyeYaw=Cue.Glance;
    Layer.EyePitch=Cue.Pitch;
    Layer.Gaze(Avatar,Bones,2.f);
    if (Riding) return PosadkaRig::Blink(ClockTime);
    const float Closed=Beat(T,-.1f,0,.04f,.34f)+Beat(T,1.58f,1.64f,1.67f,1.8f)+
        Beat(T,3.45f,3.514f,3.69f,3.98f)+Beat(T,5.08f,5.21f,5.39f,5.9f)*(Caught ? 1.f:.45f);
    return Closed+(1.f-Closed)*Reflex;
}
}
