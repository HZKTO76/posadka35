#pragma once
#include "PosadkaReunionPose.h"

namespace PosadkaBridgeWrist
{
// Выпрямляем кисть вдоль предплечья с сохранением сгиба фаланг.
// Ось поворота проходит через запястье, локоть и длина руки не меняются.
inline void GuideWrist(float* B,float Side,float Weight)
{
    using namespace PosadkaReunion::Gesture;
    if (Weight<=0.f) return;
    const int H=Side>0.f ? 7:11;
    const auto Hand=Get(B,H);
    const auto Pivot=Hand.Point({Side*.1803f,.838f,-.005f});
    const auto From=Hand.Rotate({0,-1,0}),To=Get(B,H-1).Rotate({0,-1,0});
    const auto Axis=Cross(From,To);
    const float Len=std::sqrt(Axis.Size2());
    if (Len<1.e-5f) return;
    const auto N=Axis*(1.f/Len);
    const float Angle=Weight*std::atan2(Len,From.Dot(To));
    const float S=std::sin(Angle),C=std::cos(Angle);
    const auto Rotate=[&](Vec A){return A*C+Cross(N,A)*S+N*((1.f-C)*N.Dot(A));};
    for (int I:{H,H+1,Side>0.f ? 21:22,Side>0.f ? 23:24})
    {
        const auto M=Get(B,I);
        const auto A=Axes::Read(M);
        Axes{Rotate(A.X),Rotate(A.Y),Rotate(A.Z)}.Put(B,I,{},Pivot+Rotate(M.Point({})+Pivot*(-1)));
    }
}
}
