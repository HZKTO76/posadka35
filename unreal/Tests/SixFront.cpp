// Из корня проекта, с включёнными assert, без Unreal Editor.
// c++ -std=c++20 -Og -pipe unreal/Tests/SixFront.cpp -o /tmp/SixFront
// /tmp/SixFront unreal/Content/PosadkaData
#include "../Source/PosadkaBake/Private/P35SixFront.h"
#include "../Source/PosadkaBake/Private/P35EarlyClassic.h"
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
    assert(HeatedGlass::Build(Id,Number,PosadkaLineup::Year[Id],P.Parts,P.Mesh));
    assert(FactoryDetails::Build(Id,Number,P.Parts,P.Mesh));
    assert(EarlyClassic::Apply(Id,Number,P.Parts,P.Mesh));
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
                if (Number==5 || Number==6) assert(B.Y*(Number==5 ? -1. : 1.)>37.18);
                if (Number==7) assert(std::abs(B.Y)<=37.15 && B.Z>57.99);
                if (Number!=2) continue;
                assert(B.Z>18.7 && B.Z<50.2 && std::abs(B.Y)<86.48 && B.X<214.18);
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
    for (double Y:{45.65,61.59})
    {
        const auto Radius=[&](V3 A){return std::hypot(A.Y-Side*Y,A.Z-67.);};
        const V3 Center{0.,Y*Side,67.};
        assert(Front(Glass,Center)>Front(Shell,Center)+.7);
        assert(Front(Shell,Center)>Front(Lamp,Center)+.18);
        double L=0.,R=0.;
        for (const auto& V:Lamp.Vertices)
        {
            const auto A=Point(V);
            if (Radius(A)>8.) continue;
            L=std::max(L,Radius(A));
            assert(A.X>201. && A.X<205.);
            assert(Front(Glass,A)-A.X>1.46);
        }
        for (const auto& V:Glass.Vertices)
        {
            const auto A=Point(V);
            if (Radius(A)>8.) continue;
            assert(A.X-Front(Shell,A)>.005);
            R=std::max(R,Radius(A));
        }
        assert(std::abs(L-4.77)<.002 && std::abs(R-6.77)<.002);
        // У варианта «Графит» диагональная перекладина лежит между
        // колбой и стеклом, у «Хрусталя» в этой точке видна колба.
        const V3 A{0.,Y*Side+2.1,69.1};
        assert((Front(Shell,A)>Front(Lamp,A))==(Style==2));
    }
    assert(Front(Shell,{0.,Side*62.93,54.77})>204.);
    assert(Front(Shell,{0.,Side*49.28,54.77})>204.);
}

// В каждом из проёмов внутренний пластик и окрашенная
// отбортовка обязаны делить замкнутую линию из одних и тех же рёбер.
void Openings(const Panel& P,int Style)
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
    assert(Loops==(Style==2 ? 3 : 1));
}

void Bumper(const Panel& P,const Panel& Body,int Style)
{
    assert(P.Parts.size()==2 && P.Parts[0].Material==1 && P.Parts[1].Material==17);
    Openings(P,Style);
    double Depth=100.;
    double Corner[]={100.,100.};
    for (const auto& G:P.Mesh) for (const auto& V:G.Vertices)
    {
        const auto A=Point(V);
        if (std::abs(A.Y)<70.) Depth=std::min(Depth,A.Z);
        if (A.X<168.) Corner[A.Y>0.]=std::min(Corner[A.Y>0.],A.Z);
    }
    assert(std::abs(Depth-(Style==1 ? 25.99 : 20.56))<.01);
    for (double Z:Corner) assert(std::abs(Z-18.8)<.01);
    int Points=0;
    for (const auto& V:Body.Get(18).Vertices)
    {
        const auto Q=Point(V);
        if (Q.X<0.) continue;
        for (const auto& G:P.Mesh) assert(Q.X-Front(G,Q)>.47);
        ++Points;
    }
    assert(Points>20);
    // Даже тыльная часть вставки в окне должна оставаться снаружи
    // штатного нижнего листа. Проверяем центр и края всех трёх зон.
    for (int S:{-1,0,1})
    {
        if (S && Style==1) continue;
        for (double U:{-.85,0.,.85}) for (double V:{-.93,0.,.93})
        {
            const double Y=49.8*S+U*(S ? 14. : 24.);
            const double Z=Style==1 ? 32.98+1.7*V : 31.49+(S ? 4. : 5.3)*V;
            const V3 A{0.,Y,Z};
            const double Shell=std::max(Front(Body.Get(17),A),Front(Body.Get(1),A));
            assert(Front(P.Get(1),A)>Shell+.05);
        }
    }
    for (int S:{-1,1})
    {
        assert(Front(P.Get(17),{0.,S*27.9,36.})>207.);
        assert(Front(P.Get(Style==2 ? 1 : 17),{0.,S*46.,30.})>202.);
    }
}

// Координаты и цвет штатных секций поворота и габарита должны
// остаться прежними после замены любой пары круглой оптики.
auto Markers(const Panel& P)
{
    std::vector<std::array<float,6>> Points;
    for (const auto& V:P.Get(1).Vertices)
    {
        const auto* A=V.Position;
        if (A[2]<57.8f) Points.push_back({A[0],A[1],A[2],float(V.Color[0]),float(V.Color[1]),float(V.Color[2])});
    }
    std::sort(Points.begin(),Points.end());
    Points.erase(std::unique(Points.begin(),Points.end()),Points.end());
    return Points;
}

void Check(const fs::path& Root,int Id)
{
    auto Body=Stock(Root,Id,0);
    const auto Number=Body.Snapshot();
    assert(!SixFront::Apply(Id,0,1,Body.Parts,Body.Mesh));
    assert(Body.Snapshot()==Number);
    for (int N:{2,5,6,7})
    {
        auto P=Stock(Root,Id,N);
        const auto Before=P.Snapshot();
        const auto Lower=Markers(P);
        assert(SixFront::Apply(Id,N,0,P.Parts,P.Mesh));
        assert(!SixFront::Apply(9,N,1,P.Parts,P.Mesh));
        assert(!SixFront::Apply(Id,N,3,P.Parts,P.Mesh));
        assert(Before==P.Snapshot());
        std::array<Bytes,3> States;
        for (int K:{1,2,1})
        {
            assert(SixFront::Apply(Id,N,K,P.Parts,P.Mesh));
            const auto State=P.Snapshot();
            if (!States[K].empty()) assert(State==States[K]);
            else States[K]=State;
            Geometry(P,N);
            if (N==2) Bumper(P,Body,K);
            if (N==5 || N==6)
            {
                Lens(P,K,N==5 ? -1 : 1);
                assert(Lower.size()>100 && Lower==Markers(P));
            }
            if (N==7)
            {
                const double H=67.;
                assert(Front(P.Get(1),{0.,0.,H})>(K==1 ? 206. : 202.));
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
    Check(Root,1);
    std::cout<<"SixFront OK: 2106, stock + 2 styles, lamps, plates and wheel clearance\n";
}
