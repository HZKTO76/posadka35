// Подготовка в редакторе. Кроме точек силуэта сохраняем вершины внутри
// оболочки, которые при смятии листа могут стать крайними.
#pragma once
#include "PosadkaPanelHull.h"
#include <array>
#include <map>

namespace PosadkaPanels
{
inline std::vector<PosadkaSoft::Vec> SampleSkin(std::span<const PosadkaSoft::Vec> Source)
{
    using PosadkaSoft::Vec;
    std::vector<Vec> Out;
    struct CellPair { Vec First,Other; double Length2; };
    std::map<std::array<int,3>,CellPair> Cells;
    for (const Vec P:Source)
    {
        const auto Cell=[](double D){return int(std::floor(D/.022));};
        const std::array<int,3> Key{Cell(P.X),Cell(P.Y),Cell(P.Z)};
        const auto [It,NewCell]=Cells.try_emplace(Key,CellPair{P,{},.01*.01});
        if (NewCell) Out.push_back(P);
        else
        {
            auto& Pair=It->second;
            const double Distance=(Pair.First-P).Squared();
            if (Distance>Pair.Length2) { Pair.Other=P; Pair.Length2=Distance; }
        }
    }
    // Лицевая и обратная стороны отбортовки могут лежать в одной ячейке.
    for (const auto& Entry:Cells)
        if (Entry.second.Length2>.01*.01) Out.push_back(Entry.second.Other);
    for (const Vec P:Outline(Source)) Out.push_back(P);
    const auto Round=[](double D){return std::round(D*1000.)*.001;};
    for (Vec& P:Out) P={Round(P.X),Round(P.Y),Round(P.Z)};
    return Out;
}
}
