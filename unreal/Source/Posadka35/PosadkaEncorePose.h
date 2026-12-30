// «На спор». Сцена в боксе, местные см UE от кассетника.
// Скелет P35H в метрах. Ободок наследует голову, бант с пелериной — грудь.
#pragma once
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstPose.h"
#include "PosadkaEncore.h"

namespace PosadkaEncore
{
using PosadkaFirst::Window;
using PosadkaFirst::Ramp;
using PosadkaFirst::Get;
inline PosadkaFirst::Shot Camera(double T)
{
    using Point=PosadkaFirst::Point;
    const auto Track=[T](int Cut,double A,double B,Point From,Point To,Point Aim,Point Last,double Fov)
    {
        const double U=std::clamp((T-A)/(B-A),0.,1.);
        const double S=U*U*(3.-2.*U);
        const auto Lerp=[S](Point P,Point Q)
        {
            return Point{P.X+S*(Q.X-P.X),P.Y+S*(Q.Y-P.Y),P.Z+S*(Q.Z-P.Z)};
        };
        return PosadkaFirst::Shot{Lerp(From,To),Lerp(Aim,Last),Fov,Cut};
    };
    if (T<3.2) return Track(0,0,3.2,{-93,49,145},{-62,41,151},{-5,-57,154},{-6,-62,159},43.);
    // Открываем ободок до банта, не пересекая ось между друзьями.
    if (T<6.4) return Track(1,3.2,6.4,{-25,-94,161},{-18,-86,163},{12,40,156.5},{12,39,159.5},49.);
    if (T<8.3) return Track(2,6.4,8.3,{-166,4,134},{-146,10,140},{8,-7,143},{8,-6,146},62.);
    if (T<9.4) return Track(3,8.3,9.4,{-9,-17,149},{-8,-12,148},{12,31,143},{12,31,143},46.);
    if (T<11.3) return Track(4,9.4,11.3,{-53,15,153},{-45,11,158},{-5,-64,162},{-3,-63,163},49.);
    if (T<14.) return Track(5,11.3,14.,{-41,-74,157},{-36,-69,161},{12,39,159},{12,38,161},54.);
    return Track(6,14.,16.,{-166,-4,159},{-197,-7,156},{7,-13,147},{7,-14,144},59.);
}

inline float Pose(bool Utug,float T,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Avatar,float* Bones)
{
    auto Layer=PosadkaDuoPose::State{}.Frame(T,Utug,false);
    Layer.Clock=0;
    auto& P=Layer.Posture;
    P.Focus=1;
    const float Listen=Window(T,6.52f,7.34f,8.36f,9.32f);
    const float Answer=Window(T,11.11f,11.39f,13.5f,14.12f);
    const float Bounce=Window(T,9.34f,9.67f,13.6f,14.44f)*std::sin((T-9.54f)*8.63938f);
    const float Ring=Window(T,8.52f,8.86f,8.88f,9.24f);
    const float Smile=Window(T,3.14f,3.66f,5.68f,6.58f);
    P.Turn=Utug ? -.018f-.12f*Smile+.08f*Answer:-.167f+.057f*Listen;
    P.Pitch=Utug ? -.072f*Smile-.081f*Listen-.11f*Ring-.038f*Bounce:
        -.18f*Listen+.036f*Bounce-.08f*Window(T,14.12f,14.47f,14.68f,15.23f);
    P.Lean+=Utug ? .028f*Smile+.034f*Answer:.022f*Bounce;
    P.Shoulders=Utug ? -.024f*Answer+.014f*Bounce:-.10f+.054f*Bounce;
    Layer.EyePitch=-.125f*Listen;
    Layer.EyeYaw=Utug ? -.036f:.042f;
    Layer.Gaze(Avatar,Bones,2);
    Gait.Sample(T,0,0,0,0,0,2,Bones,&P);
    PosadkaFooting::Align(Avatar,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,Utug ? .082f*Ring+.023f*Answer:.05f*Listen);
    if (!Utug)
    {
        const auto Wave=Window(T,6.28f,7.3f,8.42f,9.18f)+Window(T,9.22f,9.7f,10.84f,11.54f);
        PosadkaReunion::Gesture::Reach(Bones,1,{.195f,1.226f+.045f*Bounce,.318f},
            {-.53f,.2f,.8f},{.04f,-1.f,.03f},Wave,-.21f);
    }
    return Layer.Closed;
}

inline PosadkaFirst::Diction Speech(bool Utug,float T)
{
    // Привязка ударных слогов к двум половинам одной строки.
    constexpr float A[]={.22f,.55f,.88f,1.2f,1.49f,1.74f,2.0f,2.34f,2.62f,2.96f,
        6.58f,6.91f,7.25f,7.53f,7.82f,8.10f,8.34f,8.58f,8.98f,9.18f,
        9.62f,10.11f,10.36f,10.70f,10.96f,14.22f,14.52f,14.88f,15.19f,15.47f,15.71f};
    constexpr float B[]={3.38f,3.64f,3.93f,4.20f,4.48f,4.73f,5.01f,5.34f,5.71f,5.98f,6.18f,
        11.43f,11.64f,11.90f,12.15f,12.4f,12.76f,13.13f,13.54f};
    auto Sample=[T](const auto& Keys)
    {
        PosadkaFirst::Diction D;
        int Index=0;
        for (const float At:Keys)
        {
            const float W=Ramp(1.f-std::abs(T-At)/.154f);
            D.Jaw+=W*(Index%3 ? .54f:.82f);
            D.Round+=W*(Index%4 ? -.27f:.75f);
            ++Index;
        }
        return D;
    };
    return Utug ? Sample(B):Sample(A);
}

inline void Mouth(bool Utug,float T,PosadkaFirst::Diction D,const float* Bones,const PosadkaRig::Vertex& V,PosadkaRig::Vec& P)
{
    PosadkaFirst::Mouth(Utug,D,Bones,V,P);
    if (!Utug || V.P.Z<.08f || V.P.Y<1.54f || V.P.Y>1.617f) return;
    const float X=std::abs(V.P.X);
    const float Grin=Window(T,3.2f,3.66f,5.64f,6.5f)+Window(T,11.25f,12.3f,13.74f,14.64f);
    const float W=Grin*Window(X,.008f,.029f,.034f,.056f)*Window(V.P.Y,1.54f,1.566f,1.585f,1.617f);
    P=P+Get(Bones,4).Rotate({V.P.X>0 ? W*.11f:-W*.11f,W*.24f,-W*.05f}).UE();
}
}
