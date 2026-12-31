// №61. На реплики Утюга водитель отвечает глазами. Говорит за себя.
#pragma once
#include "PosadkaCylinderRun.h"
#include "PosadkaExpression.h"
namespace PosadkaCylinder
{
inline PosadkaFace::Cue Expression(const Run& V)
{
    PosadkaFace::Cue F;
    if (!(V.Left>0.) || !*Say(V.Playing)) return F;
    const float End=DurationMs*.001f,T=std::clamp(End-float(V.Left),0.f,End);
    const auto E=V.Playing;
    const float Weight=PosadkaFace::Beat(T,.07f,.45f,1.93f,End-.1f);
    const bool Trouble=E==Event::Bad || E==Event::Vintage || E==Event::Rent;
    F.Brow=(Trouble ? -.26f:.16f)*Weight;
    F.Tension=(Trouble ? .42f:.12f)*Weight;
    F.Squint=(Trouble ? .18f:.05f)*Weight;
    if (E==Event::Intro || E==Event::Whole || E==Event::Clip || V.Blooper)
        F.Smile=(V.Blooper ? .12f:.31f)*PosadkaFace::Beat(T,.69f,1.3f,1.56f,2.5f);
    if (V.Desk) F.Glance=.22f*PosadkaFace::Beat(T,.14f,.34f,.74f,1.16f);
    if (Part(E).Role==Voice::Tsarev) PosadkaFace::Say(F,Say(E),T,End);
    return F;
}
}
