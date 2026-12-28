// Из корня проекта, с включёнными assert, без Unreal Editor.
// c++ -std=c++20 -Og -pipe unreal/Tests/PrioraFront.cpp -o /tmp/PrioraFront
// /tmp/PrioraFront unreal/Content/PosadkaData
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <set>

namespace
{
using namespace PosadkaBake;
using Vintage::Point;
using Coachwork::V3;
namespace fs=std::filesystem;
constexpr int Id=PosadkaLineup::Priora;
using Bytes=std::vector<std::uint8_t>;

Bytes Read(const fs::path& Path,std::vector<FSection>& Parts)
{
    std::ifstream Input(Path,std::ios::binary);
    assert(Input);
    Bytes Data(std::istreambuf_iterator<char>(Input),{});
    assert(!Parse(Data,Parts));
    return Data;
}

struct Panel
{
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Mesh;
    const FRefinedSection& Get(unsigned Material) const
    {
        for (std::size_t I=0;I<Parts.size();++I) if (Parts[I].Material==Material) return Mesh[I];
        std::cerr<<"Missing material "<<Material<<'\n';
        std::abort();
    }
    void Views() const
    {
        assert(!Parts.empty() && Mesh.size()==Parts.size());
        for (std::size_t I=0;I<Parts.size();++I)
        {
            const auto& P=Parts[I];
            const auto V=Mesh[I].View(P.Material);
            assert(V.NumIndices && V.NumVertices && V.NumIndices%3==0);
            assert(V.Vertices==P.Vertices && V.Indices==P.Indices &&
                   V.NumVertices==P.NumVertices && V.NumIndices==P.NumIndices);
        }
    }
    Bytes Snapshot() const
    {
        Views();
        Bytes Result;
        for (const auto& P:Parts)
        {
            Result.insert(Result.end(),P.Vertices,P.Vertices+P.NumVertices*sizeof(FVertex));
            Result.insert(Result.end(),P.Indices,P.Indices+P.NumIndices*sizeof(std::uint32_t));
        }
        return Result;
    }
};

// Читаем именно исходные partner*.p35. Цельная машина содержит руль,
// а панели поставляются с уже отделённым рулём и съёмными тормозами.
Panel Build(const fs::path& Root,int Number)
{
    constexpr int Source=PosadkaLineup::Cars[Id].Source;
    const std::string Name=PosadkaFleet::Cabin(Source).Id;
    const auto Path=Number<0 ? Root/"meshes"/(Name+".p35") :
        Root/"panels"/(Name+"_"+std::to_string(Number)+".p35");
    Panel P;
    const auto SourceData=Read(Path,P.Parts);
    Bytes Trimmed;
    if (Number<0)
    {
        std::vector<FSection> Wheel;
        const auto Steering=Read(Root/"meshes"/"saray_steering.p35",Wheel);
        assert(SplitSteering(Source,P.Parts,Wheel,Trimmed));
    }
    FRefinedSection Body,Arches;
    std::array<FRefinedSection,4> Brakes;
    if (!Number) assert(FactoryBrake::Split(Source,P.Parts,Body,Brakes));
    std::vector<std::vector<FVertex>> Seats;
    Coachwork::SeatRails(Source,P.Parts,Seats);
    assert(Arch::Fit(Source,P.Parts,Arches));
    assert(RefineBody(P.Parts,P.Mesh,6.,Arch::Detail(Source)));
    assert(Coachwork::Dress(Source,Path.stem().string(),P.Parts,P.Mesh));
    assert(Coachwork::ShapeBody(Source,P.Mesh));
    Coachwork::MarkGlass(P.Parts,P.Mesh);
    assert(Coachwork::Finish(Source,P.Parts,P.Mesh));
    assert(Lineup::Build(Id,Number,P.Parts,P.Mesh));
    P.Views();
    return P;
}

void Geometry(const Panel& P,int Number)
{
    for (const auto& S:P.Parts)
    {
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            const auto At=[&](unsigned J)
            {
                const auto K=S.IndexAt(I+J);
                assert(K<S.NumVertices);
                return S.Vertex(K);
            };
            const FVertex V[]={At(0),At(1),At(2)};
            const auto A=Point(V[0]);
            const auto N=(Point(V[2])-A).Cross(Point(V[1])-A);
            assert(N.Dot(N)>1.e-18);
            for (unsigned K=0;K<3;++K)
            {
                const auto& D=V[K].Normal;
                assert(std::abs(std::hypot(D[0],D[1],D[2])-1.)<.001);
                assert(N.Dot({D[0],D[1],D[2]})>0.);
                if (S.Material==3 || S.Material==5)
                    for (float U:V[K].UV) assert(U>=0.f && U<=1.f);
                const auto B=Point(V[K]);
                if (Number==5 || Number==6) assert(B.Y*(Number==5 ? -1. : 1.)>42.);
                if (Number!=2) continue;
                assert(B.Z>15. && B.Z<56.2 && std::abs(B.Y)<84.01 && B.X<=216.61);
                // Ближайшая точка всего ребра к оси, в том числе на подвороте.
                const auto E=Point(V[(K+1)%3])-B;
                const double X=B.X-130.6,Z=B.Z-28.08;
                const double T=std::clamp(-(X*E.X+Z*E.Z)/std::max(1.e-18,E.X*E.X+E.Z*E.Z),0.,1.);
                assert(std::hypot(X+T*E.X,Z+T*E.Z)>35.5);
                if (S.Material==18) assert(std::abs(B.X-216.6)<.001);
                if (S.Material==3) assert(std::hypot(std::abs(B.Y)-42.4,B.Z-29.45)<3.35);
            }
        }
    }
}

