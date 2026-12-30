// «Первый ряд». Общая траектория ключа и обеих кистей, в см UE от стула.
#pragma once
#include "PosadkaReunionPose.h"

namespace PosadkaFirst
{
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Ramp;
using PosadkaReunion::Gesture::Window;
using PosadkaReunion::Gesture::Get;
using PosadkaReunion::Gesture::Axes;
using PosadkaReunion::Gesture::Cross;

struct Mark { float X,Y,Z,Yaw; };
inline constexpr Mark Stage(bool Utug)
{
    return Utug ? Mark{15,47,0,-100}:Mark{0,-73,0,102};
}

inline Vec Local(Mark M,Vec Point)
{
    const float A=M.Yaw*.01745329252f,C=std::cos(A),S=std::sin(A);
    const float X=Point.X-M.X,Y=Point.Y-M.Y;
    return Vec{X*S-Y*C,Point.Z-M.Z,X*C+Y*S}*.01f;
}

struct KeyFrame
{
    Vec At,X,Y,Z;
    Vec Vector(Vec V) const {return X*V.X+Y*V.Y+Z*V.Z;}
    Vec Point(Vec P) const {return At+Vector(P);}
};

inline KeyFrame Key(float Seconds,float Hold=0)
{
    const float T=std::isfinite(Seconds) ? std::clamp(Seconds,0.f,12.f):0.f;
    const float Signal=Window(T,3.71f,4.43f,4.55f,5.49f);
    const float Verse=Window(T,5.45f,6.29f,8.76f,9.47f);
    const float Beat=Verse*std::sin(6.1f*T);
    const float Offer=Ramp((T-9.16f)/.96f),Receive=Ramp((T-10.56f)/.96f);
    const float Swing=std::sin(3.14159265f*Offer);
    const Vec Start{-22+1.8f*Beat-1.3f*Signal,-26+5*Verse+2*Beat+3*Signal,
                    108+1.25f*std::sin(2.1f*T)+46*Signal+17*Verse+6.1f*Beat};
    // Время сцены замирает на 10,25 с. При E запястья чуть приподнимаются
    // вместе с ключом и оседают перед тем, как Царёв отпустит кольцо.
    const float Held=std::isfinite(Hold) ? std::min(1.2f,std::abs(Hold)):0.f;
    const float Pull=Ramp(Held/.54f),Settle=Ramp((Held-.54f)/.51f);
    const Vec Pause=Vec{0,(Hold<0 ? -.65f:.65f)*Pull,.3f*Pull-.09f*Settle}*Window(T,10.12f,10.25f,10.25f,10.45f);
    const Vec At=Pause+Start*(1-Offer)+Vec{-17,-12,115}*Offer+Vec{-2,0,7}*Swing+Vec{7,13,4}*Receive;
    const float Pitch=(1-Offer)*(.16f+.41f*Signal+.17f*Beat)+.05f*Receive;
    const float Yaw=(1-Offer)*(-.16f+.069f*std::sin(2.4f*T))+.27f*Receive;
    const Vec X{std::cos(Yaw),std::sin(Yaw),0},Y{-X.Y*std::cos(Pitch),X.X*std::cos(Pitch),std::sin(Pitch)};
    return {At,X,Y,Cross(X,Y)};
}

namespace Grip
{
// Локальная система каждой кисти: X к ладони, Y к пальцам, Z к большому пальцу.
inline Vec Roll(Vec V,float A) {return {V.X,V.Y*std::cos(A)-V.Z*std::sin(A),V.Y*std::sin(A)+V.Z*std::cos(A)};}
inline Vec Tilt(Vec V,float A) {return {V.X*std::cos(A)+V.Z*std::sin(A),V.Y,V.Z*std::cos(A)-V.X*std::sin(A)};}
inline Vec Twist(Vec V,float A) {return {V.X*std::cos(A)-V.Y*std::sin(A),V.X*std::sin(A)+V.Y*std::cos(A),V.Z};}
}

inline void Exchange(bool Utug,float T,float* Bones,float Hold=0)
{
    using namespace Grip;
    const float W=Utug ? Ramp((T-9.04f)/.88f) : Ramp((11.74f-T)/.77f);
    if (W<=0) return;
    const auto Frame=Key(Utug ? std::max(T,10.12f):std::min(T,10.45f),Hold);
    const float Reach=Ramp((10.12f-T)/.68f);
    const float Lift=Ramp((T-10.45f)/.148f),Away=Ramp((T-10.48f)/.62f);
    const float Close=Ramp((T-10.42f)/.69f);
    const float Open=Ramp((T-10.71f)/.56f);
    const float Side=Utug ? 1.f:-1.f;
    const int Arm=Utug ? 5:9;
    const Mark M=Stage(Utug);
    // Оба хвата относительно одной детали. Общая фаза 10,12–10,45 с.
    const Vec Anchor=Utug ? Vec{.6912f,17.29f,-5.3033f}+Vec{.8f,7,-7}*Reach
                          : Vec{.7617f,-17.7394f,-5.48037f}+Vec{-5,-16,-6}*Away;
    const Vec Desired=Local(M,Frame.Point(Anchor));
    const Vec Shoulder{Side*.1803f,1.383f,-.005f},Elbow{Shoulder.X,1.093f,-.005f},Wrist{Shoulder.X,.838f,-.005f};
    const Vec Start=Get(Bones,2).Point(Shoulder);
    const Vec D=Desired+Start*(-1),Axis=D.Unit(),Pole{Side*.72f,-1.f,-.27f};
    const Vec Bend=(Pole+Axis*(-Pole.Dot(Axis))).Unit();
    const float L=std::clamp(std::sqrt(D.Size2()),.0351f,.5449f);
    const float Along=(L*L+.29f*.29f-.255f*.255f)/(2*L);
    const Vec Upper=Axis*Along+Bend*std::sqrt(.29f*.29f-Along*Along),Lower=Axis*L+Upper*(-1);
    const Vec Hinge=Cross(Lower,Upper).Unit();

    // Повороты от фаланг к пясти. Параметры подобраны по подушечкам
    // в исходной сетке P35H. Большой палец отходит перед отводом руки.
    const auto Joint=[&](float Curl,bool Thumb=false)
    {
        const auto ToLocal=[&](Vec A)
        {
            if (Thumb)
                A=Utug ? Roll(Tilt(Twist(A,.2f+.31f*Close),.16f+.49f*Close),.12f-.67f*Close)
                       : Roll(Tilt(Twist(A,.67806f-.48f*Open),-.07173f),-.3011f+.55f*Lift);
            else A=Twist(A,-Curl);
            if (Utug)
            {
                A=Twist(Tilt(Roll(A,.00172f),-.04105f),-.19226f);
                A={-A.Z,-A.Y,A.X};
            }
            else A=Twist(Tilt(Roll(A,.092496f),.36087f),.61961f);
            return Local({0,0,0,M.Yaw},Frame.Vector(A)*100.f);
        };
        return Axes{ToLocal({-Side,0,0}),ToLocal({0,-1,0}),ToLocal({0,0,1})};
    };
    const auto Set=[&](int I,Vec Bind,const PosadkaRig::Transform& Parent,Axes Goal)
    {
        return Goal.BlendFrom(Axes::Read(Get(Bones,I)),W).Put(Bones,I,Bind,Parent.Point(Bind));
    };
    const auto Palm=Joint(0);
    const auto A=Set(Arm,Shoulder,Get(Bones,2),Axes::Aim(Upper,Hinge));
    const auto B=Set(Arm+1,Elbow,A,Axes::Aim(Lower,Hinge*.48f+Palm.X*.52f));
    const auto Hand=Set(Arm+2,Wrist,B,Palm);
    const auto Finger=Set(Arm+3,{Side*.1783f,.723f,-.0027f},Hand,Joint(Utug ? -.06463f:.96331f-.82f*Open));
    Set(Utug ? 21:22,{Side*.1673f,.6914f,-.0081f},Finger,Joint(Utug ? -.53819f:1.74287f-1.53f*Open));
    Set(Utug ? 23:24,{Side*.1463f,.7826f,.0413f},Hand,Joint(0,true));
}

inline void WatchKey(bool Utug,float T,const PosadkaRig::Model& Avatar,PosadkaDuoPose::Layer& Layer,
                     float* Bones,float W,float Hold)
{
    const auto Head=Get(Bones,4);
    const auto H=Axes::Read(Head);
    const auto Eye=Head.Point((Avatar.Centers[0]+Avatar.Centers[1])*.5f);
    const Vec D=(Local(Stage(Utug),Key(T,Hold).At)+Eye*(-1)).Unit();
    const float Yaw=std::atan2(-D.Dot(H.X),D.Dot(H.Z)),Pitch=std::asin(std::clamp(D.Dot(H.Y),-1.f,1.f));
    Layer.EyeYaw+=(std::clamp(Yaw,-.42f,.42f)-Layer.EyeYaw)*W;
    Layer.EyePitch+=(std::clamp(Pitch,-.39f,.39f)-Layer.EyePitch)*W;
    Layer.Gaze(Avatar,Bones,2);
}

// У четырёх пальцев P35H общая пара костей. На фазе приёма средний
// поддерживает головку, остальные постепенно охватывают ключ с краёв.
// Отдельно после Skin тела Утюга. P в сантиметрах UE относительно актёра.
inline void Gather(float T,const float* Bones,const PosadkaRig::Vertex& V,Vec& P,
                   Vec* N=nullptr,Vec* Tangent=nullptr)
{
    if (!Bones || T<=10.38f || (V.Joint[0]!=8 && V.Joint[0]!=21) || V.P.Y>=.736f) return;
    const float Web=Ramp((V.P.Y-.675f)/.034f);
    const float Edge=Ramp((V.P.Z-.017f)/.011f),Outer=Ramp((-.0067f-V.P.Z)/(.007f+.018f*Web));
    if (Edge+Outer==0) return;
    const float Small=Ramp((-.041f-V.P.Z)/.009f);
    const float Delay=.095f*Edge+.028f*Outer*(1-Small);
    const float Curl=Ramp((T-10.38f-Delay)/.59f)*Ramp((.729f-V.P.Y)/.039f);
    if (Curl<=0) return;
    const float Fold=Curl*(.39f*Edge+Outer*(.31f+.035f*Small));
    const float Across=Curl*(.139f*Edge-Outer*(.09f+.015f*Small));
    const float Joint=Edge*Curl*Ramp((.6914f-V.P.Y)/.018f);
    const auto Hand=Get(Bones,7);
    const Vec Root=Hand.Point({.1783f,.723f,Edge>0 ? .04f:-.045f}).UE(100);
    const auto R=Axes::Read(Hand);
    const Vec X=R.X.UE(),Y=R.Y.UE(),Z=R.Z.UE();
    const auto Bend=[&](Vec D,bool Position)
    {
        Vec Q{D.Dot(X),D.Dot(Y),D.Dot(Z)};
        if (Joint>0)
        {
            const Vec Tip=Position ? Vec{-.8f,-3.48f,0}:Vec{};
            Q=Tip+Grip::Twist(Q+Tip*(-1),-Joint*.413f);
        }
        Q=Grip::Roll(Grip::Twist(Q,-Fold),Across);
        return X*Q.X+Y*Q.Y+Z*Q.Z;
    };
    P=Root+Bend(P+Root*(-1),true);
    if (N) *N=Bend(*N,false);
    if (Tangent) *Tangent=Bend(*Tangent,false);
}
}
