// Кромка автомобильного остекления. Собираем профиль по реальному
// проёму каждой панели, не объединяя двери, кузов и крышку багажника.
#pragma once
#include "P35Vintage.h"
#include <array>
#include <map>

namespace PosadkaBake::GlassSeat
{
using Coachwork::V3;
using Index=std::uint32_t;
inline V3 Sum(V3 A,V3 B) { return {A.X+B.X,A.Y+B.Y,A.Z+B.Z}; }
inline V3 Scale(V3 A,double B) { return {A.X*B,A.Y*B,A.Z*B}; }
inline V3 Unit(V3 A) { return Scale(A,1./std::sqrt(std::max(1.e-20,A.Dot(A)))); }
inline V3 Normal(const FVertex& V) { return {V.Normal[0],V.Normal[1],V.Normal[2]}; }
inline void SetNormal(FVertex& V,V3 N)
{
    V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
}

struct Node
{
    V3 P{},N{},Faces{},Adjacent{};
    unsigned Neighbours{};
    Index Prev{},Next{},Start{};
    unsigned In{},Out{};
};

// Профиль от посадочной полки в сторону светового проёма. Размеры в см.
// Внутренняя зелёная полоска — полированный срез, без второго наложенного
// прозрачного полигона. Толщина триплекса учитывается в материале MI_2.
struct Sample { double Width,Lift; Coachwork::FrontTrim::Finish F; };
inline constexpr Sample Lip[]={
    {0.,-.35,{0x020303,.73f,0.f}}, {.03,.06,{0x040505,.58f,0.f}},
    {.19,.27,{0x060707,.48f,0.f}}, {.35,.30,{0x050606,.43f,0.f}},
    {.53,.24,{0x040505,.54f,0.f}}, {.65,.10,{0x020303,.68f,0.f}},
    {.80,.07,{0x020303,.65f,0.f}}, {.87,.105,{0x060b0a,.25f,0.f}},
    {.98,.085,{0x091310,.19f,0.f}}, {1.,-.18,{0x030605,.28f,0.f}}
};

inline void Fit(FRefinedSection& Glass,FRefinedSection& Trim)
{
    // Сварка только для поиска контура. UV, индексы и границы секций
    // остаются прежними, включая стыки после разрезания двери.
    std::map<std::array<int,3>,Index> Weld;
    std::vector<Node> Nodes;
    std::vector<Index> Lookup;
    for (const auto& V:Glass.Vertices)
    {
        const auto P=Vintage::Point(V);
        const auto [It,New]=Weld.try_emplace({int(std::round(P.X*1000.)),int(std::round(P.Y*1000.)),
            int(std::round(P.Z*1000.))},Index(Nodes.size()));
        if (New) Nodes.push_back(Node{P});
        auto& Q=Nodes[It->second];
        Q.N=Sum(Q.N,Normal(V));
        Lookup.push_back(It->second);
    }
    struct Edge { Index A,B; unsigned Count; };
    std::map<std::pair<Index,Index>,Edge> Edges;
    for (std::size_t K=0;K<Glass.Indices.size();K+=3)
    {
        Index Face[3];
        for (int J=0;J<3;++J) Face[J]=Lookup[Glass.Indices[K+J]];
        for (int J=0;J<3;++J)
        {
            const Index A=Face[J],B=Face[(J+1)%3],C=Face[(J+2)%3];
            const V3 X=Unit(Nodes[B].P-Nodes[A].P),Y=Unit(Nodes[C].P-Nodes[A].P);
            const V3 Cross=Y.Cross(X);
            const double Angle=std::atan2(std::sqrt(Cross.Dot(Cross)),X.Dot(Y));
            auto& Q=Nodes[A];
            Q.Faces=Sum(Q.Faces,Scale(Unit(Cross),Angle));
            if (A!=B) ++Edges.try_emplace(std::minmax(A,B),Edge{A,B,0}).first->second.Count;
        }
    }
    for (const auto& Entry:Edges)
    {
        const auto& E=Entry.second;
        auto& A=Nodes[E.A]; auto& B=Nodes[E.B];
        if (E.Count==1)
        {
            A.Next=E.B; ++A.Out;
            B.Prev=E.A; ++B.In;
        }
        // Равные вклады соседей вместо весов по площади. Иначе узкие
        // треугольники у стоек дают ступеньку на отражении длинной лампы.
        A.Adjacent=Sum(A.Adjacent,Unit(B.Faces)); ++A.Neighbours;
        B.Adjacent=Sum(B.Adjacent,Unit(A.Faces)); ++B.Neighbours;
    }
    for (auto& Q:Nodes)
    {
        Q.N=Unit(Q.N);
        V3 F=Unit(Q.Faces);
        if (!Q.In && !Q.Out && Q.Neighbours) F=Unit(Sum(F,Scale(Q.Adjacent,.55/Q.Neighbours)));
        if (Q.N.Dot(F)>.94) Q.N=Unit(Sum(Scale(Q.N,.44),Scale(F,.56)));
    }
    for (std::size_t K=0;K<Lookup.size();++K)
    {
        auto& V=Glass.Vertices[K];
        const auto& Q=Nodes[Lookup[K]];
        if (Normal(V).Dot(Q.N)>.94) SetNormal(V,Q.N);
    }
    constexpr Index Count=Index(std::size(Lip));
    const Index Missing=~Index(0);
    for (auto& Q:Nodes)
    {
        Q.Start=Missing;
        if (Q.In!=1 || Q.Out!=1 || Q.P.Z<77. || Q.N.Dot(Q.N)<.9) continue;
        const auto U=Q.P-Nodes[Q.Prev].P,V=Nodes[Q.Next].P-Q.P;
        const auto A=Unit(U),B=Unit(V);
        if (A.Dot(B)<-.86) continue; // конец разреза, не кромка окна
        const auto I=Unit(Sum(A,B).Cross(Q.N));
        if (I.Dot(I)<.99) continue;
        const bool Side=std::abs(Q.N.Y)>.72;
        const double Bottom=Side ? Coachwork::Step(.6,.94,I.Z) : 0.;
        const double Corner=std::sqrt(std::clamp((1.-A.Dot(B))*.5,0.,1.));
        const double Pitch=std::sqrt(std::min(U.Dot(U),V.Dot(V)));
        // У коротких хорд в углах уменьшаем вылет, чтобы вершины
        // внутренней кромки не поменялись местами на малом радиусе.
        const double Width=std::min((Side ? .96 : .70)+.48*Bottom,.24*Pitch/std::max(.001,Corner));
        const double Height=std::min(1.,Width/.64)*((Side ? 1. : .68)+.45*Bottom);
        Q.Start=Index(Trim.Vertices.size());
        for (Index K=0;K<Count;++K)
        {
            const auto& L=Lip[K];
            const auto& Left=Lip[K ? K-1 : K];
            const auto& Right=Lip[std::min(K+1,Count-1)];
            const auto P=Sum(Q.P,Sum(Scale(Q.N,L.Lift*Height),Scale(I,L.Width*Width)));
            const auto N=Unit(Sum(Scale(Q.N,(Right.Width-Left.Width)*Width),Scale(I,(Left.Lift-Right.Lift)*Height)));
            FVertex R{{float(P.X),float(P.Y),float(P.Z)},{},{},{}};
            SetNormal(R,N);
            Vintage::FinishVertex(R,L.F);
            Trim.Vertices.push_back(R);
        }
    }
    // На вырезах двери после разбиения может остаться хорда намного
    // короче резиновой губы. Если внутренний радиус перегибается, локально
    // сужаем профиль с обеих сторон хорды, не сдвигая контур окна.
    const auto Inverted=[&](Index A,Index B,Index C)
    {
        const auto& X=Trim.Vertices[A]; const auto& Y=Trim.Vertices[B]; const auto& Z=Trim.Vertices[C];
        const auto Cross=(Vintage::Point(Y)-Vintage::Point(X)).Cross(Vintage::Point(Z)-Vintage::Point(X));
        return Cross.Dot(Sum(Normal(X),Sum(Normal(Y),Normal(Z))))>=0.;
    };
    for (int Pass=0;Pass<8;++Pass)
    {
        bool Safe=true;
        for (const auto& Q:Nodes)
        {
            if (Q.Start==Missing || Nodes[Q.Next].Start==Missing) continue;
            const auto& Next=Nodes[Q.Next];
            for (Index J=0;J+1<Count;++J)
            {
                const Index A=Q.Start+J,B=Next.Start+J;
                if (!Inverted(A,B,A+1) && !Inverted(A+1,B,B+1)) continue;
                Safe=false;
                for (const Node* End:{&Q,&Next})
                    for (Index K=0;K<Count;++K)
                    {
                        auto& R=Trim.Vertices[End->Start+K];
                        const auto P=Sum(End->P,Scale(Vintage::Point(R)-End->P,.55));
                        R.Position[0]=float(P.X); R.Position[1]=float(P.Y); R.Position[2]=float(P.Z);
                    }
                break;
            }
        }
        if (Safe) break;
    }
    for (const auto& Q:Nodes)
    {
        if (Q.Start==Missing || Nodes[Q.Next].Start==Missing) continue;
        const auto& Next=Nodes[Q.Next];
        if (Q.N.Dot(Next.N)<.8) continue;
        for (Index J=0;J+1<Count;++J)
        {
            const Index A=Q.Start+J,B=Next.Start+J;
            Trim.Indices.insert(Trim.Indices.end(),{A,B,A+1,A+1,B,B+1});
        }
    }
}

inline bool Apply(std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Storage.size()!=Parts.size()) return false;
    for (std::size_t I=0;I<Parts.size();++I) if (Parts[I].Material==1)
    {
        for (std::size_t J=0;J<Parts.size();++J)
            if (Parts[J].Material==2) Fit(Storage[J],Storage[I]);
        Parts[I]=Storage[I].View(1);
        break;
    }
    return true;
}
}
