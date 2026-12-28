// Отдельная проверка сменной оптики Lanos без Unreal Editor.
// c++ -std=c++20 -Og -pipe unreal/Tests/LanosNose.cpp -o /tmp/LanosNose
// /tmp/LanosNose unreal/Content/PosadkaData
#include "../Source/PosadkaBake/Private/P35LanosNose.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35Coachwork.h"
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

struct Panel
{
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Storage;

    explicit Panel(const fs::path& Root,int Part)
    {
        const auto Name="torp_"+std::to_string(Part);
        std::ifstream Input(Root/"panels"/(Name+".p35"),std::ios::binary);
        assert(Input);
        Bytes Source(std::istreambuf_iterator<char>(Input),{});
        assert(!Parse(Source,Parts));
        FRefinedSection Arches;
        std::vector<std::vector<FVertex>> Fitted;
        Coachwork::SeatRails(3,Parts,Fitted);
        assert(Arch::Fit(3,Parts,Arches));
        assert(RefineBody(Parts,Storage,6.,Arch::Detail(3)));
        assert(Coachwork::Dress(3,Name,Parts,Storage));
        assert(Coachwork::ShapeBody(3,Storage));
        Coachwork::MarkGlass(Parts,Storage);
        assert(Coachwork::Finish(3,Parts,Storage));
        assert(Lanos::Build(Part,Parts,Storage));
    }
    const FRefinedSection& Get(unsigned Material) const
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Material) return Storage[I];
        std::abort();
    }
    Bytes Snapshot(unsigned Only=0) const
    {
        Bytes Result;
        assert(!Parts.empty() && Parts.size()==Storage.size());
        for (std::size_t I=0;I<Parts.size();++I)
        {
            const auto& P=Parts[I];
            const auto V=Storage[I].View(P.Material);
            assert(V.NumVertices && V.NumIndices && V.NumIndices%3==0);
            assert(V.Vertices==P.Vertices && V.Indices==P.Indices);
            assert(V.NumVertices==P.NumVertices && V.NumIndices==P.NumIndices);
            if (Only && P.Material!=Only) continue;
            Result.push_back(std::uint8_t(P.Material));
            Result.insert(Result.end(),P.Vertices,P.Vertices+P.NumVertices*sizeof(FVertex));
            Result.insert(Result.end(),P.Indices,P.Indices+P.NumIndices*4);
        }
        return Result;
    }
};

void Normals(const Panel& P)
{
    for (const auto& Part:P.Parts)
    {
        const auto& M=P.Get(Part.Material);
        for (const auto& V:M.Vertices)
        {
            const auto A=Point(V);
            assert(std::isfinite(A.X+A.Y+A.Z) && A.X<201.);
            const auto* N=V.Normal;
            assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.0001);
            for (float U:V.UV) assert(std::isfinite(U) && (Part.Material==1 ? U<=-12.f : U>=0.f && U<=1.f));
        }
        for (std::size_t I=0;I<M.Indices.size();I+=3)
        {
            const auto At=[&](unsigned K)->const FVertex&{return M.Vertices.at(M.Indices[I+K]);};
            const auto A=Point(At(0));
            const auto N=(Point(At(2))-A).Cross(Point(At(1))-A);
            assert(N.Dot(N)>1.e-16);
            for (unsigned K=0;K<3;++K)
            {
                const auto* D=At(K).Normal;
                assert(N.Dot({D[0],D[1],D[2]})>0.);
            }
            if (Part.Material==3 || Part.Material==5)
                assert(N.Dot({1.,std::copysign(.68,A.Y),0.})>0.);
        }
    }
}

