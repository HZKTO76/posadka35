// One-time grooming of the 8-vertex scalp ribbons in the P35H v2 portrait.
// Bind coordinates are in metres (Y up, Z forward). Never touch brow or
// stubble ribbons in the same section. Keep the original strand normals,
// skin weights, tangent basis, colours and attached root centres.
#pragma once
#include "PosadkaRig.h"

namespace PosadkaScalp
{
inline float Fade(float A,float B,float X)
{
    const float T=std::clamp((X-A)/(B-A),0.f,1.f);
    return T*T*(3.f-2.f*T);
}

inline bool Fit(PosadkaRig::Model& Person)
{
    using PosadkaRig::Vec;
    auto& S=Person.Parts[PosadkaRig::Hair];
    constexpr uint32_t Strands=8121;
    if(S.Rest.size()!=91980 || S.Index.size()!=63922*3) return false;
    // Reject an incompatible export before modifying any vertices. The
    // uniform root width is also a guard against a second application.
    constexpr int32_t Quad[]={0,1,2,1,3,2};
    for(uint32_t I=0;I<Strands;++I)
    {
        const auto* V=S.Rest.data()+8*I;
        const float W=(V[0].P+V[1].P*(-1.f)).Size2();
        if(!(W>1.17e-3f*1.17e-3f && W<1.19e-3f*1.19e-3f)) return false;
        for(uint32_t J=0;J<18;++J)
            if(S.Index[18*I+J]!=int32_t(8*I+2*(J/6))+Quad[J%6]) return false;
    }

    // Work in mm relative to the root. The front locks share a broad
    // sweep, with finer bends by root position and strand-specific taper.
    constexpr float Taper[]={1.f,1.f,.83f,.52f};
    for(uint32_t I=0;I<Strands;++I)
    {
        auto* V=S.Rest.data()+8*I;
        const Vec Root=(V[0].P+V[1].P)*.5f;
        const Vec Reach=((V[6].P+V[7].P)*.5f+Root*(-1.f))*1000.f;
        const float X=Root.X*1000.f,Y=Root.Y*1000.f,Z=Root.Z*1000.f,A=std::abs(X);
        const float Noise=float((I*2654435761u)&65535u)/32767.5f-1.f;
        const float Temple=Fade(54,65,A)*Fade(40,73,Z)*Fade(1694,1668,Y);
        const float Ear=Fade(68,76,A)*Fade(29,45,Z)*Fade(72,58,Z)*Fade(1686,1674,Y);
        const float Trim=std::max(Temple,Ear);
        const float Fringe=Fade(1715,1734,Y)*Fade(92,126,Z)*Fade(61,40,A);
        const float Width=(.91f+.135f*Noise)*(1.f-.72f*Trim);
        float Length=1.f+Trim*(.07f*Noise-.77f);
        Vec Bend{};
        if(Fringe>0.f)
        {
            const float Lock=std::sin(X*.46f+Z*.053f)+.4f*std::cos(X*.81f-Z*.117f);
            const float Sweep=std::sin(X*.117f+.6f)+.5f*std::cos(X*.417f+Z*.055f);
            Length+=Fringe*(.12f*Lock+.07f*Noise);
            Bend={Fringe*(2.f*Sweep+1.5f*Noise),Fringe*(1.7f*Lock-.5f),0};
        }
        // Estimate the local crown normal at the midpoint of the original
        // run. A small outward floor stops the tips folding into the skull
        // at the brow and rear whorl. No surface search in the pose loop.
        const float Crown=Fade(1710,1724,Y)*Fade(1768,1752,Y)*(Fade(84,115,Z)+Fade(47,25,Z));
        Vec Lift{};
        if(Crown>0.f)
        {
            const Vec Mid=Root*1000.f+Reach*.5f;
            const Vec N=Vec{1.55f*(Mid.X+2.f),2.5f*(Mid.Y-1700.f),Mid.Z-62.f}.Unit();
            Lift=N*(Crown*std::max(0.f,3.6f-(Reach*Length+Bend).Dot(N)));
        }
        for(uint32_t J=0;J<4;++J)
        {
            auto& P=V[2*J].P;
            auto& Q=V[2*J+1].P;
            const float T=float(J)/3.f;
            const Vec Mid=(P+Q)*.5f;
            const Vec Half=(Q+P*(-1.f))*(.5f*Width*Taper[J]);
            const Vec Centre=Root+(Mid+Root*(-1.f))*Length+(Bend*T+Lift)*(.001f*T);
            P=Centre+Half*(-1.f);
            Q=Centre+Half;
        }
    }
    return true;
}
}
