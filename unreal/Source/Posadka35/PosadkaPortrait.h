// Shape corrections in the authored P35H bind frame. Applied to the shared
// model once before either the seated or the walking instance creates streams.
#pragma once
#include "PosadkaLids.h"

namespace PosadkaPortrait
{
using PosadkaRig::Vec;

inline float Ramp(float A,float B,float X)
{
    const float T=std::clamp((X-A)/(B-A),0.f,1.f);
    return T*T*(3.f-2.f*T);
}

inline Vec Cross(Vec A,Vec B)
{
    return {A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X};
}

// The upper wall of the mouth breaks through the skin on both sides
// of the nose. Retract the lining, preserving the outer folds and lips.
// This chart of the authored inner surface occupies V >= .8115.
inline Vec Recess(Vec P)
{
    const float X=std::abs(P.X);
    const float W=Ramp(1603,1613,P.Y)*Ramp(1638,1628,P.Y)*Ramp(124,139,P.Z)*
                  Ramp(175,160,P.Z)*Ramp(2,13,X)*Ramp(31,22,X);
    return Vec{P.X>0 ? -2.15f : 2.15f,0,-2.15f}*W;
}

inline void Lining(Vec& Position,Vec& N,Vec* T)
{
    const auto P=Position*1000;
    if(P.Y<1602 || P.Y>1639 || P.Z<123 || P.Z>176 || std::abs(P.X)>32) return;
    const auto Column=[&](Vec A)
    {
        constexpr float H=.05f;
        return A+(Recess(P+A*H)+Recess(P+A*(-H))*(-1))*(.5f/H);
    };
    const auto X=Column({1,0,0}),Y=Column({0,1,0}),Z=Column({0,0,1});
    Position=Position+Recess(P)*.001f;
    N=(Cross(Y,Z)*N.X+Cross(Z,X)*N.Y+Cross(X,Y)*N.Z).Unit();
    if(T) *T=(X*T->X+Y*T->Y+Z*T->Z).Unit();
}

inline void RecessMouth(PosadkaRig::Section& Face)
{
    for(auto& Key:Face.Blink)
    {
        const auto& V=Face.Rest[Key.Id];
        if(V.V<.81f || V.P.Y<1.602f || V.P.Y>1.639f || V.P.Z<.123f || std::abs(V.P.X)>.032f)
            continue;
        Vec P=V.P,N=V.N,End=P+Key.P,Closed=N+Key.N;
        Lining(P,N,nullptr);
        Lining(End,Closed,nullptr);
        Key.P=End+P*(-1);
        Key.N=Closed+N*(-1);
    }
    for(auto& V:Face.Rest)
        if(V.V>=.81f) Lining(V.P,V.N,&V.T);
}

// Original eye strips repeat the pole once per meridian. Keep every
// non-zero triangle, including all iris rings and both corneal caps.
inline bool Fit(PosadkaRig::Model& Person)
{
    auto& Face=Person.Parts[PosadkaRig::Face];
    auto& Eyes=Person.Parts[PosadkaRig::Eyes];
    if(Face.Rest.size()!=18322 || Eyes.Rest.size()!=5040 || Eyes.Index.size()!=9856*3 ||
       std::abs(Face.Rest[2041].P.Z-.1578f)>.0001f ||
       std::abs(Face.Rest[11221].P.X-.016f)>.0001f) return false;
    std::vector<int32_t> Indices;
    Indices.reserve(9744*3);
    for(size_t I=0;I<Eyes.Index.size();I+=3)
    {
        const auto A=Eyes.Index[I],B=Eyes.Index[I+1],C=Eyes.Index[I+2];
        const auto P=Eyes.Rest[A].P,Q=Eyes.Rest[B].P,R=Eyes.Rest[C].P;
        if((Q+P*(-1)).Size2()==0 || (R+P*(-1)).Size2()==0 || (R+Q*(-1)).Size2()==0)
            continue;
        Indices.push_back(A);
        Indices.push_back(B);
        Indices.push_back(C);
    }
    if(Indices.size()!=9744*3 || !PosadkaLids::Fit(Person)) return false;
    Eyes.Index=std::move(Indices);
    RecessMouth(Face);
    return true;
}
}