// Луч направлен одновременно вперёд и к борту. Это позволяет измерить
// зазор и у наружного поворотника, где стекло огибает крыло.
struct Projection
{
    int Side;
    struct Face { Vec A,B,C; double Left,Right,Down,Up; };
    std::vector<Face> Tris;
    Vec Rotate(Vec P) const
    {
        return {P.X+.68*Side*P.Y,Side*P.Y-.68*P.X,P.Z};
    }
    Projection(int S,const FRefinedSection& M) : Side(S)
    {
        for (std::size_t I=0;I<M.Indices.size();I+=3)
        {
            const auto At=[&](int J){return Rotate(Point(M.Vertices[M.Indices[I+J]]));};
            const auto A=At(0),B=At(1),C=At(2);
            Tris.push_back({A,B-A,C-A,std::min({A.Y,B.Y,C.Y}),std::max({A.Y,B.Y,C.Y}),
                           std::min({A.Z,B.Z,C.Z}),std::max({A.Z,B.Z,C.Z})});
        }
    }
    double Front(Vec P) const
    {
        const auto Q=Rotate(P);
        double X=-100.;
        for (const auto& F:Tris)
        {
            if (Q.Y<F.Left || Q.Y>F.Right || Q.Z<F.Down || Q.Z>F.Up) continue;
            const auto T=Q-F.A;
            const double D=F.B.Y*F.C.Z-F.B.Z*F.C.Y;
            if (std::abs(D)<1.e-12) continue;
            const double U=(T.Y*F.C.Z-T.Z*F.C.Y)/D,V=(T.Z*F.B.Y-T.Y*F.B.Z)/D;
            if (U>=-1.e-6 && V>=-1.e-6 && U+V<=1.000001)
                X=std::max(X,F.A.X+U*F.B.X+V*F.C.X);
        }
        return X;
    }
};

void Optics(const Panel& P,int S,int Style,const Projection& Face,const Projection& Wing)
{
    assert(P.Parts.size()==3 && P.Parts[0].Material==1 && P.Parts[1].Material==3 && P.Parts[2].Material==5);
    const auto& M=P.Get(1);
    const auto& Beams=P.Get(3);
    const auto& Glass=P.Get(5);
    const Projection Lens(S,Glass),Housing(S,M);
    unsigned Amber=0,Guide=0,Seats=0,Prisms=0;
    double Low=100.,High=0.;
    for (const auto& V:M.Vertices)
    {
        const auto A=Point(V);
        assert(A.Y*S>33.2 && A.Y*S<81. && A.Z>53.1 && A.Z<69.86);
        const unsigned Colour=(unsigned(V.Color[0])<<16)+(unsigned(V.Color[1])<<8)+V.Color[2];
        if (Colour==LanosNose::Seat.RGB)
        {
            const double Gap=std::max(Face.Front(A),Wing.Front(A))-Face.Rotate(A).X;
            assert(Gap>.01 && Gap<.246);
            ++Seats;
        }
        if (Colour==Niva::Amber.RGB)
        {
            Low=std::min(Low,A.Y*S);
            High=std::max(High,A.Y*S);
            assert(Lens.Front(A)-Lens.Rotate(A).X>(Style ? .65 : .32));
            ++Amber;
        }
        if (Colour==0xc3c8c7)
        {
            assert(Lens.Front(A)-Lens.Rotate(A).X>.12);
            ++Prisms;
        }
        if (Colour==LanosNose::Guide.RGB) ++Guide;
    }
    // У штатного фонаря оранжевая секция огибает крыло,
    // у прозрачных вариантов янтарной остаётся только лампа.
    if (Style) assert(Low>65. && High<71. && !Prisms);
    else assert(Low>61. && Low<62. && High>77. && High<78. && Prisms==20*5*29);
    assert(Seats>=96 && Amber>100 && (Guide>0)==(Style==2));
    unsigned Centres=0;
    for (const auto& V:Beams.Vertices)
    {
        const auto A=Point(V);
        assert(A.X>185. && A.X<193. && A.Y*S>39. && A.Y*S<59.);
        assert(Lens.Front(A)-Lens.Rotate(A).X>.39);
        if (std::abs(V.UV[0]-.5f)<.001 && std::abs(V.UV[1]-.5f)<.001)
        {
            const bool Main=A.Y*S<50.;
            assert(std::abs(A.Y*S-(Main ? 44.4 : 55.5))<.21);
            assert(std::abs(A.Z-(Main ? 60.68 : 61.84))<.03);
            Centres|=Main ? 1u : 2u;
        }
    }
    assert(Centres==3);
    for (const auto& V:Glass.Vertices)
    {
        const auto A=Point(V);
        assert(Lens.Rotate(A).X-Housing.Front(A)>.018);
    }
    // Сходимость на переходе от торца к крылу с выносом 2.5 см.
    double L=0.,R=1.;
    for (int K=0;K<35;++K)
    {
        const double T=.5*(L+R);
        if (S*LanosNose::Nose::Beam(S,T,0.,0.).Y<68.) L=T;
        else R=T;
    }
    const auto D=LanosNose::Nose::Beam(S,L,0.,2.5)-LanosNose::Nose::Beam(S,R,0.,2.5);
    assert(D.Dot(D)<1.e-10);
}

