// Съёмка у «Кубены». Ось +Y от окна к улице. Размеры в сантиметрах UE.
#pragma once
#include "PosadkaCafe.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstPose.h"
#include "PosadkaExpression.h"
#include "PosadkaHandset.h"

namespace PosadkaCafe
{
using PosadkaRig::Vec;
using PosadkaFirst::Window;
using PosadkaFirst::Ramp;
using PosadkaFirst::Local;
using PosadkaFirst::Mark;
inline constexpr Mark Actor{11,35,0,-98};
inline constexpr PosadkaBay::Lamp Light[]={
    {-25,-49,202, 10,32,141, 272,76,16,268, 1.f,.68f,.43f,true},
    {91,66,215, 7,32,161, 485,42,57,292, .47f,.72f,1.f,true},
    {-108,63,155, 5,8,113, 66,76,72,283, .62f,.81f,1.f,false},
    {520,546,155,520,574,148, 590,110,92,158, 1.f,.56f,.22f,false},
    {135,528,222,135,550,105, 407,30,18,280, .45f,.67f,1.f,false},
    {769,528,222,769,550,105, 512,30,18,280, 1.f,.64f,.27f,false}
};
inline Vec KeyAt(const Take& Shot)
{
    const float Slide=!Shot.Return && Shot.Missed() ? 0.f:Ramp((float(Shot.T)-4.1f)/.64f);
    return {-14.11f,-19.8f-7.6f*(Shot.Return ? 1-Slide:Slide),103.325f};
}
inline Vec TargetPad(const Take& Shot)
{
    const float T=float(Shot.T);
    const Vec Key=KeyAt(Shot)+Vec{1.11f,0,.306f};
    if (Shot.Return) return Key;
    const float Tap=Ramp((T-3.60f)/.37f);
    return Shot.Pick==1 ? Key:Key*(1-Tap)+Vec{-13,-20,103.801f}*Tap;
}
inline PosadkaStory::Handset::Mesh Recorder()
{
    auto Phone=PosadkaStory::Handset::Build();
    using namespace PosadkaStory::Handset;
    Phone.Part({-.413,0,0},Axis::Face,0.,0.,12,{
        {0,.745,0,Mask},{.015,.674,20,{0x87322b,.3f,.01f}},{.016,.59,90,{0xc93122,.2f,.01f}}});
    for (auto& V:Phone.Vertices)
    {
        const auto Tilt=[](float* P)
        {
            // Телефон лежит на ободке камеры и противоположной кромке чехла.
            // Разница толщины 0,131 см, расстояние между опорами 12,795 см.
            constexpr float C=.999947592f,S=.010237838f;
            const float X=P[0],Y=P[1];
            P[0]=C*Y-S*X; P[1]=-P[2]; P[2]=-C*X-S*Y;
        };
        Tilt(V.Position);
        Tilt(V.Normal);
        V.Position[0]-=13; V.Position[1]-=20; V.Position[2]+=103.36896f;
    }
    return Phone;
}

inline std::string_view Spoken(std::string_view Label)
{
    const auto Space=Label.find("    ");
    return Space==Label.npos ? std::string_view{}:Label.substr(Space+4);
}

inline PosadkaFace::Cue Face(const Take& Shot)
{
    const float T=float(Shot.T);
    PosadkaFace::Cue C{};
    if (!Shot.Author())
    {
        const float W=Window(T,.1f,.68f,1.8f,2.5f);
        C.Tension=(Shot.Return ? .12f:.39f)*W+.29f*Window(T,3.81f,4.46f,4.86f,5.8f)+
            (!Shot.Return ? .57f*Window(T,5.21f,5.72f,6.22f,6.36f):0.f);
        C.Smile=Shot.Return ? .27f*W:Shot.Pick==3 ? .16f*W:0.f;
        C.Brow=.31f*W-.58f*Window(T,2.45f,3.55f,4.69f,5.44f);
        C.Squint=.17f*Window(T,3.22f,3.87f,4.42f,5.4f);
        PosadkaFace::Say(C,Spoken(Shot.Opening()),T-.32f,2.08f);
        if (!Shot.Return && Shot.Actual()!=1 && T>=4.3f) PosadkaFace::Say(C,Spoken(Shot.Subtitle()),T-4.3f,2.03f);
    }
    else
    {
        const float W=Window(T,6.41f,7.35f,8.92f,9.94f);
        C.Smile=(Shot.Return ? .52f:Shot.Actual()==3 ? .21f:0.f)*W;
        C.Tension=(Shot.Return ? .1f:.47f)*W;
        C.Brow=Shot.Return ? .37f*W:-.61f*W;
        C.Squint=.14f*W;
        PosadkaFace::Say(C,Spoken(Shot.Closing()),T-7.25f,2.60f);
    }
    return C;
}

inline float Pose(const Take& Shot,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Avatar,float* Bones)
{
    const bool Friend=!Shot.Author();
    const float T=float(Shot.T);
    auto Layer=PosadkaDuoPose::State{}.Frame(T,Friend,false);
    Layer.Clock=0;
    auto& P=Layer.Posture;
    const float Reach=Friend ? Window(T,2.31f,3.74f,4.98f,6.17f):0.f;
    const float Look=Friend ? Window(T,2.24f,3.12f,4.91f,5.59f):Window(T,6.2f,6.35f,7.15f,8.06f);
    const float Eyes=Friend ? Window(T,2.02f,2.84f,4.78f,5.38f):Window(T,6.1f,6.31f,6.98f,7.82f);
    P.Focus=1;
    P.Shoulders=-.12f*Reach;
    P.Turn=-.115f-.21f*Look;
    P.Pitch=-.08f-.38f*Look-.107f*Window(T,8.84f,9.12f,9.22f,9.69f);
    Layer.EyePitch=-.32f*Eyes;
    Layer.EyeYaw=-.07f-.14f*Eyes;
    Layer.Gaze(Avatar,Bones,2);
    Gait.Sample(T,0,0,0,0,0,2,Bones,&P);
    PosadkaFooting::Align(Avatar,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,.47f*Reach+.034f*Look);
    if (Reach>0)
    {
        const float Clear=1-Window(T,3.73f,4.10f,4.75f,5.17f);
        const float Arc=4*Reach*(1-Reach);
        // Над кромкой кисть проходит по одному пути, даже если ключ далеко.
        const auto At=TargetPad(Shot);
        const auto Point=At+Vec{-3*Arc,(-12.f-At.Y)*Clear,6.1f*Clear+8*Arc};
        PosadkaFirst::TouchPadIK(Bones,Reach,Local(Actor,Point));
    }
    return Layer.Closed;
}

inline PosadkaFirst::Shot Camera(const Take& Shot)
{
    const double T=Shot.T;
    if (T<1.10) return {{-99+14*T,247-17*T,171-2*T},{0,-30,170},67,0};
    if (T<2.74) return {{-37+3*T,-52,164},{7,25,163.-17.*Ramp(float((T-2.27)/1.24))},49,1};
    if (T<5.64) return {{-45+2*(T-3.52),-44,127},{-13,-22,104},38,2};
    if (!Shot.Author()) return {{-73,-33,157},{0,25,157},56,3};
    if (T<7.25) return {{-45,-44,127},{-13,-22,104},38,4};
    return {{-32+2*(T-7),-65,161},{7,25,156.+7.*Ramp(float((T-7.25)/.94))},46,5};
}
}
