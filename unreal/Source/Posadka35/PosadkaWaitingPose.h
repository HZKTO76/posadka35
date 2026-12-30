// Досуг пешего напарника. Система P35G в метрах, вверх по Y.
#pragma once
#include "PosadkaReunionPose.h"

namespace PosadkaWaiting
{
namespace Gesture=PosadkaReunion::Gesture;

inline float Amount(int Beat,float Seconds,float Blend)
{
    if ((Beat!=4 && Beat!=5) || !(Seconds>0 && Seconds<6) || !std::isfinite(Blend)) return 0;
    return std::clamp(Blend,0.f,1.f);
}

inline float Pulse(float T,bool Utug)
{
    // Четыре доли и короткая сбивка перед последней.
    const float U=T*(Utug ? 1.055f:1.f);
    return Gesture::Window(U,1.03f,1.22f,1.26f,1.48f)+
           Gesture::Window(U,1.58f,1.77f,1.81f,2.05f)+
           Gesture::Window(U,2.13f,2.32f,2.36f,2.50f)+
           Gesture::Window(U,2.50f,2.66f,2.69f,2.83f)+
           Gesture::Window(U,2.92f,3.12f,3.16f,3.45f);
}

inline void Perform(int Beat,bool NewLead,bool Utug,float Seconds,float Blend,PosadkaDuoPose::Layer& Layer)
{
    using Gesture::Window;
    const float W=Amount(Beat,Seconds,Blend);
    if (W<=0) return;
    const float T=Seconds-(NewLead ? 0.f:3.f);
    const float Head=W*(NewLead ? Window(T,.06f,.86f,3.48f,4.74f):Window(T,.12f,.76f,1.72f,2.78f));
    const float Look=W*(NewLead ? Window(T,.015f,.41f,3.2f,4.10f):Window(T,.075f,.38f,1.66f,2.41f));
    const float Nod=Beat==4 ? Pulse(T-.055f,Utug):0.f;
    const float Shake=Window(T,2.6f,2.98f,3.0f,3.43f)-Window(T,3.06f,3.45f,3.48f,3.87f);
    const float Turn=NewLead ? (Beat==5 ? -.08f+.17f*Shake:.03f):.13f;
    const float Pitch=NewLead ? (Beat==5 ? -.39f+.12f*Shake:-.28f-.062f*Nod):
        -.065f-.091f*Window(T,.47f,.91f,.96f,1.41f);
    auto& P=Layer.Posture;
    P.Focus+=(1.f-P.Focus)*Head;
    P.Shoulders+=((Utug ? -.090f:-.061f)-P.Shoulders)*Head;
    P.Lean+=(NewLead && Beat==5 ? .041f : .012f)*Head;
    P.Turn+=(Turn-P.Turn)*Head;
    P.Pitch+=(Pitch-P.Pitch)*Head;
    Layer.EyeYaw+=(Turn*.49f-Layer.EyeYaw)*Look;
    Layer.EyePitch+=(Pitch*.42f-Layer.EyePitch)*Look;
    if (Beat==5 && NewLead)
        Layer.Closed+=(1.f-Layer.Closed)*W*Window(T,2.66f,2.76f,2.90f,3.04f);
}

inline void Hands(int Beat,bool NewLead,bool Utug,float Seconds,float Blend,float* Bones)
{
    using namespace Gesture;
    const float W=Amount(Beat,Seconds,Blend);
    if (!Bones || W<=0) return;
    const float T=Seconds-(NewLead ? 0.f:3.f);
    if (!NewLead)
    {
        const float Reply=W*Window(T,.13f,.96f,1.50f,2.73f);
        if (Reply<=0) return;
        const float Echo=Window(T,1.f,1.17f,1.22f,1.48f);
        Reach(Bones,-1,{-.243f,1.072f+(Beat==4 ? -.042f:.043f)*Echo,.335f},{-.14f,.34f,.93f},{.36f,.94f,0},Reply,-.27f);
    }
    else if (Beat==4)
    {
        // Правая кисть опережает левую при входе и уходит последней.
        // Сохраняем порядок и при прерывании жеста внешним Blend.
        const float Pad=W*W*Window(T,.17f,1.f,3.47f,4.42f);
        const float Tap=W*(2.f-W)*Window(T,.05f,.87f,3.63f,4.66f);
        const float Hit=Pulse(T,Utug);
        if (Pad>0) Reach(Bones,1,{.087f,1.10f,.334f},{-.84f,.26f,.56f},{0,-1,-.06f},Pad,.7f,true);
        if (Tap>0) Reach(Bones,-1,{-.125f,1.303f-.0415f*Hit,.311f},{.76f,.05f-.35f*Hit,.61f},{0,-1,0},Tap,1.05f);
    }
    else
    {
        // Поднять кисть сбоку, затем провести от виска к затылку. Прямой
        // поворот из покоя через 180° мог бы переломить запястье при отмене.
        const float Lift=W*Window(T,.03f,1.02f,2.89f,3.98f);
        if (Lift<=0) return;
        Reach(Bones,-1,{-.276f,1.465f,.339f},{.28f,.92f,.22f},{.91f,-.4f,0},Lift,1.1f,true);
        const float Brush=Ramp((W-.42f)/.58f)*Window(T,.86f,1.45f,2.27f,2.94f);
        if (Brush<=0) return;
        // Траектория задана в координатах головы, а IK работает от груди.
        // Высота различается из-за двух стрижек P35H.
        const auto Chest=Get(Bones,2),Head=Get(Bones,4);
        const auto Relative=[&](Vec V)
        {
            return Vec{V.Dot(Chest.Rotate({1,0,0})),V.Dot(Chest.Rotate({0,1,0})),V.Dot(Chest.Rotate({0,0,1}))};
        };
        const float Slide=Ramp((T-1.34f)/.98f);
        const float Away=.1f*(1.f-Brush);
        const Vec Target=Head.Point({-.164f-Away,Utug ? 1.736f:1.750f,.167f-.103f*Slide});
        Reach(Bones,-1,Relative(Target+Chest.Point({})*(-1)),Relative(Head.Rotate({.87f,.35f,-.42f})),
              Relative(Head.Rotate({.615f,-.788f,0})),Brush,1.32f,true);
    }
}
}