void Check(const fs::path& Root,int Number)
{
    Panel P(Root,Number);
    const auto Factory=P.Snapshot(),Paint=P.Snapshot(17);
    for (int Invalid:{-1,3}) assert(!LanosNose::Apply(Number,Invalid,P.Parts,P.Storage));
    for (int Other:{0,2,4,8,14}) assert(!LanosNose::Apply(Other,1,P.Parts,P.Storage));
    assert(LanosNose::Apply(Number,0,P.Parts,P.Storage));
    assert(P.Snapshot()==Factory);
    if (Number!=7)
    {
        Normals(P);
        const int S=Number==5 ? -1 : 1;
        const Panel Base(Root,7),Wing(Root,Number+3);
        Optics(P,S,0,Projection(S,Base.Get(17)),Projection(S,Wing.Get(17)));
    }
    std::array<Bytes,3> States;
    for (int Style:{1,2,1})
    {
        assert(LanosNose::Apply(Number,Style,P.Parts,P.Storage));
        const auto T=P.Snapshot();
        assert(T!=Factory);
        if (!States[Style].empty()) {assert(States[Style]==T); continue;}
        States[Style]=T;
        Normals(P);
        if (Number==7)
        {
            assert(P.Parts.size()==2 && P.Parts[0].Material==17 && P.Parts[1].Material==1);
            assert(!Paint.empty() && Paint==P.Snapshot(17));
            unsigned Cells=0,Red=0,Seats=0;
            for (const auto& V:P.Get(1).Vertices)
            {
                const auto A=Point(V);
                assert(std::abs(A.Y)<32.1 && A.Z>54.5 && A.Z<69.5);
                const double Gap=A.X-Lanos::Shell::Mask(false,A.Y,A.Z).X;
                if (V.Color[0]==4 && V.Color[1]==4 && V.Color[2]==5)
                {
                    assert(std::abs(Gap+.1)<.001);
                    ++Seats;
                }
                else assert(Gap>.025 && Gap<2.22);
                Cells|=A.Y< -14. ? 1u : A.Y>14. ? 4u : 2u;
                Red+=V.Color[0]==154 && V.Color[1]==6 && V.Color[2]==3;
            }
            assert(Cells==7 && Seats>=240 && (Red>0)==(Style==2));
        }
        else
        {
            const int S=Number==5 ? -1 : 1;
            const Panel Base(Root,7),Wing(Root,Number+3);
            Optics(P,S,Style,Projection(S,Base.Get(17)),Projection(S,Wing.Get(17)));
        }
    }
    assert(States[1]!=States[2]);
}
}
int main(int Argc,char** Argv)
{
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData";
    for (int Part:{5,6,7}) Check(Root,Part);
    std::cout<<"LanosNose OK: T100 lenses, indicators, grille, mounting and section views\n";
}
