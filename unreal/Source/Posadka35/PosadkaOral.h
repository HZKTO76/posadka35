// Mouth space of the two original P35H portraits, millimetres in bind axes.
#pragma once
#include "PosadkaPortrait.h"
#include "PosadkaUtugTongue.h"

namespace PosadkaOral
{
using PosadkaRig::Vec;
using PosadkaRig::Section;
using PosadkaPortrait::Ramp;
using PosadkaPortrait::Cross;
#include "PosadkaJaw.inl"

inline float Weight(bool Witness,size_t I)
{
    return I<Tsarev.size() ? (Witness ? Utug[I]:Tsarev[I])*.04f:0.f;
}

// Separate Tsarev's rolled-in rims along the actor's own jaw target.
// Smooth the two already folded corners along the surface, never through
// the opposing lip. Weld only exact UV duplicates for this operation.
inline void Seal(Section& Face)
{
    struct Node
    {
        Vec Sum{};
        float Corner=0;
        int Count=0;
        size_t Root=0;
    };
    auto& V=Face.Rest;
    std::vector<Node> Nodes(V.size());
    std::vector<size_t> Local;
    for (size_t I=0;I<V.size();++I)
    {
        Nodes[I].Root=I;
        const Vec P=V[I].P*1000;
        const float X=std::abs(P.X),H=std::abs(P.Y-1594);
        if (X>=46 || H>=22 || P.Z<=115) continue;
        const float Neck=Ramp(22,10,H)*Ramp(115,135,P.Z)*Ramp(46,32,X);
        const float Lift=Neck*(.22f+.46f*Ramp(4,25,X))*(4.25f-Weight(false,I));
        V[I].P=V[I].P+Vec{0,1,.77f}*(.001f*Lift);
        Nodes[I].Corner=.45f*Ramp(8,4,H)*Ramp(137,142,P.Z)*Ramp(34,27,X)*Ramp(12,23,X);
        Local.push_back(I);
    }
    const auto Less=[&](size_t A,size_t B)
    {
        const auto P=V[A].P,Q=V[B].P;
        if (P.X!=Q.X) return P.X<Q.X;
        if (P.Y!=Q.Y) return P.Y<Q.Y;
        return P.Z<Q.Z;
    };
    std::sort(Local.begin(),Local.end(),Less);
    for (size_t J=1;J<Local.size();++J)
        if (!Less(Local[J-1],Local[J])) Nodes[Local[J]].Root=Nodes[Local[J-1]].Root;

    for (int Pass=0;Pass<4;++Pass)
    {
        for (auto I:Local)
        {
            Nodes[I].Sum={};
            Nodes[I].Count=0;
        }
        for (size_t J=0;J<Face.Index.size();J+=3)
            for (int K=0;K<3;++K)
            {
                const auto A=Face.Index[J+K];
                if (!Nodes[A].Corner) continue;
                auto& D=Nodes[Nodes[A].Root];
                D.Sum=D.Sum+V[Face.Index[J+(K+1)%3]].P+V[Face.Index[J+(K+2)%3]].P;
                D.Count+=2;
            }
        for (auto I:Local)
        {
            const auto& D=Nodes[Nodes[I].Root];
            if (D.Count) V[I].P=V[I].P*(1-D.Corner)+D.Sum*(D.Corner/D.Count);
        }
    }
    for (auto I:Local)
    {
        auto& A=V[I];
        const auto P=A.P*1000;
        const float X=std::abs(P.X),Gap=P.Y-1593.15f-.003f*X*X;
        const float Mask=Ramp(32,22,X)*Ramp(122,142,P.Z)*Ramp(9,3,std::abs(Gap));
        const float Rest=(1.28f+.32f*(P.X>0 ? 1.f:-1.f))*Ramp(3,26,X)*
            Ramp(45,29,X)*Ramp(18,6,std::abs(Gap))*Ramp(115,137,P.Z);
        A.P.Y-=(Gap*.72f*Mask+Rest)*.001f;
        Nodes[I].Sum={};
    }
    for (size_t J=0;J<Face.Index.size();J+=3)
    {
        const auto* Id=&Face.Index[J];
        const auto O=V[Id[0]].P*(-1);
        const auto N=Cross(V[Id[1]].P+O,V[Id[2]].P+O);
        for (int K=0;K<3;++K)
        {
            auto& Sum=Nodes[Nodes[Id[K]].Root].Sum;
            Sum=Sum+N;
        }
    }
    for (auto I:Local)
    {
        auto& A=V[I];
        A.N=Nodes[Nodes[I].Root].Sum.Unit();
        A.T=(A.T+A.N*(-A.T.Dot(A.N))).Unit();
    }
}

inline bool Fit(PosadkaRig::Model& Actor,bool Witness)
{
    auto& Face=Actor.Parts[PosadkaRig::Face];
    auto& Teeth=Actor.Parts[PosadkaRig::Teeth];
    if (Face.Rest.size()!=Tsarev.size() || Face.Index.size()!=35776*3 ||
        Teeth.Rest.size()!=(Witness ? 4976u:14824u) ||
        Teeth.Index.size()!=(Witness ? 22704u:85440u)) return false;
    // Reject a different bake or a second fit before touching either layer.
    if (std::abs(Teeth.Rest[0].P.Z-(Witness ? .15227f:.148077f))>.0001f ||
        (!Witness && std::abs(Face.Rest[2254].P.Z-.157263f)>.0001f)) return false;
    if (Witness && !OriginalTongue(Teeth)) return false;
    if (!Witness) Seal(Face);
    // Keep the posterior anchor of the gum shell. At the front shift the
    // complete incisors behind the lining without flattening their relief.
    for (auto& V:Teeth.Rest)
    {
        const float Z=V.P.Z*1000;
        const auto Offset=[&](float A)
        {
            return Vec{0,1.25f*Ramp(115,84,A),-(Witness ? 4.4f:3.9f)*Ramp(87,145,A)};
        };
        const Vec D=(Offset(Z+.05f)+Offset(Z-.05f)*(-1))*10;
        V.P=V.P+Offset(Z)*.001f;
        V.N=(V.N+Vec{0,0,-D.Dot(V.N)/(1+D.Z)}).Unit();
        V.T=(V.T+D*V.T.Z).Unit();
    }
    if (Witness) SeatTongue(Teeth);
    return true;
}

// The lower incisors and molars move as units. The gum sheet bridges
// the two arches. UV duplicates in hero.rig follow the same arch.
inline float Dental(bool Witness,size_t I,Vec P)
{
    if (Witness)
    {
        if (I>=2172 && I<4712) return I<3446 ? 1.f:0.f;
        if (I>=4712) return .8f;
    }
    else
    {
        if (I>=7042 && I<13682) return I<10362 ? 1.f:0.f;
        if (I>=13880) return I<14352 ? 1.f:0.f;
    }
    const float Mid=(Witness ? 1598.f:1592.f)+.17f*(148-P.Z);
    return Ramp(Mid+6,Mid-6,P.Y)*Ramp(79,134,P.Z);
}

inline Vec Speech(bool Witness,size_t I,Vec P,float Jaw,float Round)
{
    const float X=std::abs(P.X);
    const float Height=Witness ? 1598.f:1593.f;
    const float H=P.Y-Height-(Witness ? .006f:.003f)*X*X;
    const float Front=Ramp(79,134,P.Z)*Ramp(1520,1542,P.Y)*Ramp(1625,1607,P.Y)*Ramp(64,28,X);
    const float Rim=Ramp(42,26,X)*Ramp(114,137,P.Z)*Ramp(24,10,std::abs(P.Y-1596));
    const float Lower=Ramp(6,-6,H);
    const float WeightY=std::clamp((Weight(Witness,I)-.8f)/8.6f,0.f,1.f);
    const float Follow=Lower+(WeightY-Lower)*Rim;
    const float Lip=Ramp(48,19,X)*Ramp(19,5,std::abs(H))*Ramp(118,146,P.Z);
    const float Pucker=std::max(0.f,Round);
    const float Funnel=Pucker*Ramp(4,20,X)*Ramp(47,30,X)*Ramp(21,5,std::abs(H))*Ramp(118,140,P.Z);
    const float Open=Jaw*(Witness ? 7.5f:8.f)*(1-.88f*Funnel);
    return Vec{-.27f*P.X*Lip*Round,
        Open*(.10f*Lip*(1-Follow)-Follow),
        4.75f*Lip*Pucker-.21f*Open*Follow}*Front;
}
}
