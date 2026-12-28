// g++ -std=c++20 -Og -pipe unreal/Tests/TicoNose.cpp -o /tmp/TicoNose
// /tmp/TicoNose unreal/Content/PosadkaData
#include "../Source/PosadkaBake/Private/P35TicoNose.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
using Niva::Point;
using Niva::Vec;
using Bytes=std::vector<std::uint8_t>;
namespace fs=std::filesystem;

struct Fixture
{
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Storage;
    Fixture(const fs::path& Root,int Panel)
    {
        std::ifstream In(Root/"panels"/("klin_"+std::to_string(Panel)+".p35"),std::ios::binary);
        assert(In);
        const Bytes Data(std::istreambuf_iterator<char>(In),{});
        assert(!Parse(Data,Parts));
        assert(RefineBody(Parts,Storage,6.,{}));
        assert(Tico::Build(Panel,Parts,Storage));
    }
    bool Apply(int Panel,int Style) {return TicoNose::Apply(Panel,Style,Parts,Storage);}
    Bytes Snapshot(unsigned Material=0) const
    {
        Bytes B;
        assert(!Parts.empty() && Parts.size()==Storage.size());
        for (std::size_t I=0;I<Parts.size();++I)
        {
            const auto& P=Parts[I];
            const auto V=Storage[I].View(P.Material);
            assert(P.NumVertices && P.NumIndices && P.NumIndices%3==0);
            assert(P.NumVertices==V.NumVertices && P.NumIndices==V.NumIndices);
            assert(P.Vertices==V.Vertices && P.Indices==V.Indices);
            if (Material && Material!=P.Material) continue;
            B.push_back(std::uint8_t(P.Material));
            B.insert(B.end(),V.Vertices,V.Vertices+V.NumVertices*sizeof(FVertex));
            B.insert(B.end(),V.Indices,V.Indices+V.NumIndices*4);
        }
        return B;
    }
    void Validate() const
    {
        for (std::size_t K=0;K<Storage.size();++K)
        {
            const auto Id=Parts[K].Material;
            const auto& M=Storage[K];
            for (const auto& V:M.Vertices)
            {
                const auto [X,Y,Z]=Point(V);
                const auto& N=V.Normal;
                assert(std::isfinite(X+Y+Z+V.UV[0]+V.UV[1]));
                assert(X>148. && X<162. && std::abs(Y)<63.5 && Z>53.9 && Z<69.6);
                assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.0001);
                for (auto U:V.UV) assert(Id==1 ? U<=-12.f : U>=0.f && U<=1.f);
            }
            for (std::size_t J=0;J<M.Indices.size();J+=3)
            {
                const auto V=[&](int I)->const FVertex&{return M.Vertices.at(M.Indices[J+I]);};
                const auto A=Point(V(0));
                const auto Face=(Point(V(2))-A).Cross(Point(V(1))-A);
                assert(Face.Dot(Face)>1.e-14);
                if (Id==3 || Id==5) assert(Face.X>0.);
                for (int I=0;I<3;++I)
                {
                    const auto& N=V(I).Normal;
                    assert(Face.Dot({N[0],N[1],N[2]})>0.);
                }
            }
        }
    }
};

