// Из корня проекта, с включёнными assert, без Unreal Editor.
// c++ -std=c++20 -Og -pipe unreal/Tests/ClassicFrontKit.cpp -o /tmp/ClassicFrontKit
// /tmp/ClassicFrontKit unreal/Content/PosadkaData
#include "../Source/PosadkaBake/Private/P35ClassicFrontKit.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>

namespace
{
using namespace PosadkaBake;
using Vintage::Point;
using Coachwork::V3;
namespace fs=std::filesystem;
using Bytes=std::vector<std::uint8_t>;

struct Panel
{
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Mesh;
    const FRefinedSection& Get(unsigned Material) const
    {
        for (std::size_t I=0;I<Parts.size();++I) if (Parts[I].Material==Material) return Mesh[I];
        std::abort();
    }
    Bytes Snapshot() const
    {
        assert(!Parts.empty() && Mesh.size()==Parts.size());
        Bytes Out;
        for (std::size_t I=0;I<Parts.size();++I)
        {
            const auto& P=Parts[I];
            const auto V=Mesh[I].View(P.Material);
            assert(V.NumIndices && V.NumVertices && V.NumIndices%3==0);
            assert(V.Vertices==P.Vertices && V.Indices==P.Indices &&
                V.NumVertices==P.NumVertices && V.NumIndices==P.NumIndices);
            Out.insert(Out.end(),P.Vertices,P.Vertices+P.NumVertices*sizeof(FVertex));
            Out.insert(Out.end(),P.Indices,P.Indices+P.NumIndices*sizeof(std::uint32_t));
        }
        return Out;
    }
};

Panel Stock(const fs::path& Root,int Id,int Number)
{
    const auto File=Root/"panels"/("klassik_"+std::to_string(Number)+".p35");
    std::ifstream Input(File,std::ios::binary);
    assert(Input);
    Bytes Data(std::istreambuf_iterator<char>(Input),{});
    Panel P;
    assert(!Parse(Data,P.Parts));
    FRefinedSection Body,Arches;
    std::array<FRefinedSection,4> Brakes;
    if (!Number) assert(FactoryBrake::Split(1,P.Parts,Body,Brakes));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(1,P.Parts,Fitted);
    assert(Arch::Fit(1,P.Parts,Arches));
    assert(RefineBody(P.Parts,P.Mesh,6.,Arch::Detail(1)));
    assert(Coachwork::Dress(1,File.stem().string(),P.Parts,P.Mesh));
    assert(Coachwork::ShapeBody(1,P.Mesh));
    Coachwork::MarkGlass(P.Parts,P.Mesh);
    assert(Coachwork::Finish(1,P.Parts,P.Mesh));
    assert(Vintage::Build(Id,Number,P.Parts,P.Mesh));
    assert(HeatedGlass::Build(Id,Number,PosadkaLineup::Year[Id],P.Parts,P.Mesh));
    assert(FactoryDetails::Build(Id,Number,P.Parts,P.Mesh));
    assert(ClassicSedans::Apply(Id,Number,P.Parts,P.Mesh));
    return P;
}

void Geometry(const Panel& P,int Number)
{
    for (const auto& S:P.Parts)
    {
        const auto Vertex=[&](unsigned J)
        {
            const auto K=S.IndexAt(J);
            assert(K<S.NumVertices);
            return S.Vertex(K);
        };
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            const FVertex V[]={Vertex(I),Vertex(I+1),Vertex(I+2)};
            const auto A=Point(V[0]);
            const auto N=(Point(V[2])-A).Cross(Point(V[1])-A);
            assert(N.Dot(N)>=1.e-16);
            for (unsigned J=0;J<3;++J)
            {
                const auto& D=V[J].Normal;
                assert(std::abs(std::hypot(D[0],D[1],D[2])-1.)<.001);
                assert(N.Dot({D[0],D[1],D[2]})>0.);
                for (float U:V[J].UV)
                    assert(std::isfinite(U) && (S.Material==1 || (U>=0.f && U<=1.f)));
                const auto B=Point(V[J]);
                if (Number==5 || Number==6) assert(B.Y*(Number==5 ? -1. : 1.)>37.55);
                if (Number==7) assert(std::abs(B.Y)<=37.51 && B.Z>54.9);
                if (Number!=2) continue;
                assert(B.Z>16.7 && B.Z<51.7 && std::abs(B.Y)<86.1 && B.X<214.46);
                // Просвет над колесом по всему ребру каждого треугольника.
                const auto E=Point(V[(J+1)%3])-B;
                const double X=B.X-Arch::Detail(1).Front,Z=B.Z-28.48;
                const double T=std::clamp(-(X*E.X+Z*E.Z)/std::max(1.e-18,E.X*E.X+E.Z*E.Z),0.,1.);
                assert(std::hypot(X+T*E.X,Z+T*E.Z)>35.7);
            }
        }
    }
}

