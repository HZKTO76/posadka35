#pragma once
#include "PosadkaRig.h"
#include <bit>

namespace PosadkaKasper
{
// Call once after each local Model::Gaze. TargetCm is in actor space (UE).
// Apply the same change of reference to the moving eye as to its rest axis.
inline bool Focus(const PosadkaRig::Model& Rig, float* Bones, PosadkaRig::Vec TargetCm)
{
    using PosadkaRig::Vec;
    const auto& Eyes=Rig.Parts[PosadkaRig::Eyes].Rest;
    if (!Bones || Eyes.empty() || Eyes.size()%2) return false;

    // Also reject NaNs and infinities when compiled with fast floating point.
    auto FiniteFloat=[](float V) { return (std::bit_cast<uint32_t>(V)&0x7f800000u)!=0x7f800000u; };
    if (!FiniteFloat(TargetCm.X) || !FiniteFloat(TargetCm.Y) || !FiniteFloat(TargetCm.Z)) return false;
    const Vec Target{-TargetCm.Y*.01f,TargetCm.Z*.01f,TargetCm.X*.01f};
    constexpr float MinRange=.35f; // metres from either globe centre
    constexpr float MinCosine=.990268069f; // cos(8 degrees)
    PosadkaRig::Transform Result[2];
    for (int I=0;I<2;++I)
    {
        // KasperEyes.build emits two equal surfaces, each starting at its pole.
        const auto& Pole=Eyes[I*(Eyes.size()/2)];
        if (Pole.Joint[0]!=25+I || Pole.Weight[0]!=255) return false;
        const Vec Centre=Rig.Centers[I];
        const Vec Axis=Pole.P+Centre*(-1.f);
        const Vec Aim=Target+Centre*(-1.f);
        const float Radius2=Axis.Size2(),Range2=Aim.Size2();
        if (!FiniteFloat(Radius2) || !(Radius2>.008f*.008f && Radius2<.025f*.025f) ||
            !FiniteFloat(Range2) || Range2<MinRange*MinRange) return false;
        const Vec From=Axis.Unit(),To=Aim.Unit();
        const float Cosine=From.Dot(To);
        if (Cosine<MinCosine) return false;

        // Shortest arc, R = I + [K] + [K]^2/(1+cos). No roll or singularity
        // at zero correction. Rotate the three columns of the live Gaze matrix.
        auto Cross=[](Vec A,Vec B) -> Vec
        {
            return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
        };
        const Vec K=Cross(From,To);
        const float Factor=1.f/(1.f+Cosine);
        const float* Live=Bones+(25+I)*12;
        auto& Eye=Result[I];
        for (int J=0;J<3;++J)
        {
            const Vec V{Live[J],Live[J+4],Live[J+8]};
            const Vec Delta=Cross(K,V);
            const Vec Column=V+Delta+Cross(K,Delta)*Factor;
            Eye.M[J]=Column.X;
            Eye.M[J+4]=Column.Y;
            Eye.M[J+8]=Column.Z;
        }
        const Vec Offset=Centre+Eye.Rotate(Centre)*(-1.f);
        Eye.M[3]=Offset.X;
        Eye.M[7]=Offset.Y;
        Eye.M[11]=Offset.Z;
    }
    // Commit only after both sight lines pass, never leaving a one-eye fix.
    for (int I=0;I<2;++I)
        std::memcpy(Bones+(25+I)*12,Result[I].M,sizeof(Result[I].M));
    return true;
}
}
