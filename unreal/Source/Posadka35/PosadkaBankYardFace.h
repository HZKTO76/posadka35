// Пилот остаётся за рулём. На чужой голос реагирует, губами говорит только за себя.
#pragma once
#include "PosadkaBankYard.h"
#include "PosadkaExpression.h"

namespace PosadkaBankYard
{
inline PosadkaFace::Cue Expression(const Run& V)
{
    PosadkaFace::Cue F;
    if (!V.Speaking()) return F;
    const auto E=V.Playing;
    const float T=float(V.Time);
    const float W=PosadkaFace::Beat(T,.07f,.36f,1.52f,2.37f);
    const bool Alert=E==Event::Call || E==Event::Slow || E==Event::TooLow;
    F.Brow=(Alert ? .63f:E==Event::MissingKit ? -.52f:.14f)*W;
    F.Tension=(Alert ? .68f:E==Event::MissingKit ? .48f:.17f)*W;
    F.Squint=(Alert ? .18f:.06f)*W;
    if (E==Event::Live || E==Event::Pass) F.Smile=.34f*W;
    if (E==Event::Start || E==Event::MissingKit || E==Event::Arrive)
        F.Glance=.23f*PosadkaFace::Beat(T,.12f,.37f,.6f,1.16f);
    if (Say(E).Role==Voice::Utug) PosadkaFace::Say(F,Line(E),T,.001f*DurationMs);
    return F;
}
}
