// Дополнительные опоры для складки в TYRE_CONTACT. Хорды исходного
// профиля сохранены, поэтому клеймо и борт остаются на своём месте.
#pragma once
#include "P35FactoryRim.h"
#include "P35TyreShoulder.h"

namespace PosadkaBake::TyreFlex
{
// Один штатный меш и одна ось вращения. Разделяем только отрисовку, чтобы
// при просадке шины WPO не двигал обод, вентиль, колпак и крепёж.
inline bool StockWheelSections(const FSection& Source,bool Steel,FRefinedSection (&Out)[2])
{
    if (Source.Material!=1 || !Source.NumIndices || Source.NumIndices%3) return false;
    const double Flange=Steel ? 19.1 : 22.1;
    double Inner=100.,Outer=0.;
    struct Address { unsigned Part,Index; };
    std::vector<Address> Map;
    Map.reserve(Source.NumVertices);
    for (unsigned I=0;I<Source.NumVertices;++I)
    {
        const auto V=Source.Vertex(I);
        // Цвет, как в FactoryRim::Split. Независимо сверяем шероховатость
        // и отсутствие металла в UV0. На непроверенном профиле не гнём диск.
        const bool Rubber=V.Color[0]<=7 && V.Color[0]==V.Color[1] && V.Color[1]==V.Color[2];
        if (Rubber!=(V.UV[0]<-12.5f && std::abs(V.UV[1]+12.f)<.01f)) return false;
        const double R=FactoryRim::Radius(V);
        if (Rubber) Inner=std::min(Inner,R);
        else Outer=std::max(Outer,R);
        auto& Vertices=Out[Rubber].Vertices;
        Map.push_back({unsigned(Rubber),unsigned(Vertices.size())});
        Vertices.push_back(V);
    }
    if (std::abs(Inner+.2-Flange)>.001 || std::abs(Outer-Flange)>.001) return false;
    for (unsigned I=0;I<Source.NumIndices;I+=3)
    {
        const auto A=Source.IndexAt(I),B=Source.IndexAt(I+1),C=Source.IndexAt(I+2);
        if (A>=Map.size() || B>=Map.size() || C>=Map.size()) return false;
        const auto Part=Map[A].Part;
        if (Map[B].Part!=Part || Map[C].Part!=Part) return false;
        auto& Indices=Out[Part].Indices;
        Indices.push_back(Map[A].Index);
        Indices.push_back(Map[B].Index);
        Indices.push_back(Map[C].Index);
    }
    return !Out[0].Indices.empty() && !Out[1].Indices.empty();
}

// На сменной шине край печати может лежать между двумя опорными кольцами.
// Добавляем на боковину только отсутствующие кольца, иначе при WPO внутренняя
// кромка букв выгибается отдельно от лежащего под ней треугольника.
inline bool SupportTyrePrint(FRefinedSection& Rubber,const FSection& Print)
{
    if (!Print.NumVertices || Rubber.Indices.size()%6) return false;
    const double Side=Print.Vertex(0).Position[1]<0. ? -1. : 1.;
    double Low=100.,High=0.;
    for (unsigned I=0;I<Print.NumVertices;++I)
    {
        const auto V=Print.Vertex(I);
        if (Side*V.Position[1]<7.) return false;
        const double R=FactoryRim::Radius(V);
        Low=std::min(Low,R);
        High=std::max(High,R);
    }
    auto& F=Rubber.Indices;
    auto& V=Rubber.Vertices;
    const auto Count=F.size();
    for (std::size_t I=0;I<Count;I+=6)
    {
        const auto A=F[I],B=F[I+1],C=F[I+2],D=F[I+4];
        if (Side*V[A].Position[1]<7.) continue;
        const double R=FactoryRim::Radius(V[A]),S=FactoryRim::Radius(V[C]);
        for (const auto Edge:{Low,High})
        {
            if (Edge<=R+.001 || Edge>=S-.001) continue;
            // Два треугольника сектора A,B,C и B,D,C. Сохраняем обе диагонали
            // того же направления, что у наложенной поверх них надписи.
            if (std::memcmp(V[B].Position,V[F[I+3]].Position,sizeof(V[B].Position)) ||
                std::memcmp(V[C].Position,V[F[I+5]].Position,sizeof(V[C].Position)) ||
                std::abs(FactoryRim::Radius(V[B])-R)>.001 ||
                std::abs(FactoryRim::Radius(V[D])-S)>.001) return false;
            const double T=(Edge-R)/(S-R);
            const auto Cut=[T](const FVertex& P,const FVertex& Q)
            {
                auto Out=P;
                for (int J=0;J<3;++J)
                {
                    Out.Position[J]=float(std::lerp(P.Position[J],Q.Position[J],T));
                    Out.Normal[J]=float(std::lerp(P.Normal[J],Q.Normal[J],T));
                }
                for (int J=0;J<2;++J) Out.UV[J]=float(std::lerp(P.UV[J],Q.UV[J],T));
                return Out;
            };
            const auto M=std::uint32_t(V.size());
            V.push_back(Cut(V[A],V[C]));
            V.push_back(Cut(V[B],V[D]));
            F[I+2]=F[I+5]=M;
            F[I+4]=M+1;
            F.insert(F.end(),{M,M+1,C,M+1,D,C});
            break;
        }
    }
    return true;
}

inline bool Ring(const FVertex& V,int Side)
{
    const double Y=Side*double(V.Position[1]);
    if (Y<8.3 || V.UV[0]>=-12.5f || std::abs(V.UV[1]+12.f)>.01f) return false;
    constexpr double Height[]={8.3125,8.925,8.75,8.6625};
    constexpr double R13[]={19.7,23.11,23.796,26.148};
    constexpr double R17[]={22.7,24.76,25.236,26.868};
    const double R=std::hypot(double(V.Position[0]),double(V.Position[2]));
    for (int K=0;K<4;++K)
        if (std::abs(Y-Height[K])<.001 &&
            (std::abs(R-R13[K])<.001 || std::abs(R-R17[K])<.001 ||
             (K==0 && std::abs(R-20.728668)<.001))) return true;
    return false;
}

inline bool Build(const FSection& S,int Side,FRefinedSection& Out)
{
    if (Side*Side!=1 || S.NumIndices%3) return false;
    Out={};
    auto& V=Out.Vertices;
    auto& I=Out.Indices;
    V.reserve(S.NumVertices+3600);
    I.reserve(S.NumIndices+14400);
    std::vector<unsigned char> Wall;
    Wall.reserve(S.NumVertices);
    for (std::uint32_t K=0;K<S.NumVertices;++K)
    {
        V.push_back(S.Vertex(K));
        Wall.push_back(Ring(V.back(),Side));
    }
    using Index=std::uint32_t;
    std::unordered_map<std::uint64_t,Index> Mid;
    const auto Half=[&](Index A,Index B)
    {
        const auto Key=(std::uint64_t(std::min(A,B))<<32)|std::max(A,B);
        const auto [It,New]=Mid.emplace(Key,Index(V.size()));
        if (New) V.push_back(Refinement::Middle(V[A],V[B]));
        return It->second;
    };
    const auto Refine=[&](auto& Self,Index A,Index B,Index C,int Level)->void
    {
        if (!Level) { I.insert(I.end(),{A,B,C}); return; }
        const Index X=Half(A,B),Y=Half(B,C),Z=Half(C,A);
        Self(Self,A,X,Z,Level-1);
        Self(Self,B,Y,X,Level-1);
        Self(Self,C,Z,Y,Level-1);
        Self(Self,X,Y,Z,Level-1);
    };
    int Faces=0;
    for (Index K=0;K<S.NumIndices;K+=3)
    {
        Index A=S.IndexAt(K),B=S.IndexAt(K+1),C=S.IndexAt(K+2);
        if (std::max({A,B,C})>=S.NumVertices) return false;
        const int Count=Wall[A]+Wall[B]+Wall[C];
        if (Count==3)
        {
            Refine(Refine,A,B,C,2);
            ++Faces;
        }
        else if (Count==2)
        {
            // На соседней полосе делим только общее ребро. При сжатии
            // протектора по полу не появятся щели на стыке двух сеток.
            if (!Wall[A]) { const Index T=A; A=B; B=C; C=T; }
            else if (!Wall[B]) { const Index T=C; C=B; B=A; A=T; }
            const Index M=Half(A,B),X=Half(A,M),Y=Half(M,B);
            I.insert(I.end(),{A,X,C,X,M,C,M,Y,C,Y,B,C});
        }
        else I.insert(I.end(),{A,B,C});
    }
    if (Faces!=3*48*2) return false;
    AlignShoulder(Out,Side);
    return true;
}
}
