// Только для двух слоёв карты у выезда 205. Сарай поставлен генератором
// поверх асфальта. Контуры домов, проезжая часть и фонари сохраняются.
#pragma once

#include "P35Mesh.h"
#include <string_view>

namespace PosadkaBake::Molodezhnaya
{
struct Part
{
    uint32_t Material,Vertices,Indices;
    uint32_t FirstFace=0,FaceCount=0;
};

// Нумерация с нуля. В city_96 находятся кровля, стены, дверь и низ кровли.
// В detail_96 отдельно запечены щели, петли, ручка, планки, отлив и порог.
inline constexpr Part Solid[]={
    {63,110,276},{70,256,384},{77,34,48},{65,100,150,44,2},
    {66,336,504},{67,136,204},{76,490,726,164,26},{64,96,144}
};
inline constexpr Part Detail[]={
    {66,2002,5208},{1,280,420,128,4},{8,694,3222},{78,735,3024},
    {79,20,30},{80,264,396},{70,424,864},{71,1560,2394,636,54},
    {72,80,120},{67,856,3228},{76,576,864,192,32},{81,708,1062,204,50}
};

// Секции уже проверены Parse. Контрольная сумма FNV-1a охватывает всё
// содержимое P35M после 12 байт заголовка, включая данные соседних объектов.
inline bool Matches(const std::vector<FSection>& Sections,std::span<const Part> Layout,uint64_t Expected)
{
    if (Sections.size()!=Layout.size()) return false;
    uint64_t Sum=14695981039346656037ULL;
    const auto Accumulate=[&](const uint8_t* Data,size_t Size)
    {
        for (size_t I=0;I<Size;++I) Sum=(Sum^Data[I])*1099511628211ULL;
    };
    for (size_t K=0;K<Layout.size();++K)
    {
        const FSection& S=Sections[K];
        const Part P=Layout[K];
        if (S.Material!=P.Material || S.NumVertices!=P.Vertices || S.NumIndices!=P.Indices ||
            !S.Vertices || !S.Indices || P.FirstFace+P.FaceCount>P.Indices/3) return false;
        const uint32_t Header[]={S.Material,S.NumVertices,S.NumIndices};
        Accumulate(reinterpret_cast<const uint8_t*>(Header),sizeof(Header));
        Accumulate(S.Vertices,S.NumVertices*sizeof(FVertex));
        Accumulate(S.Indices,S.NumIndices*sizeof(uint32_t));
    }
    return Sum==Expected;
}

struct Buffer
{
    std::vector<FVertex> Vertices;
    std::vector<uint32_t> Indices;
};

// Обе половины проверяются до правок. Хранилище живёт до конца SaveMesh.
// Исключённые грани не должны оставлять висячие вершины в FMeshDescription.
inline bool Prepare(std::string_view Name,std::vector<FSection>& Sections,
                    const std::vector<FSection>& OtherSections,std::vector<Buffer>& Storage)
{
    const bool City=Name=="city_96";
    if ((!City && Name!="detail_96") ||
        !Matches(City ? Sections : OtherSections,Solid,0x7c4f60c96533eb1aULL) ||
        !Matches(City ? OtherSections : Sections,Detail,0xd6daba019440ebc2ULL)) return false;
    const auto Layout=City ? std::span<const Part>(Solid) : std::span<const Part>(Detail);
    Storage.clear();
    Storage.resize(Layout.size());
    for (size_t K=0;K<Layout.size();++K)
    {
        const Part P=Layout[K];
        if (!P.FaceCount) continue;
        FSection& S=Sections[K];
        auto& Out=Storage[K];
        const uint32_t Begin=3*P.FirstFace,End=Begin+3*P.FaceCount;
        std::vector<uint32_t> To(S.NumVertices,UINT32_MAX);
        Out.Indices.reserve(S.NumIndices-(End-Begin));
        for (uint32_t J=0;J<S.NumIndices;++J)
        {
            if (J>=Begin && J<End) continue;
            const uint32_t Index=S.IndexAt(J);
            To[Index]=0;
            Out.Indices.push_back(Index);
        }
        Out.Vertices.reserve(S.NumVertices);
        for (uint32_t J=0;J<S.NumVertices;++J)
            if (To[J]!=UINT32_MAX)
            {
                To[J]=uint32_t(Out.Vertices.size());
                Out.Vertices.push_back(S.Vertex(J));
            }
        for (auto& Index:Out.Indices) Index=To[Index];
        S={S.Material,uint32_t(Out.Vertices.size()),uint32_t(Out.Indices.size()),
           reinterpret_cast<const uint8_t*>(Out.Vertices.data()),
           reinterpret_cast<const uint8_t*>(Out.Indices.data())};
    }
    return true;
}
}
