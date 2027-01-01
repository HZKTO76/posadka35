// Штатная панель torp_0 после Lineup::Build. Координаты кузова в см UE.
#pragma once
#include "P35Refine.h"
#include <array>
#include <utility>

namespace PosadkaBake::Handbrake
{
namespace Detail
{
struct Island
{
    uint32_t FirstVertex, VertexCount, FirstIndex, IndexCount;
    float Low[3], High[3];
    uint8_t Tint;
    uint32_t Topology;
};

inline constexpr Island Tube{92680,275,118460*3,210*3,
    {-42.760f,-2.300f,36.558f},{-19.725f,1.498f,47.255f},19,0x783cbab0u};
inline constexpr Island Handle{92955,144,118670*3,48*3,
    {-46.552f,-2.598f,43.720f},{-40.383f,.898f,49.705f},41,0xb559a79fu};
static_assert(Tube.FirstVertex+Tube.VertexCount==Handle.FirstVertex &&
              Tube.FirstIndex+Tube.IndexCount==Handle.FirstIndex);

inline bool Match(const FSection& S,const Island& Part)
{
    // В ручке каждая грань имеет собственные вершины. Проверяем и индексы,
    // и связность по совпадающим позициям по обе стороны швов нормалей.
    static_assert(Handle.VertexCount<=Tube.VertexCount);
    std::array<std::array<float,3>,Tube.VertexCount> Points{};
    std::array<uint32_t,Tube.VertexCount> Weld{};
    float Low[3]{},High[3]{};
    for (uint32_t I=0;I<Part.VertexCount;++I)
    {
        const auto V=S.Vertex(Part.FirstVertex+I);
        if (V.Color[3]!=255 || V.UV[0]!=-12.5f || V.UV[1]!=-12.f) return false;
        for (int K=0;K<3;++K)
        {
            const float X=V.Position[K];
            if (!std::isfinite(X) || V.Color[K]!=Part.Tint) return false;
            Points[I][K]=X;
            if (!I || X<Low[K]) Low[K]=X;
            if (!I || X>High[K]) High[K]=X;
        }
        uint32_t J=0;
        while (J<I && Points[J]!=Points[I]) ++J;
        Weld[I]=J;
    }
    for (int K=0;K<3;++K)
        if (std::abs(Part.Low[K]-Low[K])>.002f || std::abs(Part.High[K]-High[K])>.002f) return false;

    // Контрольная сумма пар (локальный индекс, первая копия той же точки).
    uint32_t Pattern=2166136261u;
    for (uint32_t I=0;I<Part.IndexCount;++I)
    {
        const uint32_t J=S.IndexAt(Part.FirstIndex+I)-Part.FirstVertex;
        if (J>=Part.VertexCount) return false;
        Pattern=(Pattern^J)*16777619u;
        Pattern=(Pattern^Weld[J])*16777619u;
    }
    return Pattern==Part.Topology;
}
}

// Вызывать только для заводского torp_0. До SaveMesh оба хранилища должны
// оставаться живы. Для отдельного меша использовать Lever.View(Sections[1].Material).
inline bool Split(std::vector<FSection>& Sections,FRefinedSection& Rest,FRefinedSection& Lever)
{
    using namespace Detail;
    if (&Rest==&Lever || Sections.size()!=5 || Sections[0].Material!=20 || Sections[1].Material!=1 ||
        Sections[2].Material!=2 || Sections[3].Material!=4 || Sections[4].Material!=5) return false;
    auto& S=Sections[1];
    constexpr uint32_t Count=Tube.VertexCount+Handle.VertexCount;
    constexpr uint32_t IndexCount=Tube.IndexCount+Handle.IndexCount;
    constexpr uint32_t End=Tube.FirstVertex+Count;
    // Доработки салона за пределами ручника могут менять общую длину секции.
    if (!S.Vertices || !S.Indices || S.NumVertices<End || S.NumIndices%3 ||
        S.NumIndices<Tube.FirstIndex+IndexCount || !Match(S,Tube) || !Match(S,Handle)) return false;
    for (const auto& Other:Sections)
        if (&Other!=&S)
            for (const auto* Output:{&Rest,&Lever})
            {
                const auto Backing=Output->View(1);
                if (Other.Vertices==Backing.Vertices || Other.Indices==Backing.Indices) return false;
            }
    FRefinedSection Panel,Moving;
    Panel.Indices.reserve(S.NumIndices-IndexCount);
    Moving.Indices.reserve(IndexCount);
    for (uint32_t I=0;I<S.NumIndices;++I)
    {
        const uint32_t J=S.IndexAt(I);
        if (I>=Tube.FirstIndex && I<Tube.FirstIndex+IndexCount)
            Moving.Indices.push_back(J-Tube.FirstVertex);
        else
        {
            // Даже одна ссылка из салона на вырезаемую вершину запрещает разделение.
            if (J>=S.NumVertices || (J>=Tube.FirstVertex && J<End)) return false;
            Panel.Indices.push_back(J<End ? J : J-Count);
        }
    }
    Panel.Vertices.resize(S.NumVertices-Count);
    Moving.Vertices.resize(Count);
    std::memcpy(Panel.Vertices.data(),S.Vertices,Tube.FirstVertex*sizeof(FVertex));
    std::memcpy(Moving.Vertices.data(),S.Vertices+Tube.FirstVertex*sizeof(FVertex),Count*sizeof(FVertex));
    std::memcpy(Panel.Vertices.data()+Tube.FirstVertex,S.Vertices+End*sizeof(FVertex),
                (S.NumVertices-End)*sizeof(FVertex));
    Rest=std::move(Panel);
    Lever=std::move(Moving);
    S=Rest.View(S.Material);
    return true;
}
}
