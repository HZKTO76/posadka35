// Кубена. Только на известной плоскости срезаем дальние сухие поля.
// Граница с запасом из MI78. Развёртка и единая плоскость сохраняются.
#pragma once
#include "P35Mesh.h"
#include "../../Posadka35/PosadkaKubena.h"
#include "P35KubenaOutline.h"
#include <array>
#include <string_view>

namespace PosadkaBake::Kubena
{
constexpr bool BoundsMatch()
{
    int A=Outline[0][0],B=A,C=Outline[0][1],D=C;
    for (const auto& Point:Outline)
    {
        if (Point[0]<A) A=Point[0];
        if (Point[0]>B) B=Point[0];
        if (Point[1]<C) C=Point[1];
        if (Point[1]>D) D=Point[1];
    }
    return A==PosadkaKubena::Left && B==PosadkaKubena::Right &&
           C==PosadkaKubena::Bottom && D==PosadkaKubena::Top;
}
static_assert(BoundsMatch());

struct Storage
{
    std::array<FVertex,std::size(Outline)> Vertices{};
    std::array<uint32_t,3*std::size(Triangles)> Indices{};
    FSection View() const
    {
        return {167,uint32_t(Vertices.size()),uint32_t(Indices.size()),
                reinterpret_cast<const uint8_t*>(Vertices.data()),reinterpret_cast<const uint8_t*>(Indices.data())};
    }
};

inline bool Split(std::string_view Name,std::vector<FSection>& Sections,Storage& Water)
{
    if (Name!="detail_73" || Sections.size()<2) return false;
    const auto& S=Sections.back();
    if (S.Material!=167 || S.NumVertices!=4 || S.NumIndices!=6) return false;
    // MI167 идёт последней. Если изменился порядок, проверим слоты при новом экспорте.
    for (size_t I=0;I+1<Sections.size();++I)
        if (Sections[I].Material==167) return false;
    for (uint32_t I=0;I<4;++I)
    {
        const auto V=S.Vertex(I);
        if (V.Position[0]!=(I&1 ? PosadkaKubena::X1 : PosadkaKubena::X0) ||
            V.Position[1]!=(I&2 ? PosadkaKubena::Y0 : PosadkaKubena::Y1) ||
            V.Position[2]!=-200.f || V.Normal[2]<.999f ||
            std::memcmp(V.Color,S.Vertex(0).Color,sizeof(V.Color))!=0 ||
            V.UV[0]!=(I&2 ? 1.f : 0.f) || V.UV[1]!=(I&1 ? 1.f : 0.f)) return false;
    }
    constexpr uint32_t Winding[]={0,1,2,1,3,2};
    for (uint32_t I=0;I<6;++I) if (S.IndexAt(I)!=Winding[I]) return false;
    for (size_t I=0;I<Water.Vertices.size();++I)
    {
        auto& V=Water.Vertices[I];
        V=S.Vertex(0);
        const double X=Outline[I][0],Y=Outline[I][1];
        V.Position[0]=float(X);
        V.Position[1]=float(Y);
        V.UV[0]=float((PosadkaKubena::Y1-Y)/(PosadkaKubena::Y1-PosadkaKubena::Y0));
        V.UV[1]=float((X-PosadkaKubena::X0)/(PosadkaKubena::X1-PosadkaKubena::X0));
    }
    size_t Cursor=0;
    for (const auto& Face:Triangles)
        for (auto Id:Face)
        {
            if (Id>=Water.Vertices.size()) return false;
            Water.Indices[Cursor++]=Id;
        }
    Sections.pop_back();
    return true;
}
}
