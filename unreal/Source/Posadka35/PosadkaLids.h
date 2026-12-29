// One-time fit for the P35H v2 eyelids. Rest positions and key deltas are in
// metres. The same barycentric coordinates attach each lash throughout a blink.
#pragma once
#include "PosadkaRig.h"

namespace PosadkaLids
{
using PosadkaRig::Vec;

inline float Falloff(Vec P,bool Positive,Vec& Gradient)
{
    // The nasal corners left narrow slits when closed, most pronounced on
    // the second eye. Ease the upper lid down and forward over each rim.
    const Vec D=P+Vec{Positive ? .0088f : -.00925f,.0052f,-.0154f};
    const Vec Q{D.X/.0068f,D.Y/.0048f,D.Z/.0055f};
    const float Radius=Q.Size2();
    if(Radius>=1.f) return 0;
    Gradient=Vec{Q.X/.0068f,Q.Y/.0048f,Q.Z/.0055f}*(-12.f*Radius*(1-Radius));
    return (1-Radius)*(1-Radius)*(1+2*Radius);
}

struct Seat
{
    Vec Open{},Delta{};
    float Distance2=.0003f*.0003f;

    void Consider(Vec Root,Vec A,Vec B,Vec C,Vec DA,Vec DB,Vec DC)
    {
        const auto Test=[&](Vec Point,Vec Change)
        {
            const float D2=(Root+Point*(-1)).Size2();
            if(D2<Distance2)
            {
                Open=Point;
                Delta=Change;
                Distance2=D2;
            }
        };
        const Vec U=B+A*(-1),V=C+A*(-1),W=Root+A*(-1);
        const float UU=U.Size2(),VV=V.Size2(),UV=U.Dot(V),WU=W.Dot(U),WV=W.Dot(V);
        const float Det=UU*VV-UV*UV;
        if(Det>0)
        {
            const float X=(WU*VV-WV*UV)/Det,Y=(WV*UU-WU*UV)/Det;
            if(X>=0 && Y>=0 && X+Y<=1)
            {
                Test(A+U*X+V*Y,DA*(1-X-Y)+DB*X+DC*Y);
                return;
            }
        }
        const auto Edge=[&](Vec P,Vec Q,Vec DP,Vec DQ)
        {
            const Vec T=Q+P*(-1);
            const float X=std::clamp((Root+P*(-1)).Dot(T)/std::max(T.Size2(),1.e-18f),0.f,1.f);
            Test(P+T*X,DP*(1-X)+DQ*X);
        };
        Edge(A,B,DA,DB);
        Edge(B,C,DB,DC);
        Edge(C,A,DC,DA);
    }
};

inline bool Fit(PosadkaRig::Model& Model)
{
    auto& Face=Model.Parts[PosadkaRig::Face];
    auto& Lashes=Model.Parts[PosadkaRig::Lashes];
    constexpr size_t Count=420;
    if(Face.Rest.size()!=18322 || Face.Index.size()!=35776*3 || Face.Blink.size()!=16710 ||
       Lashes.Rest.size()!=Count*6 || Lashes.Blink.size()!=Count*6 || Lashes.Index.size()!=Count*12)
        return false;
    // The input has already passed Model::Load's index, key and weight checks.
    // Key 180 is the nasal edge of the unmodified upper lid. Do not apply
    // the blink correction twice or to a different export.
    const auto Marker=std::lower_bound(Face.Blink.begin(),Face.Blink.end(),180u,
        [](const auto& Key,uint32_t Id){return Key.Id<Id;});
    if(Marker==Face.Blink.end() || Marker->Id!=180 || std::abs(Marker->P.Y+.00591989f)>1.e-6f)
        return false;
    std::vector<Vec> Change(Face.Rest.size());
    std::vector<PosadkaRig::BlinkKey> Patches;
    for(auto Key:Face.Blink)
    {
        const auto& Vertex=Face.Rest[Key.Id];
        if(Vertex.P.Y>=1.648f && Key.P.Y<-.001f)
        {
            Vec Gradient;
            const bool Positive=Vertex.P.X>0;
            const Vec Point=Vertex.P+Key.P+Model.Centers[Positive ? 0 : 1]*(-1);
            const float Shift=Falloff(Point,Positive,Gradient);
            if(Shift>0)
            {
                const float Blend=std::clamp((-.001f-Key.P.Y)/.0025f,0.f,1.f);
                const Vec Move=(Positive ? Vec{0,-.00006f,.00005f} : Vec{0,-.00057f,.00076f})*Blend;
                Key.P=Key.P+Move*Shift;
                // Inverse transpose of I + Move * Gradient^T.
                const Vec N=Vertex.N+Key.N;
                Key.N=(N*(1+Gradient.Dot(Move))+Gradient*(-N.Dot(Move))).Unit()+Vertex.N*(-1);
                Patches.push_back(Key);
            }
        }
        Change[Key.Id]=Key.P;
    }
    if(Patches.empty()) return false;
    // Bin the face once, padding both ends by the 0.3 mm search radius.
    const auto Bin=[](float X){return std::clamp(int((X+.064f)*500),0,63);};
    std::array<std::vector<size_t>,64> Bins;
    for(size_t I=0;I<Face.Index.size();I+=3)
    {
        const Vec A=Face.Rest[Face.Index[I]].P,B=Face.Rest[Face.Index[I+1]].P,C=Face.Rest[Face.Index[I+2]].P;
        if(std::min({A.Y,B.Y,C.Y})<1.648f || std::max({A.Y,B.Y,C.Y})>1.677f ||
           std::max({A.Z,B.Z,C.Z})<.136f) continue;
        const int Low=Bin(std::min({A.X,B.X,C.X})-.0003f),High=Bin(std::max({A.X,B.X,C.X})+.0003f);
        for(int K=Low;K<=High;++K) Bins[K].push_back(I);
    }
    std::array<Seat,Count> Anchors;
    for(size_t K=0;K<Count;++K)
    {
        const size_t Start=K*6;
        for(size_t J=Start;J<Start+6;++J)
            if(Lashes.Blink[J].Id!=J || Lashes.Rest[J].P.Y<1.648f) return false;
        constexpr int32_t Order[]{0,1,2,1,3,2,2,3,4,3,5,4};
        for(size_t J=0;J<12;++J)
            if(Lashes.Index[K*12+J]!=int32_t(Start)+Order[J]) return false;
        const Vec Root=(Lashes.Rest[Start].P+Lashes.Rest[Start+1].P)*.5f;
        const Vec Delta=(Lashes.Blink[Start].P+Lashes.Blink[Start+1].P)*.5f;
        auto& Anchor=Anchors[K];
        for(size_t I:Bins[Bin(Root.X)])
        {
            const auto A=Face.Index[I],B=Face.Index[I+1],C=Face.Index[I+2];
            const Vec P=Face.Rest[A].P,Q=Face.Rest[B].P,R=Face.Rest[C].P;
            if(std::min({P.Y,Q.Y,R.Y})>Root.Y+.0003f || std::max({P.Y,Q.Y,R.Y})<Root.Y-.0003f)
                continue;
            Anchor.Consider(Root,P,Q,R,Change[A],Change[B],Change[C]);
        }
        Anchor.Open=Anchor.Open+Root*(-1);
        Anchor.Delta=Anchor.Delta+Delta*(-1);
        if(!Anchor.Open.Valid(.0003f) || !Anchor.Delta.Valid(.003f)) return false;
    }
    // Commit only after all seats have been found. A uniform correction per
    // six-vertex strip preserves its bend, width, tangents and normal keys.
    size_t Next=0;
    for(auto& Key:Face.Blink)
        if(Next<Patches.size() && Patches[Next].Id==Key.Id) Key=Patches[Next++];
    for(size_t J=0;J<Lashes.Rest.size();++J)
    {
        Lashes.Rest[J].P=Lashes.Rest[J].P+Anchors[J/6].Open;
        Lashes.Blink[J].P=Lashes.Blink[J].P+Anchors[J/6].Delta;
    }
    return true;
}
}
