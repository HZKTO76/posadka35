// Харовская, южная группа порталов. Коррекция низа дальних стоек 0 и 4
// по треугольникам грунта city_40. Единицы P35M в сантиметрах.
#pragma once
#include "P35Mesh.h"
#include <string_view>

namespace PosadkaBake::SouthPosts
{
struct Storage
{
    std::vector<FVertex> V;
};

inline bool Prepare(std::string_view Name,std::vector<FSection>& Sections,Storage& Out)
{
    if(Name!="detail_40" || Sections.size()!=8) return false;
    FSection& S=Sections[2];
    if(S.Material!=71 || S.NumVertices!=3752 || S.NumIndices!=6168 || !S.Vertices || !S.Indices) return false;

    // Refuse reapplication and stale offsets, including reused corner indices.
    const auto Hash=[](std::span<const uint8_t> Bytes)
    {
        uint64_t H=14695981039346656037ULL;
        for(uint8_t B:Bytes) H=(H^B)*1099511628211ULL;
        return H;
    };
    const auto Size=sizeof(FVertex)*S.NumVertices;
    if(Hash({S.Vertices,Size})!=0x8fab6391b04dc05aULL ||
       Hash({S.Indices,sizeof(uint32_t)*S.NumIndices})!=0x7a45b3eb3316c275ULL) return false;

    Out.V.resize(S.NumVertices);
    std::memcpy(Out.V.data(),S.Vertices,Size);
    const auto Lower=[&](uint32_t Portal,float Depth)
    {
        // 72 vertices per portal, 24 per member. Each of the four bottom
        // corners occurs in two side faces and the underside of the post.
        const uint32_t First=Portal*72+24;
        for(uint32_t J:{0u,3u,4u,7u,8u,11u,12u,15u,20u,21u,22u,23u})
            Out.V[First+J].Position[2]-=Depth;
    };
    // Largest gaps 65.936 and 2.008 cm. Leave about 6 cm below terrain.
    Lower(0,72.f);
    Lower(4,8.f);
    S.Vertices=reinterpret_cast<const uint8_t*>(Out.V.data());
    return true;
}
}
