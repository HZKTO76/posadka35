// №73. Царёв смотрит на полосу вдоль +X, ближайший левый выход ведёт к −Y.
#pragma once
#include "PosadkaApronRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"
#include "PosadkaHandset.h"

namespace PosadkaApron
{
using Site=PosadkaFirst::Point;
enum Prop {Field,Desk,Controls,Phones,Gate,Button,Lamp,Pointer,Level,GuideLamp,Total};
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}

// Личный монитор Царёва. Координаты в см относительно головы hero.rig,
// кость 4. Левый вкладыш не входит в комплект наушников на пульте.
inline PosadkaStory::Handset::Mesh Earpiece()
{
    using namespace PosadkaStory::Handset;
    Mesh M;
    constexpr Finish Pearl{0xb3c4cd,.32f,.27f},Blue{0x1257bf,.22f,.15f};
    // Силикон, литой корпус, анодированный поясок и сменная накладка.
    M.Part({},Axis::Back,0.,0.,6,{{-.49,.21,-55.,Rubber},{-.27,.37,-20.,Rubber},
        {-.10,.39,19.,Rubber},{.17,.31,34.,Rubber}});
    M.Part({},Axis::Back,0.,.14,8,{{.02,.32,-63.,Gasket},{.49,.54,-22.,Cover},
        {1.19,.72,-7.,Cover},{1.32,.73,0.,Gunmetal},{1.36,.735,0.,Edge},
        {1.41,.73,0.,Black},{1.58,.70,19.,Pearl},{1.72,.62,45.,Pearl},{1.81,.51,73.,Pearl}});
    for (int I=-2;I<=2;++I)
        M.Part({0.,0.,.12*I},Axis::Back,.28-.024*I*I,0.,3,{{1.80,.036,0.,Black},{1.84,.029,41.,Gasket}});
    M.Part({0.,0.,-.48},Axis::Back,.095,0.,4,{{1.80,.046,0.,Edge},{1.835,.038,35.,Blue}});
    // Ось звуковода направлена на 18 градусов вперёд от нормали к виску.
    const auto Rotate=[](float* P)
    {
        constexpr float C=.30901699f,S=-.95105652f;
        const float X=P[0];
        P[0]=C*X-S*P[1];
        P[1]=S*X+C*P[1];
    };
    for (auto& V:M.Vertices)
    {
        Rotate(V.Normal);
        Rotate(V.Position);
        V.Position[0]+=4.93f;
        V.Position[1]-=7.90f;
        V.Position[2]+=163.91f;
    }
    return M;
}

inline float Flash(const Take& V)
{
    if (V.Now!=Phase::Call) return 0.f;
    const float D=float(V.T);
    return PosadkaFace::Beat(D,2.712f,2.72f,2.761f,2.83f)
        +.79f*PosadkaFace::Beat(D,2.862f,2.87f,2.911f,2.98f)
        +.93f*PosadkaFace::Beat(D,3.012f,3.02f,3.061f,3.13f);
}
inline double Pitch(const Take& V,int I)
{
    if (I!=Pointer) return 0.;
    const double Dest=V.Side==1 ? -180.:V.Side==2 ? 0.:-90.;
    if (V.Now!=Phase::Turn) return Dest;
    // Мотор возвращает указатель через нижнее положение, без скачка вокруг оси.
    const double From=V.WasWrong && V.Right() ? -180.-Dest:-90.;
    return From+(Dest-From)*PosadkaFace::Ramp(float(V.T),.08f,.98f);
}
inline double Turn(const Take&,int I){return I==Pointer ? 90.:0.;}
inline Site Place(const Take& V,int I)
{
    switch (I)
    {
    case Button:
    {
        const double D=V.Now==Phase::Cut ? PosadkaFace::Beat(float(V.T),.18f,.25f,.46f,.64f):0.;
        return {43.,18.,104.7-D*.87};
    }
    case Lamp:return {51.,18.,103.64};
    case Pointer:return {185.,-83.,149.};
    case Level:return {57.,-3.,103.51};
    case GuideLamp:return {188.,V.Side==1 ? -136.:-30.,149.};
    default:return {};
    }
}
inline bool Visible(const Take& V,int I)
{
    if (I==Lamp) return V.Window();
    if (I==GuideLamp) return V.Side && V.Right() && (V.Now!=Phase::Turn || V.T>=.98);
    if (I==Level) return V.Now==Phase::Signal || (V.Now==Phase::Cut && V.T<.25);
    return I>=0 && I<Total;
}
inline float Dimmer(const Take& V,int I)
{
    if (I==7) return Flash(V);
    if (I==5) return V.Window() ? 1.f:.021f;
    if (I==6) return V.Audible() ? .78f:.11f;
    if (I==4) return V.Now==Phase::Turn || V.Now==Phase::Guide ? 1.f:.46f;
    return 1.f;
}
}