// Ближайшая наружная поверхность под колпаком или под табличкой
// номера. Выбор по одним вершинам даёт ошибку на наклонных гранях.
double Front(const FRefinedSection& M,V3 Q)
{
    double X=-100.;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int J){return Point(M.Vertices[M.Indices[I+J]]);};
        const auto A=At(0),B=At(1),C=At(2);
        if (Q.Y<std::min({A.Y,B.Y,C.Y}) || Q.Y>std::max({A.Y,B.Y,C.Y}) ||
            Q.Z<std::min({A.Z,B.Z,C.Z}) || Q.Z>std::max({A.Z,B.Z,C.Z})) continue;
        const auto E=B-A,F=C-A,H=Q-A;
        const double D=E.Y*F.Z-F.Y*E.Z;
        if (std::abs(D)<1.e-10) continue;
        const double U=(H.Y*F.Z-F.Y*H.Z)/D,V=(E.Y*H.Z-H.Y*E.Z)/D;
        if (U>=-.00001 && V>=-.00001 && U+V<=1.00001) X=std::max(X,A.X+U*E.X+V*F.X);
    }
    return X;
}

void Lens(const Panel& P,int Style,int Side)
{
    const auto& Glass=P.Get(5);
    const auto& Shell=P.Get(1);
    const auto& Lamp=P.Get(3);
    double Radius=0.;
    for (const auto& V:Lamp.Vertices)
    {
        const auto A=Point(V);
        const double R=std::abs(Side*A.Y-50.83);
        Radius=std::max(R,Radius);
        assert(A.X>201. && A.X<209. && std::abs(A.Z-66.9)<5.4);
        assert(Front(Glass,A)-A.X>.27);
    }
    assert(std::abs(Radius-(Style==1 ? 8.56 : 4.09))<.01);
    for (const auto& V:Glass.Vertices)
    {
        const auto A=Point(V);
        assert(A.Y*Side>38.5 && A.Y*Side<70.3 && A.Z>58.4 && A.Z<75.4);
        assert(A.X-Front(Shell,A)>.01);
    }
    // За прозрачным указателем расположена колба с янтарным стеклом.
    assert(std::any_of(Shell.Vertices.begin(),Shell.Vertices.end(),[&](const auto& V)
        {return Side*V.Position[1]>64.f && V.Color[0]>240 && V.Color[1]>90 && V.Color[2]<40;}));
}

