// Editor-only contact surface for the sixteen known MI167 stream sections.
// Installed after city/detail corrections. Kubena has its own water plane.
#pragma once
#include "P35Mesh.h"
#include "P35StreamData.h"
#include <iterator>

namespace PosadkaBake::StreamFit
{
struct Storage
{
    std::vector<FVertex> Vertices;
    std::vector<uint32_t> Indices;
};

inline const Data::Tile* Find(std::string_view Name)
{
    for (const auto& T:Data::Tiles)
        if (T.Name==Name) return &T;
    return nullptr;
}

inline bool Prepare(std::string_view Name,std::vector<FSection>& Sections,Storage& Out)
{
    const auto* T=Find(Name);
    if (!T) return false;
    FSection* Original=nullptr;
    for (auto& S:Sections)
        if (S.Material==167)
        {
            if (Original || S.NumVertices!=T->Spans*6 || S.NumIndices!=T->Spans*12) return false;
            Original=&S;
        }
    if (!Original || !Original->Vertices || !Original->Indices) return false;
    uint64_t Hash=14695981039346656037ULL;
    for (auto B:std::span(Original->Vertices,sizeof(FVertex)*Original->NumVertices))
        Hash=(Hash^B)*1099511628211ULL;
    for (auto B:std::span(Original->Indices,sizeof(uint32_t)*Original->NumIndices))
        Hash=(Hash^B)*1099511628211ULL;
    if (Hash!=T->Hash || T->FirstVertex+T->VertexCount>std::size(Data::Nodes) ||
        T->FirstFace+T->FaceCount>std::size(Data::Faces)) return false;

    Out.Vertices.clear();
    Out.Indices.clear();
    Out.Vertices.reserve(T->VertexCount);
    Out.Indices.reserve(T->FaceCount*3);
    for (uint32_t I=0;I<T->VertexCount;++I)
    {
        const auto& P=Data::Nodes[T->FirstVertex+I];
        // Exact XY across tile boundaries. Retain the original up normal and pigment.
        auto V=Original->Vertex(0);
        V.Position[0]=float(P[0])/256.f;
        V.Position[1]=float(P[1])/256.f;
        V.Position[2]=float(P[2]/10000.);
        V.UV[0]=float(P[3]/10000000.);
        V.UV[1]=float(P[4]/100000.);
        Out.Vertices.push_back(V);
    }
    for (uint32_t I=0;I<T->FaceCount;++I)
        for (uint16_t Id:Data::Faces[T->FirstFace+I])
        {
            if (Id>=T->VertexCount) return false;
            Out.Indices.push_back(Id);
        }
    *Original={167,T->VertexCount,T->FaceCount*3,
               reinterpret_cast<const uint8_t*>(Out.Vertices.data()),
               reinterpret_cast<const uint8_t*>(Out.Indices.data())};
    return true;
}
}