// Измеряем зазор до внешней стороны реальных треугольников, включая
// наклон у верхней кромки фары и загиб в сторону крыла.
struct Projection
{
    struct Triangle {Vec A,B,C; double Y0,Y1,Z0,Z1;};
    std::vector<Triangle> Mesh;
    explicit Projection(const FRefinedSection& M)
    {
        for (std::size_t I=0;I<M.Indices.size();I+=3)
        {
            const auto At=[&](int N){return Point(M.Vertices.at(M.Indices[I+N]));};
            const auto A=At(0),B=At(1),C=At(2);
            Mesh.push_back({A,B-A,C-A,std::min({A.Y,B.Y,C.Y}),std::max({A.Y,B.Y,C.Y}),
                            std::min({A.Z,B.Z,C.Z}),std::max({A.Z,B.Z,C.Z})});
        }
    }
    double Front(Vec P) const
    {
        double X=-1.;
        for (const auto& F:Mesh)
        {
            if (P.Y<F.Y0 || P.Y>F.Y1 || P.Z<F.Z0 || P.Z>F.Z1) continue;
            const auto Q=P-F.A;
            const double D=F.B.Y*F.C.Z-F.C.Y*F.B.Z;
            if (std::abs(D)<1.e-12) continue;
            const double U=(Q.Y*F.C.Z-Q.Z*F.C.Y)/D,V=(F.B.Y*Q.Z-F.B.Z*Q.Y)/D;
            if (U>=-1.e-6 && V>=-1.e-6 && U+V<=1.000001)
                X=std::max(X,F.A.X+U*F.B.X+V*F.C.X);
        }
        return X;
    }
};
unsigned Colour(const FVertex& V)
{
    return (unsigned(V.Color[0])<<16)+(unsigned(V.Color[1])<<8)+V.Color[2];
}
void Optics(const Fixture& F,int S,int Style)
{
    assert(F.Parts.size()==3 && F.Parts[0].Material==1 && F.Parts[1].Material==3 && F.Parts[2].Material==5);
    const auto& Mask=F.Storage[0];
    const auto& Beam=F.Storage[1];
    const auto& Glass=F.Storage[2];
    const Projection Lens(Glass),Body(Mask);
    unsigned Gold=0,Guides=0,Centres=0,Prisms=0;
    for (const auto& V:Mask.Vertices)
    {
        const auto P=Point(V);
        assert(S*P.Y>(Style ? 32.24 : 32.21) && S*P.Y<63.44 && P.Z>55.59 && P.Z<(Style ? 69.38 : 69.4));
        if (Colour(V)==0xd7dcd9)
        {
            assert(Lens.Front(P)-P.X>.12);
            ++Prisms;
        }
        if (Colour(V)==Niva::Amber.RGB)
        {
            assert(S*P.Y>58.7 && S*P.Y<61.3 && Lens.Front(P)-P.X>.45);
            ++Gold;
        }
        if (Colour(V)==TicoNose::Guide.RGB)
        {
            assert(Lens.Front(P)-P.X>.24);
            ++Guides;
        }
    }
    assert(Gold>100 && (Guides>0)==(Style==2));
    assert(Style ? !Prisms : Prisms>=36*4*13);
    for (const auto& V:Beam.Vertices)
    {
        const auto P=Point(V);
        assert(S*P.Y>33. && S*P.Y<56. && Lens.Front(P)-P.X>.29);
        if (std::abs(V.UV[0]-.5f)<.001 && std::abs(V.UV[1]-.5f)<.001)
        {
            assert(std::abs(S*P.Y-44.5)<.01 && std::abs(P.Z-62.52)<.2);
            assert(P.X>155. && P.X<159.);
            ++Centres;
        }
    }
    assert(Centres==1);
    unsigned Lenses=0,Joined=0;
    for (const auto& V:Glass.Vertices)
    {
        const auto P=Point(V);
        const double Offset=P.X-Body.Front(P);
        assert(Offset<4.);
        if (!Style && (V.UV[0]==0.f || V.UV[0]==1.f || V.UV[1]==0.f || V.UV[1]==1.f))
        {
            // По всему контуру серийное стекло замыкается на завальцовке.
            assert(std::abs(Offset)<.001);
            ++Joined;
        }
        else assert(Offset>.018);
        assert(P.Z>55.76 && P.Z<69. && S*P.Y>32.5 && S*P.Y<63.);
        Lenses|=S*P.Y>56.7 ? 2u : 1u;
    }
    assert(Lenses==3);
    if (!Style) assert(Joined>=152);
}
void Grille(const Fixture& F,int Style)
{
    assert(F.Parts.size()==2 && F.Parts[0].Material==17 && F.Parts[1].Material==1);
    unsigned Stripe=0,Emblem=0,Feet=0;
    for (const auto& V:F.Storage[1].Vertices)
    {
        const auto P=Point(V);
        assert(std::abs(P.Y)<32.24);
        const auto At=Tico::Body::EndPoint(false,P.Y,P.Z);
        const double D=P.X-Tico::Slope({At.X,At.Y,At.Z}).X;
        assert(D> -1.24 && D<1.28);
        if (D< -1.15) ++Feet;
        if (Colour(V)==TicoNose::Cherry.RGB) ++Stripe;
        if (Colour(V)==TicoNose::BlueGrey.RGB)
        {
            assert(D>.97 && P.Z>62.1 && P.Z<66.6);
            ++Emblem;
        }
    }
    assert(Feet>=100 && Emblem>80 && (Stripe>0)==(Style==2));
}
void HoodClearance(const fs::path& Root,const Fixture& F)
{
    const Fixture Hood(Root,1);
    assert(Hood.Parts.front().Material==17);
    const Projection Fold(Hood.Storage.front());
    unsigned Checked=0;
    for (const auto& M:F.Storage)
        for (const auto& V:M.Vertices)
        {
            const auto P=Point(V);
            assert(P.Z>=55.6599);
            if (P.Z<67.6 || std::abs(P.Y)>52.6) continue;
            const double X=Fold.Front(P);
            if (X<0.) continue;
            assert(P.X-X>.085);
            ++Checked;
        }
    assert(Checked>100);
}
void Check(const fs::path& Root,int Panel)
{
    Fixture F(Root,Panel);
    const auto Factory=F.Snapshot(),Paint=F.Snapshot(17);
    for (int Id:{-1,0,1,2,3,4,8,14}) assert(!F.Apply(Id,1));
    for (int S:{-1,3}) assert(!F.Apply(Panel,S));
    assert(!F.Apply(Panel==7 ? 5 : 7,1));
    std::swap(F.Parts.front(),F.Parts.back());
    assert(!F.Apply(Panel,2));
    std::swap(F.Parts.front(),F.Parts.back());
    assert(F.Apply(Panel,0) && Factory==F.Snapshot());
    if (Panel!=7)
    {
        F.Validate();
        Optics(F,Panel==5 ? -1 : 1,0);
        HoodClearance(Root,F);
    }
    std::array<Bytes,3> State;
    for (int Style:{1,2,1})
    {
        assert(F.Apply(Panel,Style));
        const auto B=F.Snapshot();
        assert(B!=Factory && Paint==F.Snapshot(17));
        if (!State[Style].empty()) {assert(State[Style]==B); continue;}
        State[Style]=B;
        F.Validate();
        if (Panel==7) Grille(F,Style);
        else Optics(F,Panel==5 ? -1 : 1,Style);
    }
    assert(State[1]!=State[2]);
}
void Symmetry(const fs::path& Root)
{
    Fixture Left(Root,5),Right(Root,6);
    for (int Style:{0,1,2})
    {
        assert(Left.Apply(5,Style) && Right.Apply(6,Style));
        for (std::size_t I=0;I<Left.Storage.size();++I)
        {
            const auto& A=Left.Storage[I].Vertices;
            const auto& B=Right.Storage[I].Vertices;
            assert(A.size()==B.size());
            for (std::size_t J=0;J<A.size();++J)
            {
                const auto L=Point(A[J]),R=Point(B[J]);
                assert(L.X==R.X && L.Y==-R.Y && L.Z==R.Z);
                assert(Colour(A[J])==Colour(B[J]));
            }
        }
    }
}
}
int main(int Argc,char** Argv)
{
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData";
    for (int Panel:{5,6,7}) Check(Root,Panel);
    Symmetry(Root);
    std::cout<<"Tico SX nose OK: grille, lamp seats, reflectors, indicators, lenses and normals\n";
}
