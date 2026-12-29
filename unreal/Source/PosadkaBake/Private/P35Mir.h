// Над тремя дверями кинотеатра. Габариты сняты по MI86 и MI68 из city_4.
// Вызывается только после KharovskLocomotive::Prepare на detail_18.
#pragma once
#include "P35Mesh.h"
#include <array>
#include <string_view>

namespace PosadkaBake::Mir
{
using Storage=std::array<FVertex,4>;

inline bool Prepare(std::string_view Name,std::vector<FSection>& Sections,Storage& Out)
{
    if(Name!="detail_18" || Sections.size()!=37 ||
       Sections[6].Material!=71 || Sections[6].NumIndices!=60960) return false;
    auto& S=Sections[27];
    if(S.Material!=144 || S.NumVertices!=4 || S.NumIndices!=6 || !S.Vertices || !S.Indices) return false;
    uint64_t Hash=14695981039346656037ULL;
    for(uint8_t B:std::span(S.Vertices,4*sizeof(FVertex))) Hash=(Hash^B)*1099511628211ULL;
    for(uint8_t B:std::span(S.Indices,6*sizeof(uint32_t))) Hash=(Hash^B)*1099511628211ULL;
    if(Hash!=0x0c48b89bbbf7db72ULL) return false;
    // Свободно 88 см при высоте щита 86 см. Верх пересекал козырёк на 5 см.
    // Сдвиг на 6 см оставляет по 1 см с обеих сторон.
    for(uint32_t I=0;I<Out.size();++I)
    {
        Out[I]=S.Vertex(I);
        Out[I].Position[2]-=6.f;
    }
    S.Vertices=reinterpret_cast<const uint8_t*>(Out.data());
    return true;
}
}