// Пересечение луча вдоль X с облицовкой. Между самими вершинами
// корпуса и колпака нельзя искать ближайшие пары, шаг сеток различен.
void Lens(const Panel& P,int Side)
{
    const auto& Glass=P.Get(5);
    const auto& Metal=P.Get(1);
    double High=0.,Low=100.,Inner=100.,Outer=0.;
    for (const auto& V:Glass.Vertices)
    {
        const auto Q=Point(V);
        High=std::max(High,Q.Z); Low=std::min(Low,Q.Z);
        Outer=std::max(Outer,Side*Q.Y); Inner=std::min(Inner,Side*Q.Y);
        for (std::size_t I=0;I<Metal.Indices.size();I+=3)
        {
            const auto At=[&](int J){return Point(Metal.Vertices[Metal.Indices[I+J]]);};
            const auto A=At(0),B=At(1),C=At(2);
            if (Q.Y<std::min({A.Y,B.Y,C.Y}) || Q.Y>std::max({A.Y,B.Y,C.Y}) ||
                Q.Z<std::min({A.Z,B.Z,C.Z}) || Q.Z>std::max({A.Z,B.Z,C.Z})) continue;
            const auto E=B-A,F=C-A,H=Q-A;
            const double D=E.Y*F.Z-F.Y*E.Z;
            if (std::abs(D)<1.e-10) continue;
            const double U=(H.Y*F.Z-F.Y*H.Z)/D,W=(E.Y*H.Z-H.Y*E.Z)/D;
            if (U>=0. && W>=0. && U+W<=1.) assert(H.X-U*E.X-W*F.X>.025);
        }
    }
    assert(std::abs(High-76.95)<.25 && std::abs(Low-56.67)<.23);
    assert(std::abs(Inner-43.72)<.3 && std::abs(Outer-79.72)<.25);
    bool Near=false,Far=false;
    for (const auto& V:P.Get(3).Vertices)
    {
        const auto Q=Point(V);
        const double A=std::hypot(Side*Q.Y-67.3,Q.Z-63.85);
        const double B=std::hypot(Side*Q.Y-53.85,Q.Z-62.75);
        assert(A<2.8 || B<1.1);
        Near|=A<.05; Far|=B<.05;
    }
    assert(Near && Far);
}

