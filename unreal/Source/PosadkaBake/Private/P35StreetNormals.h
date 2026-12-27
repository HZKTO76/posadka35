// Сглаживание отдельных штампованных деталей улицы при запекании P35M.
// Сохраняем исходные позиции, разрывы UV и маски материалов.
#pragma once

#include "P35Mesh.h"
#include <algorithm>
#include <array>
#include <map>
#include <string_view>
#include <utility>

namespace PosadkaBake::StreetNormals
{
struct Vec
{
    double X,Y,Z;
    Vec operator+(Vec V) const { return {X+V.X,Y+V.Y,Z+V.Z}; }
    Vec operator-(Vec V) const { return {X-V.X,Y-V.Y,Z-V.Z}; }
    Vec operator*(double D) const { return {X*D,Y*D,Z*D}; }
    double Dot(Vec V) const { return X*V.X+Y*V.Y+Z*V.Z; }
    Vec Cross(Vec V) const { return {Y*V.Z-Z*V.Y,Z*V.X-X*V.Z,X*V.Y-Y*V.X}; }
    double Length() const { return std::sqrt(Dot(*this)); }
    Vec Unit() const { return *this*(1./std::max(1.e-10,Length())); }
};
inline Vec Read(const float* P) { return {P[0],P[1],P[2]}; }

enum class Shape { Skip, Ring, Lip, Housing, Lens, Dish };

// В одной секции со светильниками встречаются и крупные плоские стены.
// Сначала отбираем только характерные сечения, затем проверяем весь остров.
inline Shape Candidate(bool City,uint32_t Material,const FVertex& A,const FVertex& B,const FVertex& C)
{
    if (std::memcmp(A.Normal,B.Normal,sizeof(A.Normal)) ||
        std::memcmp(A.Normal,C.Normal,sizeof(A.Normal))) return Shape::Skip;
    const double Z=A.Normal[2];
    const auto [Low,High]=std::minmax({A.Position[2],B.Position[2],C.Position[2]});
    const double H=High-Low;
    if (City) return std::abs(Z)<.33 && H>19. && H<33. ? Shape::Dish : Shape::Skip;
    if (Material==72) return Z<-.7 && H<8. ? Shape::Lens : Shape::Skip;
    if (Material==71) return Z==0. && std::abs(H-7.1)<.05 ? Shape::Ring : Shape::Skip;
    if (Z==0. && std::abs(H-2.7)<.05) return Shape::Lip;
    if ((std::abs(Z)<.001 && std::abs(H-4.6)<.05) ||
        (Z>.24 && Z<.4 && H>4.4 && H<14.)) return Shape::Housing;
    return Shape::Skip;
}

using XYZ=std::array<float,3>;
struct Face
{
    uint32_t Vertex[3],Point[3];
    Shape Kind;
    bool Seen=false;
};
struct Joint
{
    std::vector<uint32_t> Faces;
    Vec Normal{},Position{};
};

// Возвращаемая секция заимствует индексы исходной секции и, только если
// произошла замена нормалей, вершины из Buffer. Буфер живёт до AddSection.
using Edge=std::pair<XYZ,XYZ>;
inline Edge Key(const FVertex& A,const FVertex& B)
{
    XYZ P{A.Position[0],A.Position[1],A.Position[2]},Q{B.Position[0],B.Position[1],B.Position[2]};
    return P<Q ? Edge{P,Q} : Edge{Q,P};
}

inline FSection Build(std::string_view Name,const FSection& S,std::vector<FVertex>& Buffer,
                      std::map<Edge,Vec>* Arcs)
{
    const bool City=Name.starts_with("city_");
    if (City ? S.Material!=66 : !Name.starts_with("detail_") ||
        (S.Material!=66 && S.Material!=71 && S.Material!=72)) return S;
    std::vector<Face> Faces;
    std::vector<Joint> Nodes;
    std::map<std::pair<Shape,XYZ>,uint32_t> Keys;
    std::vector<uint32_t> Uses(S.NumVertices);
    for (uint32_t K=0;K<S.NumIndices;K+=3)
    {
        const uint32_t A=S.IndexAt(K),B=S.IndexAt(K+1),C=S.IndexAt(K+2);
        ++Uses[A]; ++Uses[B]; ++Uses[C];
        const FVertex V[]={S.Vertex(A),S.Vertex(B),S.Vertex(C)};
        const Shape Kind=Candidate(City,S.Material,V[0],V[1],V[2]);
        if (Kind==Shape::Skip) continue;
        Face F{{A,B,C},{},Kind};
        for (int I=0;I<3;++I)
        {
            const auto& P=V[I].Position;
            const auto [It,Inserted]=Keys.emplace(std::make_pair(Kind,XYZ{P[0],P[1],P[2]}),
                                                   uint32_t(Nodes.size()));
            if (Inserted) Nodes.emplace_back();
            F.Point[I]=It->second;
            Nodes[F.Point[I]].Faces.push_back(uint32_t(Faces.size()));
        }
        Faces.push_back(F);
    }
    bool Changed=false;
    std::vector<uint32_t> Island;
    for (uint32_t Start=0;Start<Faces.size();++Start)
    {
        if (Faces[Start].Seen) continue;
        Island.assign(1,Start);
        Faces[Start].Seen=true;
        for (size_t I=0;I<Island.size();++I)
            for (auto P:Faces[Island[I]].Point)
                for (auto J:Nodes[P].Faces)
                    if (!Faces[J].Seen) { Faces[J].Seen=true; Island.push_back(J); }
        const Shape Kind=Faces[Start].Kind;
        const bool Dish=Kind==Shape::Dish,Lens=Kind==Shape::Lens;
        // Чаша из девяти секторов, плафон 4x5 или пояс из двенадцати
        // четырёхугольников. У пояса два независимых замкнутых края.
        if (Island.size()!=(Dish ? 9u : Lens ? 40u : 24u)) continue;
        std::map<std::pair<uint32_t,uint32_t>,int> Edges;
        std::map<uint32_t,uint32_t> Used;
        bool Valid=true;
        for (auto J:Island)
        {
            const auto& F=Faces[J];
            Vec P[3];
            for (int I=0;I<3;++I)
            {
                const auto V=S.Vertex(F.Vertex[I]);
                P[I]=Read(V.Position);
                ++Used[F.Vertex[I]];
                ++Edges[std::minmax(F.Point[I],F.Point[(I+1)%3])];
            }
            // Угол в вершине исключает зависимость от диагонали квада.
            const Vec N=Read(S.Vertex(F.Vertex[0]).Normal);
            for (int I=0;I<3;++I)
            {
                const auto A=P[(I+1)%3]-P[I],B=P[(I+2)%3]-P[I];
                const double Area=A.Cross(B).Length();
                if (Area<1.e-6 || A.Length()>40.) Valid=false;
                auto& Node=Nodes[F.Point[I]];
                Node.Normal=Node.Normal+N*std::atan2(Area,A.Dot(B));
                Node.Position=P[I];
            }
        }
        if (Used.size()!=(Dish ? 27u : Lens ? 80u : 48u)) continue;
        for (const auto& [Index,Count]:Used) if (Uses[Index]!=Count) Valid=false;
        std::map<uint32_t,uint32_t> Boundary;
        for (const auto& [E,Count]:Edges)
        {
            Boundary[E.first]+=Count==1;
            Boundary[E.second]+=Count==1;
            if (Count>2) Valid=false;
        }
        if (!Valid || Boundary.size()!=(Dish ? 10u : Lens ? 30u : 24u)) continue;
        int Outer=0;
        for (const auto& [Index,Count]:Boundary)
        {
            if (Count==2) ++Outer;
            else if (Count || (Dish && Nodes[Index].Faces.size()!=9)) Valid=false;
        }
        if (!Valid || Outer!=(Dish ? 9 : Lens ? 18 : 24)) continue;
        // Общий индекс с соседней деталью или жёсткая складка запрещают
        // изменение всей группы, в том числе у краёв отверстия.
        for (auto J:Island)
        {
            const auto& F=Faces[J];
            Vec P[3],N[3];
            for (int I=0;I<3;++I)
            {
                const auto V=S.Vertex(F.Vertex[I]);
                P[I]=Read(V.Position);
                N[I]=Nodes[F.Point[I]].Normal.Unit();
                if (N[I].Dot(Read(V.Normal))<.82) Valid=false;
            }
            const auto Surface=(P[2]-P[0]).Cross(P[1]-P[0]).Unit();
            for (const auto& V:N) if (V.Dot(Surface)<.5) Valid=false;
        }
        if (!Valid) continue;
        if (Arcs && Kind!=Shape::Ring)
        {
            Vec Center{};
            for (auto [Index,Count]:Boundary)
                if (Count) Center=Center+Nodes[Index].Position;
            Center=Center*(1./Outer);
            for (auto [E,Count]:Edges)
            {
                if (Count!=1) continue;
                auto P=Nodes[E.first].Position,Q=Nodes[E.second].Position;
                XYZ A{float(P.X),float(P.Y),float(P.Z)},B{float(Q.X),float(Q.Y),float(Q.Z)};
                if (A>B) { std::swap(A,B); std::swap(P,Q); }
                const auto Mid=(P+Q)*.5,D=Q-P;
                if (Dish)
                {
                    (*Arcs)[{A,B}]=Center+(Mid-Center)*(1./std::cos(std::acos(-1.)/9.));
                    continue;
                }
                const double Width=std::hypot(D.X,D.Y);
                const Vec Out{-D.Y,D.X,0.};
                // Концевые рёбра плафона уже разбиты на четыре отрезка.
                // Общие дуги обода и стекла считаем в порядке координат,
                // чтобы по разные стороны шва получить одинаковые float.
                double Rise=0.;
                if (std::abs(Width-11.91)<.05) Rise=.82;
                else if (std::abs(Width-12.77)<.05) Rise=.36;
                else if (Kind==Shape::Housing && std::abs(D.Z)>1. && Width>9. && Width<13.)
                    Rise=Width<11. ? .52 : .28;
                if (Rise>0.) (*Arcs)[{A,B}]=Mid+Out*std::copysign(Rise/Width,Out.Dot(Mid-Center));
            }
        }
        if (!Changed)
        {
            Buffer.resize(S.NumVertices);
            std::memcpy(Buffer.data(),S.Vertices,S.NumVertices*sizeof(FVertex));
            Changed=true;
        }
        for (auto J:Island)
        {
            const auto& F=Faces[J];
            for (int I=0;I<3;++I)
            {
                auto& V=Buffer[F.Vertex[I]];
                const auto N=Nodes[F.Point[I]].Normal.Unit();
                V.Normal[0]=float(N.X); V.Normal[1]=float(N.Y); V.Normal[2]=float(N.Z);
            }
        }
    }
    auto Result=S;
    if (Changed) Result.Vertices=reinterpret_cast<const uint8_t*>(Buffer.data());
    return Result;
}

inline FSection Smooth(std::string_view Name,const FSection& S,std::vector<FVertex>& Buffer)
{
    return Build(Name,S,Buffer,nullptr);
}

inline FSection Smooth(std::string_view Name,const FSection& S,std::vector<FVertex>& Buffer,
                       std::vector<uint32_t>& Indices)
{
    std::map<Edge,Vec> Arcs;
    auto R=Build(Name,S,Buffer,&Arcs);
    if (Arcs.empty()) return R;
    Indices.clear();
    Indices.reserve(S.NumIndices+6*Arcs.size());
    int Previous=-1;
    for (uint32_t K=0;K<S.NumIndices;K+=3)
    {
        const uint32_t T[]={S.IndexAt(K),S.IndexAt(K+1),S.IndexAt(K+2)};
        int Cut=-1;
        Vec Point{};
        for (int I=0;I<3;++I)
        {
            const auto It=Arcs.find(Key(Buffer[T[I]],Buffer[T[(I+1)%3]]));
            if (It==Arcs.end()) continue;
            Cut=I;
            Point=It->second;
            break;
        }
        if (Cut<0) { Previous=-1; Indices.insert(Indices.end(),T,T+3); continue; }
        const auto A=T[Cut],B=T[(Cut+1)%3],C=T[(Cut+2)%3],M=uint32_t(Buffer.size());
        const auto& L=Buffer[A];
        const auto& H=Buffer[B];
        const auto N=(Read(L.Normal)+Read(H.Normal)).Unit();
        FVertex V{{float(Point.X),float(Point.Y),float(Point.Z)},
                  {float(N.X),float(N.Y),float(N.Z)},{},{}};
        for (int I=0;I<2;++I) V.UV[I]=.5f*(L.UV[I]+H.UV[I]);
        for (int I=0;I<4;++I) V.Color[I]=uint8_t((int(L.Color[I])+H.Color[I]+1)/2);
        Buffer.push_back(V);
        // У полосы с двумя дугами соединяем новые точки на противоположных
        // рёбрах. Старая диагональ оставила бы поперечную складку в металле.
        if (Previous>=0 && Cut==Previous+1 && S.IndexAt(K-3)==T[0] && S.IndexAt(K-1)==T[1])
        {
            const auto L0=T[0],L1=S.IndexAt(K-2),L2=T[1],L3=T[2],N0=M-1;
            Indices.resize(Indices.size()-6);
            if (Previous==0) Indices.insert(Indices.end(),{L0,N0,M,L0,M,L3,N0,L1,L2,N0,L2,M});
            else Indices.insert(Indices.end(),{L0,L1,N0,L0,N0,M,M,N0,L2,M,L2,L3});
            Previous=-1;
        }
        else
        {
            Indices.insert(Indices.end(),{A,M,C,M,B,C});
            Previous=Cut;
        }
    }
    R.Vertices=reinterpret_cast<const uint8_t*>(Buffer.data());
    R.Indices=reinterpret_cast<const uint8_t*>(Indices.data());
    R.NumVertices=uint32_t(Buffer.size());
    R.NumIndices=uint32_t(Indices.size());
    return R;
}
}
