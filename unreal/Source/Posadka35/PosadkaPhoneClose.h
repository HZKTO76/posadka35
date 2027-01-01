// Показ улики на площади. В сантиметрах кузова. Посадка, костюм и
// источники света остаются от той же сцены. Только руки, взгляд и камера.
#pragma once
#include "PosadkaPassenger.h"
#include "PosadkaStoryLens.h"
#include "PosadkaStory.h"
#include "PosadkaDuoPose.h"

namespace PosadkaPassenger
{
inline PosadkaStory::View CloseLens()
{
    return {38.,29.2,108.7,11.,36.45,106.2,74.};
}

inline float Ease(float A,float B,float Value)
{
    const float T=std::clamp((Value-A)/(B-A),0.f,1.f);
    return T*T*(3.f-2.f*T);
}

inline Frame ShowPrint(bool Utug,float Time)
{
    const float Pulse=std::sin(Time*(Utug ? 2.4f:2.1f));
    // Отсчёт от склейки на площади. Пока напарник всматривается в экран,
    // он слегка прижимает крышку, затем ослабляет хват в обратном порядке.
    const float Delay=Utug ? .045f:0.f;
    const float T=Time-Delay;
    const float Middle=.0405f*Ease(.08f,.63f,T)*Ease(1.78f,1.16f,T);
    const float Ring=.0495f*Ease(.16f,.74f,T)*Ease(1.65f,1.08f,T);
    Frame F{11.f,39.5f,106.5f+.12f*Pulse,0.f,-17.f,0.f,-4.5f+Pulse*.5f,-8.5f,0.f,true,Middle,Ring};
    F.Utug=Utug;
    return F;
}

inline constexpr double InsertEnd=1.9;
inline bool PresentPhoto(const PosadkaStory::Campaign& C)
{
    return C.Place==PosadkaStory::Stop::Square && C.Mode==PosadkaStory::Phase::Scene &&
           C.Caught && C.Lead==C.StationDriver;
}

inline bool PhoneInsert(const PosadkaStory::Campaign& C)
{
    // Та же граница для камеры, речи и позы при накоплении 1/60 и 1/120.
    return PresentPhoto(C) && C.Time<InsertEnd-1.e-9;
}

inline void Focus(const Frame& F,PosadkaDuoPose::Layer& Layer)
{
    if (F.Close)
    {
        // На перебивке взгляд не уходит вслед за случайным движением глаз.
        Layer.Clock=0;
        Layer.EyeYaw=-.075f;
        Layer.EyePitch=-.045f;
        Layer.Closed=.03f;
        return;
    }
    Layer.EyePitch=-.075f*(1.f-F.Glance);
    Layer.EyeYaw=-.025f-.15f*F.Glance;
}

// Сведённые брови и лёгкий прищур поверх корпуса. Отступы от реальных
// центров глаз обеих голов, без смещения ресниц или самих век.
inline void Brow(const PosadkaRig::Model& Avatar,const PosadkaRig::Vertex& V,Vec& P)
{
    const auto Eye=Avatar.Centers[V.P.X>0.f ? 0:1];
    const float H=(V.P.Y-Eye.Y)*100.f;
    if (H<.9f || H>4.8f || V.P.Z<Eye.Z-.024f) return;
    const float Across=std::abs(V.P.X)*100.f;
    const float W=Ease(.9f,1.85f,H)*Ease(4.8f,2.5f,H)*Ease(5.6f,3.6f,Across)*
                  Ease(-.024f,-.004f,V.P.Z-Eye.Z);
    P.Z+=W*(.12f*Ease(1.8f,3.6f,Across)-.22f*Ease(3.6f,1.f,Across));
    P.Y+=W*.09f*std::clamp(V.P.X*100.f,-1.f,1.f);
}

// Дополнительный сгиб пальцев, у которых в P35G общие фаланги.
// Координаты в пространстве телефона. Веса меняются от пясти к ногтям.
inline void Fingers(const Mount& M,const PosadkaRig::Vertex& V,Vec& P,
                    Vec* Normal=nullptr,Vec* Tangent=nullptr)
{
    const float Reach=83.8f-V.P.Y*100.f;
    if (Reach<8.f || Reach>22.f || std::abs(std::abs(V.P.X)-.18f)>.085f) return;
    int Joint=0;
    for (int J=1;J<4;++J) if (V.Weight[J]>V.Weight[Joint]) Joint=J;
    const int I=V.Joint[Joint];
    if (I!=7 && I!=8 && I!=11 && I!=12 && I!=21 && I!=22) return;
    const bool Left=V.P.X>0.f;
    const Vec Offset=Vec{-P.Y,P.Z,P.X}+M.Centre*(-100.f);
    const float X=Offset.Dot(M.Forward),Y=Offset.Dot(M.Right),Z=Offset.Dot(M.Up);
    const float W=Ease(9.f,17.f,Reach);
    const float Across=V.P.Z*100.f+.5f;
    // В исходном расправленном веере безымянный расходится с мизинцем
    // к ногтю. Поправка по длине не даёт тянуть один палец за другим.
    const float Fan=Across+.24f*(Reach-13.f);
    const float Index=Ease(2.2f,4.15f,Across);
    const float Ring=Ease(.45f,-.35f,Fan);
    const float Little=Ease(-2.05f,-3.6f,Fan);
    const float Curl=Ease(10.f,15.f,Reach)*Little;
    const float Dy=Left ? -.9f+.7f*Index-1.75f*Ring : .45f+.1f*Index-1.55f*Ring;
    const float Dz=Left ? .45f+1.8f*Index+.83f*Ring : 1.05f-1.55f*Index+.6f*Ring;
    const float VY=Y+W*Dy+Curl*(Left ? .55f:-1.3f);
    const float VZ=Z+W*Dz+Curl*(Left ? -.4f:1.05f);
    const float Pad=Ease(8.6f,7.4f,std::abs(VY))*Ease(4.9f,3.65f,std::abs(VZ));
    const float Bent=X-(Left ? W*(1.4f*Ring+Index*.5f):.19f*W);
    const float VX=Bent+std::max(0.f,.485f-Bent)*Pad;
    const auto Shaped=M.Point(VX,VY,VZ).UE(100);
    float Angle=0.f,ArmX=VX-.5f,ArmY=VY-7.9f;
    if (M.Hold<1.f)
    {
        P=P+(Shaped+P*(-1.f))*M.Hold;
        if (!Left) return;
        // Указательный при смене хвата приподнимается над объективом.
        // Средний и большой продолжают придерживать корпус.
        const float Lift=4.f*M.Hold*(1.f-M.Hold);
        Angle=.36f*Lift*Ease(10.f,14.f,Reach)*Ease(1.1f,2.2f,Across);
        ArmX=X+(VX-X)*M.Hold-.5f;
        ArmY=Y+(VY-Y)*M.Hold+10.6f;
    }
    else
    {
        P=Shaped;
        if (Left || Reach<=12.f || (M.Middle==0.f && M.Ring==0.f)) return;
        // Две подушечки правой руки. Отделяем их до скиннинга, чтобы пальцы
        // не переключались во время дыхания. Ось вдоль кромки корпуса.
        const float D=73.f-100.f*V.P.Y;
        const float Z0=100.f*V.P.Z;
        if (Z0>2.45f+.12f*D || Z0<=-2.425f-.27f*D) return;
        Angle=(Z0>.25f-.16f*D ? M.Middle:M.Ring)*Ease(12.f,15.f,Reach);
    }
    if (Angle<=0.f) return;
    const float S=std::sin(Angle),C=std::cos(Angle)-1.f;
    const Vec F=M.Forward.UE(),R=M.Right.UE();
    const auto OffsetBy=[&](float A,float B)
    {
        return F*(C*A+S*B)+R*(C*B-S*A);
    };
    P=P+OffsetBy(ArmX,ArmY);
    if (Normal) *Normal=*Normal+OffsetBy(Normal->Dot(F),Normal->Dot(R));
    if (Tangent) *Tangent=*Tangent+OffsetBy(Tangent->Dot(F),Tangent->Dot(R));
}
}