// В каждом из трёх проёмов внутренний пластик и окрашенная
// отбортовка обязаны делить замкнутую линию из одних и тех же рёбер.
void Openings(const Panel& P)
{
    using Key=std::array<float,3>;
    using Edge=std::pair<Key,Key>;
    std::map<Edge,std::array<unsigned,2>> Uses;
    for (const auto& S:P.Parts)
    {
        const auto At=[&](unsigned I)
        {
            const auto V=S.Vertex(S.IndexAt(I));
            return Key{V.Position[0],V.Position[1],V.Position[2]};
        };
        for (unsigned I=0;I<S.NumIndices;I+=3)
            for (unsigned J=0;J<3;++J)
            {
                const auto A=At(I+J),B=At(I+(J+1)%3);
                if (std::max(A[2],B[2])<39.f && std::abs(A[1])<70.f)
                    ++Uses[std::minmax(A,B)][S.Material==17];
            }
    }
    std::map<Key,std::vector<Key>> Adjacent;
    for (const auto& [Pair,Count]:Uses) if (Count[0] && Count[1])
    {
        assert(Count[0]==1 && Count[1]==1);
        Adjacent[Pair.first].push_back(Pair.second);
        Adjacent[Pair.second].push_back(Pair.first);
    }
    int Loops=0;
    while (!Adjacent.empty())
    {
        std::vector<Key> Work{Adjacent.begin()->first};
        unsigned Length=0;
        while (!Work.empty())
        {
            const auto A=Work.back();
            Work.pop_back();
            auto It=Adjacent.find(A);
            if (It==Adjacent.end()) continue;
            assert(It->second.size()==2);
            Work.insert(Work.end(),It->second.begin(),It->second.end());
            Adjacent.erase(It);
            ++Length;
        }
        assert(Length>=48);
        ++Loops;
    }
    assert(Loops==3);
}

void Bumper(const Panel& P,const Panel& Body,int Style)
{
    assert(P.Parts.size()==2 && P.Parts[0].Material==1 && P.Parts[1].Material==17);
    Openings(P);
    double Depth=100.;
    for (const auto& G:P.Mesh) for (const auto& V:G.Vertices)
        Depth=std::min(Depth,double(V.Position[2]));
    assert(std::abs(Depth-(Style==1 ? 21.25 : 16.8))<.01);
    int Points=0;
    for (const auto& V:Body.Get(18).Vertices)
    {
        const auto Q=Point(V);
        if (Q.X<0.) continue;
        for (const auto& G:P.Mesh) assert(Q.X-Front(G,Q)>.47);
        ++Points;
    }
    assert(Points>20);
    for (int S:{-1,1})
    {
        assert(Front(P.Get(17),{0.,S*27.9,36.})>208.);
        assert(Front(P.Get(1),{0.,S*46.,30.})>202.);
    }
}

void Check(const fs::path& Root,int Id)
{
    auto Body=Stock(Root,Id,0);
    const auto Number=Body.Snapshot();
    assert(!ClassicFrontKit::Apply(Id,0,1,Body.Parts,Body.Mesh));
    assert(Body.Snapshot()==Number);
    for (int N:{2,5,6,7})
    {
        auto P=Stock(Root,Id,N);
        const auto Before=P.Snapshot();
        assert(ClassicFrontKit::Apply(Id,N,0,P.Parts,P.Mesh));
        assert(!ClassicFrontKit::Apply(9,N,1,P.Parts,P.Mesh));
        assert(!ClassicFrontKit::Apply(Id,N,3,P.Parts,P.Mesh));
        assert(Before==P.Snapshot());
        std::array<Bytes,3> States;
        for (int K:{1,2,1})
        {
            assert(ClassicFrontKit::Apply(Id,N,K,P.Parts,P.Mesh));
            const auto State=P.Snapshot();
            if (!States[K].empty()) assert(State==States[K]);
            else States[K]=State;
            Geometry(P,N);
            if (N==2) Bumper(P,Body,K);
            if (N==5 || N==6) Lens(P,K,N==5 ? -1 : 1);
            if (N==7)
            {
                const double H=Id==11 ? 68.3 : 67.1;
                assert(Front(P.Get(1),{0.,0.,H})>(Id==11 ? 206. : 201.));
                assert(P.Parts.size()==1 && P.Parts[0].Material==1);
            }
        }
        assert(States[1]!=Before && States[2]!=Before && States[1]!=States[2]);
    }
}
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    Check(Root,10); Check(Root,11);
    std::cout<<"ClassicFrontKit OK: 2105 and 2107, stock + 2 styles, lamps, plates and wheel clearance\n";
}
