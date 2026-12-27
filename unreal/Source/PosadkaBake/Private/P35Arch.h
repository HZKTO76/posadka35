// Завальцовку строим прямо по свободным рёбрам выреза крыла перед
// делением на мелкие треугольники. На «Сарае» профиль уже общий.
#pragma once

#include "P35Coachwork.h"
#include <array>
#include <map>
#include <numbers>

namespace PosadkaBake::Arch
{
inline Refinement::WheelArches Detail(int Model)
{
    if (Model<1 || Model>=int(std::size(Coachwork::Profiles))) return {};
    const auto& P=Coachwork::Profiles[Model];
    return {P.FrontHub,P.RearHub};
}

using Index=std::uint32_t;
using Point=std::array<int,3>;
using Edge=std::pair<Point,Point>;
struct Boundary { Index A,B; unsigned Count; };
inline Point Key(const FVertex& V)
{
    const auto [X,Y,Z]=V.Position;
    return {int(std::lround(1000.*X)),int(std::lround(1000.*Y)),int(std::lround(1000.*Z))};
}

// Положение исходной ленты определяется развёрткой. Привязка только
// по радиусу захватила бы и соседние вершины крыла у начала порога.
inline bool OldLip(const FVertex& V,double X)
{
    const double U=V.UV[0],T=V.UV[1],Angle=(std::numbers::pi+.64)*U-.32;
    const double H=std::max(17.5,28.5+35.7*std::sin(Angle))+.4*std::min(1.,(1.-T)*2.);
    return std::abs(V.Position[0]-X-35.7*std::cos(Angle))<.15 && std::abs(V.Position[2]-H)<.15;
}
inline bool Rim(const FVertex& V,double X)
{
    const auto [L,Y,Z]=V.Position;
    const double R=std::hypot(L-X,std::max(0.,Z-28.5));
    // U=1 у торца бампера в цельном кузове для потока.
    return V.UV[0]<.999f && std::abs(Y)>65 && Z<66 && std::abs(R-35.7)<(L>145 ? 2.2 : .45);
}

// Углы исходного выреза имеют разный шаг. Не свариваем независимые
// панели. Наружная грань подворота всегда повторяет своё ребро 1:1.
inline void Hem(FRefinedSection& M,const FVertex& A,const FVertex& B,double Centre)
{
    const Index Start=Index(M.Vertices.size());
    for (auto P:{A,B})
    {
        const auto [X,Y,Z]=P.Position;
        const double T=std::atan2(std::max(0.,Z-28.5),X-Centre);
        const double Sign=Y<0 ? -1. : 1.;
        const double NX=-std::cos(T),NZ=-std::sin(T);
        for (int Row=0;Row<4;++Row)
        {
            constexpr double Inset[]={0,.25,.75,4.5},Depth[]={0,.19,.20,-.18};
            constexpr double Bend[]={.96,.43,-.03,-.09};
            const double Side=Bend[Row],Length=std::sqrt(1.-Side*Side);
            P.Position[0]=float(X+NX*Depth[Row]);
            P.Position[1]=float(Y-Sign*Inset[Row]);
            P.Position[2]=float(Z+NZ*Depth[Row]);
            P.Normal[0]=float(NX*Length);
            P.Normal[1]=float(Sign*Side);
            P.Normal[2]=float(NZ*Length);
            P.UV[0]=float((T+.32)/(std::numbers::pi+.64));
            P.UV[1]=float(1.-Inset[Row]/4.5);
            if (Row==3) P.Color[0]=P.Color[1]=P.Color[2]=13;
            M.Vertices.push_back(P);
        }
    }
    // Наружная кромка в порядке B→A противоположна исходному ребру панели.
    for (Index I=Start;I<Start+3;++I)
        M.Indices.insert(M.Indices.end(),{I+4,I,I+1,I+4,I+1,I+5});
}

inline bool Fit(int Model,std::vector<FSection>& Parts,FRefinedSection& Storage,unsigned* EdgeCount=nullptr)
{
    constexpr unsigned Paint[]={0,17,19,20,21,22,23};
    if (Model<1 || Model>=int(std::size(Paint))) return Model==0;
    const auto& P=Coachwork::Profiles[Model];
    for (auto& S:Parts)
    {
        if (S.Material!=Paint[Model]) continue;
        std::map<Edge,Boundary> Edges;
        std::array<unsigned,4> Removed{};
        std::vector<Index> Kept;
        Kept.reserve(S.NumIndices);
        for (Index I=0;I<S.NumIndices;I+=3)
        {
            const Index Id[]={S.IndexAt(I),S.IndexAt(I+1),S.IndexAt(I+2)};
            const FVertex V[]={S.Vertex(Id[0]),S.Vertex(Id[1]),S.Vertex(Id[2])};
            const auto [X,Y,Z]=V[0].Position;
            const double Hub=X>0 ? P.FrontHub : -P.RearHub;
            if (std::abs(X-Hub)<39 && std::abs(Y)>65 && Z<66 &&
                OldLip(V[0],Hub) && OldLip(V[1],Hub) && OldLip(V[2],Hub))
            {
                ++Removed[(X<0)*2+(Y>0)];
                continue;
            }
            Kept.insert(Kept.end(),Id,Id+3);
            for (int K=0;K<3;++K)
            {
                const int J=(K+1)%3;
                if (!Rim(V[K],Hub) || !Rim(V[J],Hub) || std::max(V[K].Position[2],V[J].Position[2])<17.52) continue;
                const auto A=Key(V[K]),B=Key(V[J]);
                auto& E=Edges[std::minmax(A,B)];
                E.A=Id[K]; E.B=Id[J]; ++E.Count;
            }
        }
        if (Kept.size()==S.NumIndices) continue;
        FRefinedSection Result;
        std::vector<Index> Remap(S.NumVertices,S.NumVertices);
        Result.Vertices.reserve(S.NumVertices);
        for (Index& Id:Kept)
        {
            auto& Next=Remap[Id];
            if (Next==S.NumVertices)
            {
                Next=Index(Result.Vertices.size());
                Result.Vertices.push_back(S.Vertex(Id));
            }
            Id=Next;
        }
        Result.Indices.swap(Kept);
        std::array<unsigned,4> Added{},Ends{};
        std::map<Point,unsigned> Degree;
        for (const auto& [Pair,E]:Edges)
        {
            if (E.Count!=1) continue;
            const auto A=S.Vertex(E.A),B=S.Vertex(E.B);
            const auto [X,Y,Z]=A.Position;
            const int Corner=(X<0)*2+(Y>0);
            if (!Removed[Corner]) continue;
            ++Degree[Pair.first];
            ++Degree[Pair.second];
            ++Added[Corner];
            Hem(Result,A,B,X>0 ? P.FrontHub : -P.RearHub);
        }
        for (const auto& [At,N]:Degree)
        {
            if (N==2) continue;
            if (N!=1 || At[2]!=17500) return false;
            ++Ends[(At[0]<0)*2+(At[1]>0)];
        }
        for (int J=0;J<4;++J)
            if (Removed[J] && ((Removed[J]!=104 && Removed[J]!=112) || Added[J]<25 || Ends[J]!=2)) return false;
        if (EdgeCount) *EdgeCount+=unsigned(Degree.size()-std::count_if(Removed.begin(),Removed.end(),[](auto N){return N>0;}));
        Storage=std::move(Result);
        S=Storage.View(S.Material);
        break;
    }
    return true;
}
}
