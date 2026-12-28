// Восстановление блика на выпуклой эмали «Орбиты» при запекании P35M.
#pragma once
#include "P35FactoryRim.h"
#include <string_view>

namespace PosadkaBake::OrbitRim
{
inline bool Prepare(std::string_view Name,std::vector<FSection>& Parts,FRefinedSection& Out)
{
    constexpr std::string_view Prefix="mod_rims_14_";
    if (!Name.starts_with(Prefix)) return true;
    Name.remove_prefix(Prefix.size());
    if (Name.starts_with("s1_") || Name.starts_with("s2_") || Name.starts_with("s3_")) Name.remove_prefix(3);
    const int Side=Name=="l" ? -1 : Name=="r" ? 1 : 0;
    if (!Side || Parts.size()!=3 || Parts[0].Material!=45 || Parts[1].Material!=46) return true;
    const auto& S=Parts[0];
    if (!S.Vertices || !S.Indices || !S.NumVertices || !S.NumIndices) return false;

    // Кромка окон выступает на 2 мм за расчётный радиус диска.
    double R=0.;
    for (unsigned I=0;I<S.NumVertices;++I) R=std::max(R,FactoryRim::Radius(S.Vertex(I))-.2);
    if (R<=0.) return false;
    const double K=1.9/(R*R);
    FRefinedSection Next;
    Next.Vertices.resize(S.NumVertices);
    std::memcpy(Next.Vertices.data(),S.Vertices,S.NumVertices*sizeof(FVertex));
    unsigned Dome=0;
    bool Changed=false;
    for (auto& V:Next.Vertices)
    {
        const double X=V.Position[0],Z=V.Position[2],R2=X*X+Z*Z;
        // Параболоид H=8.1−K·r². Выбираем по самой поверхности, чтобы
        // сохранить жёсткие грани вентиляционных окон, ступицы и ободка.
        if (std::abs(Side*V.Position[1]-(8.1-K*R2))>.001) continue;
        ++Dome;
        const double L=std::sqrt(1.+4.*K*K*R2);
        const float N[]={float(2.*K*X/L),float(Side/L),float(2.*K*Z/L)};
        if (std::memcmp(V.Normal,N,sizeof(N))==0) continue;
        std::memcpy(V.Normal,N,sizeof(N));
        Changed=true;
    }
    // У исходного щитка восемь полос по 64 сектора с раздельными
    // вершинами треугольников. Иную версию сетки не перезаписываем.
    if (!Changed || Dome!=8*64*6) return true;
    Next.Indices.resize(S.NumIndices);
    std::memcpy(Next.Indices.data(),S.Indices,S.NumIndices*sizeof(std::uint32_t));
    Out=std::move(Next);
    Parts[0]=Out.View(45);
    return true;
}
}
