// №58. Говорит только реальный водитель, на остальные реплики он реагирует.
#pragma once
#include "PosadkaEscape.h"
#include "PosadkaExpression.h"
namespace PosadkaEscape
{
inline PosadkaFace::Cue Expression(const Run& V,bool Utug)
{
    PosadkaFace::Cue F;
    if (!V.Speaking()) return F;
    const float T=float(V.Time);
    const auto E=V.Playing;
    const bool Caller=Say(E).Role==(Utug ? Voice::Utug:Voice::Tsarev);
    const bool Alarm=E==Event::Seen || E==Event::Found || E==Event::Slow;
    const bool Relief=E==Event::Clear || E==Event::Arrive;
    const float W=PosadkaFace::Beat(T,.04f,.35f,1.46f,2.36f);
    F.Tension=(Alarm ? .64f:Relief ? .05f:.3f)*W;
    F.Brow=(Alarm ? -.59f:E==Event::Keys ? -.35f:Caller ? .17f:.31f)*W;
    F.Squint=(Alarm ? .23f:.09f)*W;
    // Сначала глаза уходят в зеркало и брови поднимаются от неожиданности.
    // В прямом контакте взгляд сразу собран, без этого движения.
    if (E==Event::Found)
    {
        const float Surprise=PosadkaFace::Beat(T,.08f,.29f,.41f,.76f);
        F.Brow+=1.18f*Surprise;
        F.Squint-=.20f*Surprise*W;
        F.Tension-=.18f*Surprise*W;
    }
    if (Relief) F.Smile=(E==Event::Arrive ? .37f:.16f)*PosadkaFace::Beat(T,.72f,1.37f,1.74f,2.36f);
    if (E==Event::Switch || E==Event::Lost || E==Event::Found || E==Event::Keys)
        F.Glance=(E==Event::Keys ? .24f:-.19f)*PosadkaFace::Beat(T,.11f,.28f,.47f,.94f);
    if (Caller) PosadkaFace::Say(F,Line(E),T,DurationMs*.001f);
    return F;
}
}
