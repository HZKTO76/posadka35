// Exposed concrete edges only. Original MI70 top surfaces stay byte-identical.
// Local coordinates in UE centimetres. Adjacent ground references in SquareProfile.py.
#pragma once
#include "P35Mesh.h"
#include "P35SquareEdgesData.h"
#include <algorithm>
#include <iterator>
#include <string_view>
#include <utility>

namespace PosadkaBake::SquareEdges
{
struct Storage
{
    std::vector<FVertex> Vertices;
    std::vector<uint32_t> Indices;
};

// Two triangle fans from the original upper corners, sharing one bottom point.
// This keeps a single top edge even where the ground changes slope below.
// Prefer short fans with a positive thickness above each chord.
inline uint32_t Pivot(const Data::Run& R)
{
    const auto* P=Data::Bottom;
    const auto L=P[R.Begin].T,H=P[R.End-1].T;
    double Best=0.;
    uint32_t At=R.End;
    for(uint32_t I=R.Begin;I<R.End;++I)
    {
        double Score=P[I].Drop;
        for(uint32_t K=R.Begin;K+1u<R.End;++K)
        {
            const auto A=P[K],B=P[K+1];
            if(!A.Drop || !B.Drop) continue;
            const int X=K<I ? L : H;
            const double Area=(B.T-X)*A.Drop-(A.T-X)*B.Drop;
            Score=std::min(Score,Area/(K<I ? B.T-X : X-A.T));
        }
        if(Score>Best)
        {
            At=I;
            Best=Score;
        }
    }
    return At;
}

inline bool Add(const FSection& S,const Data::Run& R,Storage& Out)
{
    const uint32_t K=R.Corner;
    if(K<3u*11888u || K>=S.NumIndices || R.End>std::size(Data::Bottom) ||
       R.Begin+2>R.End) return false;
    const auto A=S.Vertex(S.IndexAt(K));
    const auto B=S.Vertex(S.IndexAt(K%3==2 ? K-2 : K+1));
    const double X=double(B.Position[0])-A.Position[0],Y=double(B.Position[1])-A.Position[1];
    const double Width=std::hypot(X,Y);
    if(!(Width>1.)) return false;
    const double U=X/Width,V=Y/Width;
    const auto Split=Pivot(R);
    if(Split==R.End) return false;
    auto Point=[&](const Data::Anchor& Q,bool Bottom)
    {
        FVertex P{};
        const double T=Q.T/65535.;
        for(int D=0;D<3;++D)
        {
            P.Position[D]=float(A.Position[D]*(1.-T)+B.Position[D]*T);
            const double Base=A.Color[D]*(1.-T)+B.Color[D]*T;
            // Worn pigmented concrete at the rim, darker damp aggregate at the foot.
            P.Color[D]=uint8_t(std::round(Bottom ? .53*Base+4. : .84*Base+4.));
        }
        if(Bottom) P.Position[2]=float(P.Position[2]-.01*Q.Drop);
        P.Normal[0]=float(-V);
        P.Normal[1]=float(U);
        // Use the existing MI70 colour and normal textures at a 1.5 m repeat
        // in the vertical plane. Anchor UV in tile space, not per triangle.
        P.UV[0]=float((U*P.Position[0]+V*P.Position[1])/150.);
        P.UV[1]=float(.37-P.Position[2]/150.);
        P.Color[3]=255;
        Out.Vertices.push_back(P);
    };
    const uint32_t Left=uint32_t(Out.Vertices.size()),Right=Left+1u;
    const bool Taper=Data::Bottom[R.Begin].Drop==0;
    const uint32_t Base=Left+(Taper ? 1u : 2u);
    Point(Data::Bottom[R.Begin],false);
    Point(Data::Bottom[R.End-1],false);
    for(uint32_t I=R.Begin;I<R.End;++I)
        if(Data::Bottom[I].Drop) Point(Data::Bottom[I],true);
    for(uint32_t I=R.Begin;I+1u<R.End;++I)
    {
        if(!Data::Bottom[I].Drop || !Data::Bottom[I+1].Drop) continue;
        const uint32_t J=Base+I-R.Begin;
        Out.Indices.insert(Out.Indices.end(),{I<Split ? Left : Right,J,J+1u});
    }
    Out.Indices.insert(Out.Indices.end(),{Left,Base+Split-R.Begin,Right});
    return true;
}

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Bytes,
                    std::vector<FSection>& Sections,Storage& Out)
{
    if(Name!="city_15" || Bytes.size()!=5264796 || Sections.size()!=26) return false;
    uint64_t Hash=14695981039346656037ULL;
    for(uint8_t B:Bytes) Hash=(Hash^B)*1099511628211ULL;
    if(Hash!=0x4ea2135825860ae1ULL) return false;
    std::vector<FSection> Input;
    if(Parse(Bytes,Input) || Input.size()!=Sections.size()) return false;
    const auto& S=Input[4];
    const auto& Current=Sections[4];
    if(S.Material!=70 || S.NumVertices!=24444 || S.NumIndices!=3u*12228u ||
       S.Material!=Current.Material || S.NumVertices!=Current.NumVertices ||
       S.NumIndices!=Current.NumIndices || S.Vertices!=Current.Vertices ||
       S.Indices!=Current.Indices) return false;
    Storage Built;
    Built.Vertices.reserve(S.NumVertices+2*std::size(Data::Runs)+std::size(Data::Bottom));
    Built.Indices.reserve(S.NumIndices+3*std::size(Data::Bottom));
    for(uint32_t I=0;I<S.NumVertices;++I) Built.Vertices.push_back(S.Vertex(I));
    for(uint32_t I=0;I<S.NumIndices;++I) Built.Indices.push_back(S.IndexAt(I));
    for(const auto& R:Data::Runs) if(!Add(S,R,Built)) return false;
    Out=std::move(Built);
    Sections[4]={70,uint32_t(Out.Vertices.size()),uint32_t(Out.Indices.size()),
        reinterpret_cast<const uint8_t*>(Out.Vertices.data()),reinterpret_cast<const uint8_t*>(Out.Indices.data())};
    return true;
}
}
