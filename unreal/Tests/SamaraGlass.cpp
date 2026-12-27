// c++ -std=c++20 -pipe -Og unreal/Tests/SamaraGlass.cpp -o SamaraGlass && ./SamaraGlass
#include "../Source/PosadkaBake/Private/P35SamaraShell.h"
#include "../Source/PosadkaBake/Private/P35Windscreen.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <numbers>

namespace
{
using namespace PosadkaBake;
using Coachwork::V3;
namespace fs=std::filesystem;

void Blades(const FRefinedSection& Trim,const FRefinedSection& Pane)
{
    // Вертикальный зазор по фактическим треугольникам, включая концы
    // щёток у выгнутых краёв. Проверяем пять участков каждой резинки.
    std::array<double,10> Clearance;
    Clearance.fill(20.);
    for (const auto& V:Trim.Vertices)
    {
        if (V.Color[0]!=2 || V.Color[1]!=3 || V.Color[2]!=3 ||
            !Coachwork::FrontTrim::Match(V,.62,.01)) continue;
        const auto [X,Y,Z]=Vintage::Point(V);
        const double A=std::abs(Y);
        if (A<=2.5 || A>=55. || X<=82. || X>=91. || Z<=97. || Z>=103.) continue;
        const int Band=int(A/11.)+(Y<0. ? 0 : 5);
        for (std::size_t I=0;I<Pane.Indices.size();I+=3)
        {
            const auto At=[&](int J){return Vintage::Point(Pane.Vertices.at(Pane.Indices[I+J]));};
            const auto P=At(0);
            if (P.X<65.) continue;
            const auto B=At(1)-P,C=At(2)-P;
            const double D=B.X*C.Y-C.X*B.Y;
            if (std::abs(D)<1.e-8) continue;
            const double U=((X-P.X)*C.Y-(Y-P.Y)*C.X)/D;
            const double T=((Y-P.Y)*B.X-(X-P.X)*B.Y)/D;
            if (U<0. || T<0. || U+T>1.) continue;
            Clearance[Band]=std::min(Clearance[Band],Z-P.Z-B.Z*U-C.Z*T);
        }
    }
    for (double H:Clearance) assert(H>=0. && H<.05);
}

FRefinedSection Glass(const fs::path& Root,int Id)
{
    const int Source=PosadkaLineup::Cars[Id].Source;
    const std::string Name=std::string(PosadkaFleet::Cabin(Source).Id)+"_0";
    std::ifstream In(Root/"panels"/(Name+".p35"),std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<uint8_t> Bytes(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
    std::vector<FSection> Parts;
    assert(!Parse(Bytes,Parts));
    FRefinedSection Chassis,Arches;
    std::array<FRefinedSection,4> Hubs;
    assert(FactoryBrake::Split(Source,Parts,Chassis,Hubs));
    std::vector<std::vector<FVertex>> Rails;
    Coachwork::SeatRails(Source,Parts,Rails);
    assert(Arch::Fit(Source,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(Source)));
    assert(Coachwork::Dress(Source,Name,Parts,Storage));
    assert(Coachwork::ShapeBody(Source,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(Source,Parts,Storage));
    if (Id!=2) assert(Samara::Build(Id,0,Parts,Storage));
    assert(HeatedGlass::Build(Id,0,PosadkaLineup::Year[Id],Parts,Storage));
    assert(FactoryDetails::Build(Id,0,Parts,Storage));
    assert(Sputniki::Apply(Id,0,Parts,Storage));
    assert(Windscreen::Attach(Id,Parts,Storage));
    assert(SamaraShell::Apply(Id,Parts,Storage));
    const auto Trim=std::find_if(Parts.begin(),Parts.end(),[](const FSection& S){return S.Material==1;});
    assert(Trim!=Parts.end());
    for (std::size_t K=0;K<Parts.size();++K)
        if (Parts[K].Material==2)
        {
            Blades(Storage.at(Trim-Parts.begin()),Storage[K]);
            return std::move(Storage[K]);
        }
    std::abort();
}

void Inspect(int Id,const FRefinedSection& Pane)
{
    std::map<std::pair<unsigned,unsigned>,V3> Edges;
    std::map<double,double> Meridian;
    std::size_t Shared=0;
    double Cosine=1.;
    for (std::size_t I=0;I<Pane.Indices.size();I+=3)
    {
        const auto* Face=Pane.Indices.data()+I;
        const auto At=[&](int K){return Vintage::Point(Pane.Vertices.at(Face[K]));};
        const auto P=At(0);
        if (P.X<0.) continue;
        const auto Cross=(At(2)-P).Cross(At(1)-P);
        const auto L=std::sqrt(Cross.Dot(Cross));
        assert(L>1.e-6);
        const V3 N{Cross.X/L,Cross.Y/L,Cross.Z/L};
        for (int J=0;J<3;++J)
        {
            const auto Edge=std::minmax(Face[J],Face[(J+1)%3]);
            const auto [It,Added]=Edges.emplace(Edge,N);
            if (!Added) { ++Shared; Cosine=std::min(Cosine,It->second.Dot(N)); }
            const auto Q=At(J);
            if (std::abs(Q.Y)<.01) Meridian.emplace(Q.X,Q.Z);
        }
    }
    // Перелом между соседними гранями и впадина относительно хорды
    // длиной 16 см вдоль продольной оси. Полная сетка, а не 4 угла.
    assert(Shared>2400 && Cosine>std::cos(.045));
    assert(Meridian.size()>=24);
    const auto Height=[&](double X)
    {
        const auto R=Meridian.lower_bound(X),L=std::prev(R);
        return std::lerp(L->second,R->second,(X-L->first)/(R->first-L->first));
    };
    double Sag=0.;
    for (auto [X,Z]:Meridian)
        if (X>Meridian.begin()->first+8. && X<Meridian.rbegin()->first-8.)
            Sag=std::max(Sag,.5*(Height(X-8.)+Height(X+8.))-Z);
    assert(Sag<.2);
    std::cout<<Id<<" max bend "<<std::acos(Cosine)*180./std::numbers::pi
             <<" deg, sag "<<10.*Sag<<" mm\n";
}
}

int main(int Argc,char** Argv)
{
    const fs::path Root=Argc>1 ? Argv[1] : "unreal/Content/PosadkaData";
    const auto Nine=Glass(Root,2),Eight=Glass(Root,12);
    Inspect(2,Nine);
    Inspect(12,Eight);
    Inspect(13,Glass(Root,13));
    assert(Nine.Indices==Eight.Indices && Nine.Vertices.size()==Eight.Vertices.size());
    for (std::size_t I=0;I<Nine.Vertices.size();++I)
    {
        if (Nine.Vertices[I].Position[0]<=0.) continue; // Стекло задней боковины у каждого кузова своё.
        const auto D=Vintage::Point(Nine.Vertices[I])-Vintage::Point(Eight.Vertices[I]);
        assert(D.Dot(D)<1.e-6);
    }
}
