#pragma once
#include "PosadkaLineRun.h"
#include "PosadkaExpression.h"
namespace PosadkaLine
{
inline PosadkaFace::Cue Expression(const Run& V,const Order& O,const Reading& B,bool Utug)
{
    PosadkaFace::Cue F;
    if (!V.Speaking()) return F;
    const auto W=Cue(V.Playing,V.Slot(),B,O.Pick);
    const bool Caller=W.Actor==(Utug ? Voice::Utug:Voice::Tsarev);
    const bool Phone=V.Playing==Beat::Call,Startled=Phone && V.Slot()==2;
    const float T=float(V.Time-SlotSeconds*V.Slot());
    const float A=PosadkaFace::Beat(T,0.f,.34f,2.04f,2.93f);
    F.Squint=(Startled ? .26f:.12f)*A;
    F.Tension=(Startled ? .77f:V.Playing==Beat::Lost ? .12f:.38f)*A;
    F.Brow=(Startled ? -.61f:Caller ? -.12f:.19f)*A;
    F.Downturn=(Utug && Startled ? .39f:.07f)*A;
    const float Look=PosadkaFace::Beat(T,.45f,.87f,1.32f,2.41f);
    F.Glance=Phone ? (Startled || V.Slot()==3 ? .74f:.23f)*Look:-.17f*Look;
    F.Pitch=Phone && !Caller ? -.09f*Look:0.f;
    if (Caller) PosadkaFace::Say(F,W.Text,T-.06f,2.84f);
    return F;
}
}
