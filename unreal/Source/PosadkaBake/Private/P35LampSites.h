#pragma once
#include "P35StreetNormals.h"

namespace PosadkaBake::StreetNormals
{
// Номера первых треугольников в исходных секциях до Smooth.
struct Site
{
    Vec Center, Axis;
    uint32_t Housing, Lens;
};

inline std::vector<Site> Sites(const FSection& Case,const FSection& Glass)
{
    std::vector<Site> Result;
    if (Case.Material!=66 || Glass.Material!=72) return Result;
    // Каждый четырёхугольник хранит свои вершины, включая швы UV.
    const auto Quads=[](const FSection& S,uint32_t First,uint32_t Count)
    {
        const uint32_t Base=S.IndexAt(First*3);
        if (Base+4*Count>S.NumVertices) return false;
        constexpr uint32_t Pattern[]={0,1,2,0,2,3};
        for (uint32_t I=0;I<Count*6;++I)
            if (S.IndexAt(First*3+I)!=Base+4*(I/6)+Pattern[I%6]) return false;
        return true;
    };
    const auto Point=[](const FSection& S,uint32_t I)
    {
        const auto V=S.Vertex(I);
        return XYZ{V.Position[0],V.Position[1],V.Position[2]};
    };
    std::map<XYZ,uint32_t> Panels;
    for (uint32_t T=0;T+40<=Glass.NumIndices/3;++T)
    {
        const auto I=Glass.IndexAt(3*T);
        if (Glass.Vertex(I).Normal[2]>-.7f || !Quads(Glass,T,20)) continue;
        Panels.emplace(Point(Glass,I),T);
    }
    // Двенадцать вершин по кромке совпадают с обеими сторонами стыка
    // обода. Остальные рёбра плафона разбиты на более мелкие участки.
    constexpr uint32_t Rim[][3]={
        {0,7,101},{3,4,27},{13,12,100},{14,15,32},{19,24,47},{30,35,52},
        {35,44,67},{46,55,72},{51,64,87},{62,75,92},{67,84,108},{78,95,109}};
    for (uint32_t T=0;T+58<=Case.NumIndices/3 && !Panels.empty();++T)
    {
        const auto I=Case.IndexAt(3*T);
        if (I+116>Case.NumVertices || Case.Vertex(I).Normal[2]<.7f) continue;
        const auto Match=Panels.find(Point(Case,I+7));
        if (Match==Panels.end() || !Quads(Case,T,29)) continue;
        const auto J=Glass.IndexAt(3*Match->second);
        bool Fits=true;
        for (const auto& [P,A,B]:Rim)
            if (Point(Glass,J+P)!=Point(Case,I+A) || Point(Case,I+A)!=Point(Case,I+B)) Fits=false;
        if (!Fits) continue;
        Vec Center{};
        const auto At=[&](uint32_t K){return Read(Glass.Vertex(J+K).Position);};
        for (uint32_t K=0;K<80;++K) Center=Center+At(K);
        auto Length=(At(0)+At(13)-At(67)-At(78))*.5;
        Length.Z=0.;
        if (std::abs(Length.Length()-73.2)>.2) continue;
        Result.push_back({Center*(1./80.),Length.Unit(),T,Match->second});
        Panels.erase(Match);
        T+=57;
    }
    return Result;
}
}