// По линии стыка шаг сеток разный. Измеряем зазор на фактических
// рёбрах капота, исключая короткие подвороты у двери и фары.
void Joint(const Panel& Hood,const Panel& Wing,int Side)
{
    std::vector<V3> Edge;
    for (const auto& V:Hood.Get(21).Vertices)
        if (V.UV[0]==(Side>0 ? 0.f : 1.f) && V.UV[1]>0.f && Side*V.Position[1]>69.)
            Edge.push_back(Point(V));
    assert(Edge.size()>30);
    std::sort(Edge.begin(),Edge.end(),[](V3 A,V3 B){return A.X<B.X;});
    int Samples=0;
    for (const auto& V:Wing.Get(21).Vertices)
    {
        if (V.UV[1]!=1.f || V.UV[0]>=1.f || V.UV[0]<=.04f || V.Position[2]<77.) continue;
        const auto Q=Point(V);
        const auto Next=std::upper_bound(Edge.begin(),Edge.end(),Q.X,
            [](double X,V3 P){return X<P.X;});
        assert(Next!=Edge.begin() && Next!=Edge.end());
        const auto A=Next[-1],B=*Next;
        const double T=(Q.X-A.X)/(B.X-A.X);
        const double Gap=Side*(Q.Y-std::lerp(A.Y,B.Y,T));
        assert(std::abs(Gap-.24)<.03);
        assert(std::abs(Q.Z-std::lerp(A.Z,B.Z,T))<.13);
        ++Samples;
    }
    assert(Samples>50);
}

using Marks=std::multiset<std::array<float,4>>;
void Lights(const Panel& P,Marks& Out)
{
    for (const auto& S:P.Parts) if (S.Material==3 || S.Material==5 || S.Material==18)
        for (unsigned K=0;K<S.NumVertices;++K)
        {
            const auto V=S.Vertex(K);
            const auto& A=V.Position;
            if (A[0]>165.f) Out.insert({float(S.Material),A[0],A[1],A[2]});
        }
}
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    Marks Stock,Whole;
    Panel Hood;
    for (int N=0;N<15;++N)
    {
        auto P=Build(Root,N);
        if (N==1 || N==8 || N==9) Geometry(P,N);
        if (N==1) Hood=std::move(P);
        if (N==8 || N==9) Joint(Hood,P,N==8 ? -1 : 1);
        if (N!=2 && N!=5 && N!=6 && N!=7) continue;
        Lights(P,Stock);
        if (N==2) assert(!P.Get(18).Vertices.empty() && !P.Get(3).Vertices.empty());
        if (N==7) assert(!P.Get(21).Vertices.empty());
        std::array<Bytes,3> States;
        for (int K:{0,1,2,1})
        {
            if (K) assert(SamaraKits::Apply(Id,N,K,P.Parts,P.Mesh));
            P.Views();
            Geometry(P,N);
            if (N==5 || N==6) Lens(P,N==5 ? -1 : 1);
            if (!States[K].empty()) assert(P.Snapshot()==States[K]);
            else States[K]=P.Snapshot();
        }
        assert(States[0]!=States[1] && States[0]!=States[2] && States[1]!=States[2]);
        assert(!SamaraKits::Apply(Id,N,3,P.Parts,P.Mesh));
        if (N!=2)
        {
            assert(PrioraFront::Apply(N,P.Parts,P.Mesh,0));
            assert(P.Snapshot()==States[0]);
        }
    }
    auto Car=Build(Root,-1);
    Lights(Car,Whole);
    assert(!Stock.empty() && Stock==Whole);
    bool Front=false,Rear=false;
    for (const auto& V:Car.Get(18).Vertices)
    {
        Front|=V.Position[0]>216.f;
        Rear|=V.Position[0]<-190.f;
    }
    assert(Front && Rear);
    std::cout<<"PrioraFront OK: 15 panels, complete shell, optics, fit and 3 styles\n";
}
