// Независимые крепления деталей одного меша. Исходная модель остаётся для
// совместимости. Имена материалов, UV, нормали и раскраска не меняются.
#pragma once

#include "P35Refine.h"
#include <string_view>

namespace PosadkaBake
{
template<int Count,class Partition,class Save>
bool SplitMounts(const std::vector<FSection>& Sections,Partition Select,Save Write)
{
    std::vector<FSection> Parts[Count];
    std::vector<FRefinedSection> Storage(Count*Sections.size());
    for (std::size_t I=0;I<Sections.size();++I)
    {
        const auto& S=Sections[I];
        std::vector<uint32_t> Remap(Count*S.NumVertices,UINT32_MAX);
        for (uint32_t J=0;J<S.NumIndices;J+=3)
        {
            const int Side=Select(S,J);
            if (Side<0 || Side>=Count) return false;
            auto& Dest=Storage[Count*I+Side];
            for (uint32_t K=J;K<J+3;++K)
            {
                const uint32_t Index=S.IndexAt(K);
                auto& NewIndex=Remap[Side*S.NumVertices+Index];
                if (NewIndex==UINT32_MAX)
                {
                    NewIndex=uint32_t(Dest.Vertices.size());
                    Dest.Vertices.push_back(S.Vertex(Index));
                }
                Dest.Indices.push_back(NewIndex);
            }
        }
        for (int Side=0;Side<Count;++Side)
        {
            const auto& Dest=Storage[Count*I+Side];
            if (!Dest.Indices.empty()) Parts[Side].push_back(Dest.View(S.Material));
        }
    }
    for (const auto& Part : Parts) if (Part.empty()) return false;
    for (int I=0;I<Count;++I) if (!Write(I,Parts[I])) return false;
    return true;
}

template<class Save>
bool BakeMounts(std::string_view Name,const std::vector<FSection>& Sections,Save Write)
{
    const bool Mirrors=Name.starts_with("mod_mirror_");
    if (!Mirrors && !Name.starts_with("mod_platebg_") && !Name.starts_with("mod_plateframe_"))
        return true;
    // В UE левая сторона имеет Y<0, номер спереди — X>0.
    const auto Second=[Mirrors](const FVertex& V)
    {
        return Mirrors ? V.Position[1]>0.f : V.Position[0]<0.f;
    };
    return SplitMounts<2>(Sections,[&](const FSection& S,uint32_t J)->int
    {
        const bool Side=Second(S.Vertex(S.IndexAt(J)));
        for (uint32_t K=J+1;K<J+3;++K)
            if (Second(S.Vertex(S.IndexAt(K)))!=Side) return -1;
        return int(Side);
    },[&](int I,const auto& Part){ return Write(I!=0,Part); });
}

template<class Save>
bool BakeHeadlights(std::string_view Name,const std::vector<FSection>& Sections,Save Write)
{
    // Заводская оптика уже разнесена в SM_panel_saray_lampL, lampR и grille.
    if (!Name.starts_with("mod_headlight_") || Name=="mod_headlight_0") return true;
    // frontoptics.js пишет в MI_1 сначала решётку (36,2 см с сужением
    // 0,975), затем оба блока. Внутренние кромки рамок заходят за границу
    // проёма. Нельзя определять их принадлежность по ширине каждой грани.
    bool Grille=true;
    return SplitMounts<3>(Sections,[&](const FSection& S,uint32_t J)->int
    {
        float Y[3];
        for (int K=0;K<3;++K) Y[K]=S.Vertex(S.IndexAt(J+K)).Position[1];
        if (S.Material==1 && Grille)
        {
            if (std::max({std::abs(Y[0]),std::abs(Y[1]),std::abs(Y[2])})<=35.30f) return 2;
            Grille=false;
        }
        const bool Right=Y[0]>0;
        for (float V:Y) if ((V>0)!=Right || std::abs(V)<34.6f) return -1;
        return int(Right);
    },Write);
}
}
