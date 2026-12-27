// Реснички M150. Детали разделяем по общим вершинам, независимо от плотности сетки.
#include "../Source/PosadkaBake/Private/P35Matiz.h"
#include <cassert>
#include <iostream>
#include <map>

namespace
{
using namespace PosadkaBake;
using Niva::Vec;
using Niva::Point;
using Face=std::array<Vec,3>;

struct Bounds
{
    Vec Lo{1.e6,1.e6,1.e6},Hi{-1.e6,-1.e6,-1.e6};
    void Add(Vec P)
    {
        Lo={std::min(Lo.X,P.X),std::min(Lo.Y,P.Y),std::min(Lo.Z,P.Z)};
        Hi={std::max(Hi.X,P.X),std::max(Hi.Y,P.Y),std::max(Hi.Z,P.Z)};
    }
    bool Near(const Bounds& B) const
    {
        return Lo.X<=B.Hi.X && Hi.X>=B.Lo.X && Lo.Y<=B.Hi.Y &&
               Hi.Y>=B.Lo.Y && Lo.Z<=B.Hi.Z && Hi.Z>=B.Lo.Z;
    }
};

struct Triangle
{
    Face P;
    Bounds Box;
    explicit Triangle(Face Points) : P(Points) { for (Vec Q:P) Box.Add(Q); }

    bool Hits(const Triangle& B) const
    {
        if (!Box.Near(B.Box)) return false;
        // Разделяющие оси для граней, пар рёбер и компланарных треугольников.
        const auto Apart=[&](Vec D)
        {
            const auto Span=[&](Face F)
                {return std::minmax({D.Dot(F[0]),D.Dot(F[1]),D.Dot(F[2])});};
            const auto X=Span(P),Y=Span(B.P);
            return X.second<Y.first || Y.second<X.first;
        };
        const auto Edges=[](Face F){return Face{F[1]-F[0],F[2]-F[1],F[0]-F[2]};};
        const auto E=Edges(P),F=Edges(B.P);
        const Vec N=E[0].Cross(E[1]),M=F[0].Cross(F[1]);
        if (Apart(N) || Apart(M)) return false;
        for (Vec U:E) for (Vec V:F) if (Apart(U.Cross(V))) return false;
        for (Vec U:E) if (Apart(U.Cross(N))) return false;
        for (Vec V:F) if (Apart(V.Cross(M))) return false;
        return true;
    }
};

struct Piece
{
    std::vector<Triangle> Faces;
    Bounds Box;
    void Add(const Triangle& T)
    {
        Faces.push_back(T);
        Box.Add(T.Box.Lo);
        Box.Add(T.Box.Hi);
    }
    bool Hits(const Piece& B) const
    {
        if (!Box.Near(B.Box)) return false;
        for (const auto& T:Faces) if (T.Box.Near(B.Box))
            for (const auto& U:B.Faces) if (T.Hits(U)) return true;
        return false;
    }
};

template<class Visit>
void Read(int Panel,int Style,Visit Each)
{
    Matiz::Shell Mesh(Panel);
    Mesh.Generate(Style);
    assert(Mesh.Valid);
    for (const auto& G:Mesh.Out)
        for (std::size_t I=0;I<G.Indices.size();I+=3)
        {
            const auto Vertex=[&](int J)->const FVertex& {return G.Vertices.at(G.Indices[I+J]);};
            const auto& C=Vertex(0).Color;
            Each(Triangle({Point(Vertex(0)),Point(Vertex(1)),Point(Vertex(2))}),
                 C[0]==2 && C[1]==2 && C[2]==4);
        }
}

using Assembly=std::map<std::size_t,Piece>;
Assembly Trim(int Panel,int Style)
{
    std::vector<Triangle> Faces;
    std::map<std::array<double,3>,std::size_t> Seen;
    std::vector<std::size_t> Parent;
    const auto Root=[&](std::size_t I){while (Parent[I]!=I) I=Parent[I]; return I;};
    Read(Panel,Style,[&](const Triangle& T,bool Lash)
    {
        if (!Lash) return;
        const auto I=Faces.size();
        Faces.push_back(T);
        Parent.push_back(I);
        for (Vec P:T.P)
        {
            const auto K=Seen.try_emplace({P.X,P.Y,P.Z},I).first->second;
            const auto A=Root(K),B=Root(I);
            Parent[std::max(A,B)]=std::min(A,B);
        }
    });
    Assembly Parts;
    for (std::size_t I=0;I<Faces.size();++I) Parts[Root(I)].Add(Faces[I]);
    return Parts;
}
}

int main()
{
    using namespace PosadkaMatiz;
    constexpr unsigned Count[]={0,16,15,30,10};
    std::vector<Piece> Layers;
    Bounds Region;
    for (int Style=0;Style<LampCount;++Style)
    {
        const auto Left=Trim(5,Style),Right=Trim(6,Style);
        assert(Left.size()==Right.size());
        const int Type=LashType(Style);
        if (!Type) { assert(Left.empty()); continue; }
        assert(Left.size()==1+Count[Type]);
        for (const auto& [Id,L]:Left)
        {
            const auto& R=Right.at(Id);
            assert(L.Faces.size()==R.Faces.size());
            for (std::size_t I=0;I<L.Faces.size();++I) for (int J=0;J<3;++J)
            {
                const Vec A=L.Faces[I].P[J],B=R.Faces[I].P[(3-J)%3];
                assert(A.X==B.X && A.Y==-B.Y && A.Z==B.Z);
            }
        }
        for (const auto* Side:{&Left,&Right})
        {
            const auto& Band=Side->at(0);
            Piece Lamp;
            Read(Side==&Left ? 5 : 6,LampStyle(DarkLamp(Style),0),
                 [&](const Triangle& T,bool){Lamp.Add(T);});
            assert(Band.Hits(Lamp));
            auto& Layer=Layers.emplace_back();
            for (const auto& [Id,Blade]:*Side)
            {
                if (Id)
                {
                    assert(Blade.Hits(Band) && !Blade.Hits(Lamp));
                    for (const auto& [K,Other]:*Side)
                        if (K>Id) assert(!Blade.Hits(Other));
                }
                for (const auto& T:Blade.Faces) Layer.Add(T);
            }
            Region.Add(Layer.Box.Lo);
            Region.Add(Layer.Box.Hi);
        }
    }
    for (int Panel:{0,1,2,8,9}) for (int Style=0;Style<Variants(Panel);++Style)
    {
        if (Effective(Panel,Style)!=Style) continue;
        Piece Skin;
        Read(Panel,Style,[&](const Triangle& T,bool){if (T.Box.Near(Region)) Skin.Add(T);});
        for (const auto& Layer:Layers) assert(!Skin.Hits(Layer));
    }
    std::cout<<"Matiz M150: mirrored lashes, seating and clearance OK\n";
}
