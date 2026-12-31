// №57. Два конца одной линии, между героями закрытая штора.
// Камеры в мировых см. Для телефонов один и тот же захват P35H,
// что у пассажира «Двух ключей», без смещения от автомобильного кресла.
#pragma once
#include "PosadkaEightRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaEightSet.h"
#include "PosadkaBenchHand.h"
#include "PosadkaPassenger.h"

namespace PosadkaEight
{
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
inline Mark Where(const Take&,bool Friend)
{
    const auto P=Friend ? Set::Utug:Set::Tsarev;
    return {float(P.X),float(P.Y),float(P.Z),0.f};
}
inline PosadkaPassenger::Mount Receiver(bool Friend)
{
    const auto A=Friend ? Set::Utug:Set::Tsarev,P=Set::Phone(Friend);
    PosadkaPassenger::Mount Grip({0,0,0,float(Set::Pitch),0,0,0,0});
    Grip.Centre={float(A.Y-P.Y)*.01f,float(P.Z-A.Z)*.01f,float(P.X-A.X)*.01f};
    return Grip;
}
inline float LocalTime(const Take& V){return float(std::clamp(V.T-2.*V.Part(),0.,2.));}

inline Shot Camera(const Take& V)
{
    using PosadkaFirst::Point;
    using PosadkaFace::Ramp;
    const int I=V.Part();
    const double U=Ramp(LocalTime(V),0.f,2.f);
    const auto Local=[](bool Friend,Point Eye,Point Target,double Fov,int Cut)
    {
        const auto A=Friend ? Set::Utug:Set::Tsarev;
        return Shot{{A.X+Eye.X,A.Y+Eye.Y,A.Z+Eye.Z},{A.X+Target.X,A.Y+Target.Y,A.Z+Target.Z},Fov,Cut};
    };
    const auto Close=[&](bool Friend)
    {
        // Встречные взгляды. Одинаковая высота глаз связывает две комнаты.
        const double S=Friend ? -1.:1.;
        return Local(Friend,{97.-6.*U,44.*S,155.-6.*U},{14.,0.,160.},52.,Friend ? 352:353);
    };
    const auto Display=[](bool Friend)
    {
        const auto P=Set::Phone(Friend);
        return Shot{{P.X-15.,P.Y+.15,P.Z+8.1},P,73.5,Friend ? 356:355};
    };
    const auto Grip=[&]()
    {
        // Обратный план. Кисти и торцы внизу, глаза над аппаратом.
        return Local(true,{112.-7.*U,-11.+8.*U,119.+3.*U},{12.,0.,149.},73.,354);
    };
    const auto Keys=[&](double K)
    {
        return Local(false,{32.+6.*K,20.,161.},{57.,20.,103.},62.,357);
    };
    const auto Finger=[&]()
    {
        return Local(false,{53.,67.,114.},{46.,18.,104.},42.,358);
    };
    switch (V.Now)
    {
    case Phase::Entry:
        if (!I) return Grip();
        if (I==1) return Close(false);
        return Close(true);
    case Phase::Ready:return Display(false);
    case Phase::Lead:return Local(false,{123.-13.*U,43.+7.*U,153.},{17.,0.,143.},78.,359);
    case Phase::Count:
    {
        // В режиме без таймера монтаж следует счёту игрока.
        const bool Back=V.Misses>=2 ? V.Hits>=2:V.T>=1.5;
        if (V.Bar==0) return Back ? Finger():Keys(Ramp(float(V.T),0.f,1.5f));
        return Back ? Display(false):Keys(1.);
    }
    case Phase::Slip:return Close(I==0);
    case Phase::Reply:
        if (!I) return Display(true);
        if (I==1) return Close(true);
        return Close(false);
    case Phase::Choose:return Local(false,{122.,12.,143.},{16.,-4.,142.},78.,359);
    case Phase::Wait:case Phase::Leave:
        if (!I) return Grip();
        if (I==1) return Close(false);
        return Close(V.Pick==2);
    default:return Local(false,{88.,76.,133.},{16.,0.,154.},63.,360);
    }
}

// Сигнал запускает движение кисти, не таймер сцены. При ошибке палец
// останавливается над крышкой, при успехе касается её на несколько кадров.
inline float Stroke(const Take& V)
{
    if (V.Last<0) return 0.f;
    return PosadkaFace::Beat(float(V.Since),0.f,.087f,.143f,.363f)*(V.Good ? 1.f:.42f);
}
inline PosadkaRig::Vec StrikePoint(const Take& V)
{
    const float Swing=1.f-Stroke(V);
    return {-.18f,1.02f+.042f*Swing,.49f-.012f*Swing};
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    using PosadkaFace::Beat;
    const float D=float(V.T),T=LocalTime(V);
    const bool Talk=V.Speaker()==(Friend ? Voice::Utug:Voice::Tsarev);
    const float Phrase=Beat(T,.02f,.31f,1.24f,1.98f);
    const float Hit=V.Last>=0 ? Beat(float(V.Since),.03f,.15f,.17f,.44f):0.f;
    const float Fail=V.Now==Phase::Slip ? Beat(D,.01f,.55f,2.64f,3.96f):0.f;
    const float Escape=V.Now==Phase::Leave ? Beat(D,.09f,.61f,4.46f,5.97f):0.f;
    const float Listen=V.Now==Phase::Entry ? Beat(D,.1f,1.11f,2.83f,4.07f):
        V.Now==Phase::Reply ? Beat(D,1.54f,2.45f,3.42f,4.34f):
        V.Now==Phase::Wait || V.Now==Phase::Leave ? Beat(D,1.35f,2.67f,3.68f,4.66f):0.f;
    const float Relief=V.Now==Phase::Reply ? Beat(D,.12f,.62f,1.09f,1.84f):0.f;
    const float Up=std::max(Listen,.51f*Fail);
    PosadkaFace::Cue F;
    F.Glance=std::lerp(Friend ? 0.f:-.226f,Friend ? -.38f:.42f,Up);
    F.Pitch=std::lerp(-.474f,-.026f,Up)-.043f*Hit;
    F.Tension=.14f*Phrase+.44f*Fail+.41f*Escape+.21f*Hit;
    F.Brow=(Talk ? .21f:-.12f)*Phrase-.46f*Fail-.39f*Escape+.23f*Listen+.17f*Hit;
    F.Squint=.24f*Fail+.09f*Escape+.17f*Relief;
    F.Smile=Relief*(Friend ? .26f:.19f);
    if (Talk)
    {
        F.Pitch-=.044f*Beat(T,.28f,.62f,.71f,1.f);
        PosadkaFace::Say(F,V.Line(),T-.04f,1.86f);
    }
    return F;
}

inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    const auto F=Face(V,Friend);
    auto& P=Layer.Posture;
    P.Focus=1.f;P.Turn=F.Glance;P.Shoulders=F.Glance*.17f;
    P.Pitch=F.Pitch;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    PosadkaFirst::Bow(Bones,.045f+.014f*Stroke(V));
    PosadkaFooting::Align(Rig,Bones,0.f,0,0);
    const auto Phone=Receiver(Friend);
    PosadkaPassenger::Grip(Phone,Bones,1.f);
    if (Friend) PosadkaPassenger::Grip(Phone,Bones,-1.f);
    else PosadkaBenchHand::Hand(false,Bones,1.f,StrikePoint(V),LocalTime(V),0,0);
    // Большой палец скользит вдоль стекла, освобождая первую и восьмую
    // ячейки. Ось вращения перпендикулярна экрану, пясть неподвижна.
    for (int I=0;I<=int(Friend);++I)
    {
        using namespace PosadkaReunion::Gesture;
        const float Side=I ? -1.f:1.f;
        const auto Root=Get(Bones,I ? 11:7);
        const Vec Bind{Side*.1463f,.7826f,.0413f};
        const auto Thumb=Axes::Read(Get(Bones,23+I));
        const float Angle=Side*.326f,C=std::cos(Angle),S=std::sin(Angle);
        const auto Roll=[&](Vec A)
        {
            const float Y=Phone.Right.Dot(A),Z=Phone.Up.Dot(A);
            return A+Phone.Right*((C-1)*Y-S*Z)+Phone.Up*(S*Y+(C-1)*Z);
        };
        Axes{Roll(Thumb.X),Roll(Thumb.Y),Roll(Thumb.Z)}.Put(Bones,23+I,Bind,Root.Point(Bind));
    }
    Layer.Clock=0.f;
    Layer.EyeYaw=.42f*F.Glance;
    Layer.EyePitch=.39f*F.Pitch;
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
