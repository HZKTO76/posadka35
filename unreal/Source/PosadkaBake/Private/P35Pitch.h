// Editor-only replacement of the one known MI1 pitch. Never remap generic MI1.
#pragma once
#include "P35StreetNormals.h"
#include "P35PitchData.h"
#include "PosadkaPitch.h"

namespace PosadkaBake::Pitch
{
struct Storage
{
    std::vector<FVertex> Vertices;
    std::vector<uint32_t> Indices;
};

inline bool Prepare(std::string_view Name,std::span<const uint8_t> Bytes,
                    std::vector<FSection>& Sections,Storage& Out)
{
    if(Name!="city_66") return false;
    std::vector<FSection> Input;
    if(Parse(Bytes,Input) || Input.size()!=Sections.size()) return false;
    size_t Found=Input.size();
    for(size_t I=0;I<Input.size();++I)
    {
        const FSection& A=Input[I];
        const FSection& B=Sections[I];
        if(A.Material!=B.Material || A.Vertices!=B.Vertices || A.Indices!=B.Indices ||
           A.NumVertices!=B.NumVertices || A.NumIndices!=B.NumIndices) return false;
        if(A.Material!=1) continue;
        if(Found!=Input.size() || A.NumVertices!=440 || A.NumIndices!=600) return false;
        Found=I;
        uint64_t Hash=14695981039346656037ULL;
        for(const uint8_t Byte:std::span(A.Vertices,A.NumVertices*sizeof(FVertex))) Hash=(Hash^Byte)*1099511628211ULL;
        for(const uint8_t Byte:std::span(A.Indices,A.NumIndices*sizeof(uint32_t))) Hash=(Hash^Byte)*1099511628211ULL;
        if(Hash!=0xf4d5fc838e4e0432ULL) return false;
    }
    if(Found==Input.size()) return false;
    using namespace PosadkaPitch;
    using StreetNormals::Vec;
    Out.Vertices.clear();
    Out.Vertices.reserve(std::size(Data::Nodes));
    for(const auto& Q:Data::Nodes)
    {
        const double X=.001*Q[0]-X0, Y=.001*Q[1]-Y0;
        Out.Vertices.push_back({{float(.1*(Q[0]+650000)),float(.1*(Q[1]+130000)),float(.1*Q[2])},
            {0.f,0.f,0.f},{float(X*LX+Y*LY),float(Y*LX-X*LY)},{255,255,255,255}});
    }
    std::vector<Vec> Normals(Out.Vertices.size());
    Out.Indices.clear();
    Out.Indices.reserve(3*std::size(Data::Faces));
    const auto P=[&](uint16_t K){return StreetNormals::Read(Out.Vertices[K].Position);};
    for(const auto& T:Data::Faces)
    {
        for(const uint16_t K:T)
            if(K>=Out.Vertices.size()) return false;
        const Vec N=(P(T[2])-P(T[0])).Cross(P(T[1])-P(T[0]));
        if(N.Z<1.) return false;
        for(const uint16_t K:T)
        {
            Normals[K]=Normals[K]+N;
            Out.Indices.push_back(K);
        }
    }
    for(size_t I=0;I<Normals.size();++I)
    {
        const Vec N=Normals[I].Unit();
        if(N.Z<.98) return false;
        auto& Result=Out.Vertices[I].Normal;
        Result[0]=float(N.X);
        Result[1]=float(N.Y);
        Result[2]=float(N.Z);
    }
    Sections[Found]={1,uint32_t(Out.Vertices.size()),uint32_t(Out.Indices.size()),
        reinterpret_cast<const uint8_t*>(Out.Vertices.data()),reinterpret_cast<const uint8_t*>(Out.Indices.data())};
    return true;
}
}
