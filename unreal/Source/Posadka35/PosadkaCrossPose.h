// №93. Последняя пауза у башни или на мосту. Утюг слева, Царёв с диском справа.
#pragma once
#include "PosadkaDiscPose.h"

namespace PosadkaCross
{
inline PosadkaFirst::Mark Where(const PosadkaSummit::Take& V,bool Friend)
{
    return PosadkaDisc::Where(V,Friend);
}

namespace Acting
{
using PosadkaSummit::Take;
using PosadkaSummit::Phase;
using PosadkaFace::Beat;
using PosadkaFace::Ramp;

// Ключ с конца захвата. Диск и обе кисти используют одну и ту же
// траекторию дыхания и те же опорные точки, что в кабинете.
inline Take Held(const Take& V)
{
    Take Key;
    Key.Now=Phase::Grab;
    Key.T=6.;
    Key.Clock=V.Clock;
    return Key;
}

struct Motion
{
    float Other=0.f,Side=0.f,Down=0.f,Nod=0.f,Patrol=0.f;
    float Alarm=0.f,Reassure=0.f,Brace=0.f,Sink=0.f;
    float Hand=0.f,Show=0.f,Point=0.f;
    bool Both=false;
};

inline Motion Direction(const Take& V,bool Friend,float Lead=0.f)
{
    Motion M;
    const float T=(V.Now==Phase::LastFrame ? 6.f:float(V.T))+Lead;
    const bool Answer=V.Now==Phase::Answer || V.Now==Phase::LastFrame;
    const bool First=V.Split && Answer ? !Friend:Friend;
    const float L=T-(First ? 0.f:.21f);
    // Витя стоит прямо, на мосту патруль левее оси примерно на 22°.
    M.Patrol=V.DealMade ? 0.f:(Friend ? -.33f:-.217f);
    if (V.Now==Phase::Arrival)
    {
        M.Alarm=Beat(L,.06f,.42f,1.33f,2.51f);
        M.Side=(Friend ? -.37f:.35f)*Beat(L,.11f,.67f,.93f,1.61f);
        M.Down=Beat(L,2.09f,2.84f,3.35f,4.21f);
        M.Other=Beat(L,4.03f,5.02f,6.94f,8.46f);
        M.Reassure=V.Split ? 0.f:Beat(L,5.04f,5.65f,6.85f,7.94f);
        M.Nod=Beat(L,6.11f,6.44f,6.51f,6.95f);
        M.Hand=Beat(T,2.97f,4.29f,5.35f,6.84f);
        M.Show=V.Protocol ? .69f:.21f;
        return M;
    }

    // Подтверждать или передумать можно на любом кадре. Спокойный
    // обмен взглядами продолжается сквозь оба меню, включая повторы.
    const float Wait=Answer ? 1.f-Ramp(T,.06f,1.08f):1.f;
    const float W=float(std::fmod(std::max(0.,V.Clock-V.ArrivalAt-9.+Lead),6.))-(Friend ? 0.f:.29f);
    M.Other=Wait*Beat(W,.32f,1.38f,2.73f,3.94f);
    M.Down=Wait*Beat(W,4.01f,4.58f,4.85f,5.53f)*.43f;
    if (!V.Split)
    {
        M.Reassure=Wait*Beat(W,1.13f,1.61f,2.69f,3.56f);
        M.Nod=Wait*Beat(W,1.78f,2.05f,2.12f,2.49f)*.65f;
    }
    if (!Answer) return M;

    const float Commit=Ramp(L,2.78f,4.09f);
    M.Other+=(1.f-Wait)*Beat(L,.05f,1.07f,2.45f,3.84f);
    M.Nod+=Beat(L,1.53f,1.86f,1.93f,2.37f);
    if (V.Split)
    {
        // Собственные пути. Прикрывая отход, Царёв остаётся лицом к кордону.
        const bool Cover=V.Pick==2;
        const bool Apart=V.Pick==3;
        if (Cover)
        {
            M.Brace=Friend ? .3f*Commit:Commit;
            if (Friend)
            {
                M.Other=std::max(M.Other,Beat(L,2.44f,2.9f,4.24f,5.82f));
                M.Alarm=Beat(L,2.58f,3.07f,4.14f,5.78f);
                M.Hand=Beat(T,2.72f,4.f,4.47f,5.83f);
                M.Show=.57f;
            }
        }
        else if (Apart)
        {
            M.Side=(Friend ? .73f:-.78f)*Commit;
            M.Hand=Beat(T,2.8f,4.18f,4.45f,5.97f);
            M.Point=1.f;
        }
        else if (Friend) M.Sink=Commit;
        else M.Side=.72f*Commit;
    }
    else if (V.DealMade)
    {
        const bool GiveUp=V.Pick==1,Stay=V.Pick==2;
        M.Reassure=Beat(L,1.11f,1.67f,2.51f,3.43f);
        M.Sink=GiveUp ? .43f*Commit:Friend && Stay ? Commit:0.f;
        M.Both=GiveUp;
        M.Brace=GiveUp || (Friend && Stay) ? 0.f:Commit;
        M.Hand=GiveUp ? Ramp(T,2.93f,4.51f):Beat(T,1.07f,2.41f,2.83f,4.29f);
        M.Show=GiveUp ? 1.f:Stay ? .34f:.71f;
    }
    else
    {
        const bool Swim=V.Pick==2;
        M.Brace=Commit*(Swim ? .54f:1.f);
        M.Side=Swim ? (Friend ? .61f:1.08f)*Commit:0.f;
        M.Down+=Swim ? .67f*Commit:0.f;
        M.Hand=Beat(T,2.63f,3.94f,4.62f,5.95f);
        M.Point=Swim ? -.66f:0.f;
    }
    return M;
}
inline float Turn(const Motion& M,bool Friend)
{
    const float Front=1.f-std::clamp(M.Other+M.Down+std::abs(M.Side),0.f,1.f);
    return -.03f+M.Patrol*Front+M.Other*(Friend ? 1.05f:-1.07f)+M.Side+(Friend ? .77f:-.08f)*M.Down;
}
inline float Dip(const Motion& M,bool Friend)
{
    return .048f+.083f*M.Alarm-.147f*M.Nod-.25f*M.Sink-(Friend ? .25f:.57f)*M.Down;
}
inline PosadkaFace::Cue Expression(const Take& V,bool Friend,const Motion& M)
{
    PosadkaFace::Cue F;
    F.Glance=Turn(M,Friend);
    F.Pitch=Dip(M,Friend);
    F.Brow=-.22f+.58f*M.Alarm+.34f*M.Reassure-.22f*M.Brace+.17f*M.Sink;
    F.Squint=.14f-.07f*M.Alarm+.16f*M.Brace+.12f*M.Down;
    F.Downturn=(Friend ? .76f:.21f)+.18f*M.Sink-.11f*M.Reassure;
    F.Tension=(V.Split ? .62f:.49f)+.22f*M.Alarm+.18f*M.Brace-.23f*M.Reassure;
    F.Smile=(Friend ? .025f:.065f)*M.Reassure;
    // В паузе перед подтверждением Утюг на секунду сжимает губы.
    if (Friend && V.Now==Phase::Confirm) F.Tension+=.123f*Beat(float(V.T),.18f,.82f,1.39f,2.62f);
    const auto& Line=V.Speak();
    if (Line.Actor==int(Friend))
    {
        PosadkaFace::Say(F,Line.Text,float(std::fmod(V.T,3.)),PosadkaSummit::LimitMs*.001f);
        F.Jaw*=.66f;
        F.Round*=.67f;
    }
    return F;
}
}

inline PosadkaFirst::Point DiskPlace(const PosadkaSummit::Take& V)
{
    return PosadkaDisc::DiskPlace(Acting::Held(V));
}

inline PosadkaFace::Cue Face(const PosadkaSummit::Take& V,bool Friend)
{
    return Acting::Expression(V,Friend,Acting::Direction(V,Friend));
}

inline float Pose(const PosadkaSummit::Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (!Bones) return 0.f;
    const auto M=Acting::Direction(V,Friend);
    const float Clock=float(std::fmod(V.Clock,2512.));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,Friend,false);
    auto& P=Layer.Posture;
    const float Yaw=Acting::Turn(M,Friend);
    P.Focus=1.f;
    P.Turn=(Friend ? .94f:1.01f)*Yaw;
    P.Pitch=Acting::Dip(M,Friend);
    P.Shoulders=Friend ? .18f*Yaw:.11f*Yaw-.11f;
    P.Lean+=(Friend ? .034f:-.026f)*M.Alarm;
    Gait.Sample(Clock,0.f,0.f,0.f,0.f,0.f,2.f,Bones,&P);
    const float Talk=V.Speak().Actor==int(Friend) ?
        PosadkaFace::Beat(float(std::fmod(V.T,3.)),.07f,.66f,1.39f,2.64f):0.f;
    PosadkaFirst::Bow(Bones,.037f+.024f*Talk+.071f*M.Brace+.108f*M.Sink-.034f*M.Alarm);
    PosadkaFooting::Align(Rig,Bones,0.f,0.f,0.f);
    if (!Friend) PosadkaDisc::Motion::Carry(Acting::Held(V),Bones);
    else
    {
        // Правая ладонь обращена к Царёву. Левая указывает
        // другой путь, а при сдаче поднимается вслед за правой.
        const float Side=M.Point>0.f ? 1.f:-1.f;
        const float Out=std::abs(M.Point);
        const auto Lift=[&](float Sign,float Weight)
        {
            PosadkaDisc::Motion::Gesture(Bones,Sign,
                {Sign*(.235f+.068f*Out),1.206f+.192f*M.Show-.051f*Out,.281f+.071f*Out},
                {Sign*(.15f+.31f*Out),.23f+.58f*M.Show-.34f*Out,.87f-.28f*M.Show},
                {Sign*.55f,.38f,-.74f},Weight,-.45f);
        };
        Lift(Side,M.Hand);
        if (M.Both) Lift(-Side,PosadkaFace::Ramp(M.Hand,.11f,1.f));
    }

    // Саккада опережает шею. В конце поворота глаза вновь ближе
    // к центру, кивку сопутствует встречный ход зрачков.
    const auto Next=Acting::Direction(V,Friend,.158f);
    Layer.Clock=0.f;
    Layer.EyeYaw=std::clamp(.26f*Yaw+Acting::Turn(Next,Friend)-Yaw,-.31f,.31f);
    Layer.EyePitch=std::clamp(.38f*P.Pitch+.13f*M.Nod+
        Acting::Dip(Next,Friend)-P.Pitch,-.218f,.15f);
    Layer.Gaze(Rig,Bones,2.f);
    return Layer.Closed;
}
}
