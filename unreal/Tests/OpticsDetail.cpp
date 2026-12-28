// c++ -std=c++20 -O1 unreal/Tests/OpticsDetail.cpp -o /tmp/OpticsDetail
// /tmp/OpticsDetail unreal/Content/PosadkaData
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35RoofRack.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;

unsigned Inspect(const fs::path& Root,int Id,int Panel)
{
    const int Model=PosadkaLineup::Cars[Id].Source;
    const std::string Name=Model ? PosadkaFleet::Cabin(Model).Id : "saray";
    const auto File=Name+"_"+std::to_string(Panel);
    std::ifstream Input(Root/"panels"/(File+".p35"),std::ios::binary);
    assert(Input);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(Input),{});
    std::vector<FSection> Parts;
    assert(!Parse(Bytes,Parts));
    std::array<FRefinedSection,4> Hubs;
    FRefinedSection Body,Arches,Rack;
    if (Model && !Panel) assert(FactoryBrake::Split(Model,Parts,Body,Hubs));
    std::vector<std::vector<FVertex>> Seats;
    Coachwork::SeatRails(Model,Parts,Seats);
    if (!Model && !Panel) assert(RoofRack::Fit(Parts,Rack));
    if (Model) assert(Arch::Fit(Model,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(Model)));
    assert(Coachwork::Dress(Model,File,Parts,Storage));
    assert(Coachwork::ShapeBody(Model,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(Model,Parts,Storage));
    assert(Lineup::Build(Id,Panel,Parts,Storage));
    const auto Mesh=[&](unsigned Material)->const FRefinedSection&
    {
        for (std::size_t K=0;K<Parts.size();++K) if (Parts[K].Material==Material)
        {
            const auto Current=Storage[K].View(Material);
            assert(Parts[K].Vertices==Current.Vertices && Parts[K].Indices==Current.Indices);
            assert(Parts[K].NumIndices==Current.NumIndices && Parts[K].NumVertices==Current.NumVertices);
            return Storage[K];
        }
        std::abort();
    };
    const auto& M=Mesh(1);
    const auto& Glass=Mesh(5);
    const auto& Bulb=Mesh(Panel ? 3 : 4);
    unsigned Count=0;
    for (int Side:{-1,1})
    {
        if (Panel && Panel!=(Side<0 ? 5 : 6)) continue;
        const int Front=Panel ? 1 : -1;
        const OpticsDetail::Surface Cover(Front,Side,Glass),Light(Front,Side,Bulb);
        // Стекло перед лампой, цоколь за ней. Лучи на двух кольцах
        // проверяют, что фланец и рёбра не закрывают свет ближней фары.
        if (Front>0 && PosadkaLineup::Samara(Id))
        {
            const OpticsDetail::Surface Metal(Front,Side,M);
            const auto P=PosadkaLineup::Layout(Id).Light;
            int Visible=0;
            for (unsigned J=0;J<48;++J)
            {
                const double A=2.*std::numbers::pi*J/48.;
                for (double R:{.63,1.47})
                {
                    const double Y=P.Y+R*std::cos(A),Z=P.Z+R*std::sin(A);
                    const double X=Light.Depth(Y,Z);
                    assert(X>170. && X+.12<Cover.Depth(Y,Z));
                    if (X>Metal.Depth(Y,Z)) ++Visible;
                }
                // Квадратные углы светящегося прямоугольника не должны
                // появиться снова в обход закруглённой части колбы.
                assert(!Light.Depth(P.Y+2.43*std::cos(A),P.Z+2.43*std::sin(A)));
            }
            assert(Visible>=72);
        }
        unsigned EdgeCount=0,RubyCount=0;
        for (const auto& V:M.Vertices)
        {
            const auto P=Vintage::Point(V);
            if (!Cover.Has(P)) continue;
            const auto Is=[&](Coachwork::FrontTrim::Finish F)
            {
                const auto* C=V.Color;
                return F.RGB==((unsigned(C[0])<<16)|(unsigned(C[1])<<8)|C[2]) &&
                    Coachwork::FrontTrim::Match(V,F.Rough,F.Metal);
            };
            const bool Red=Is(OpticsDetail::Scarlet);
            if (!Red && !Is(Front>0 ? OpticsDetail::Edge : OpticsDetail::Steel)) continue;
            const auto Q=Cover.Local(P);
            const double D=Cover.Depth(Q.Y,Q.Z)-Q.X;
            assert(D>.032 && (D<.105 || (Front>0 && std::abs(D-.32)<.001)));
            assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<.001);
            assert(V.Normal[0]*Front>0.);
            if (!Red) ++EdgeCount;
            else
            {
                const auto X=Light.Depth(Q.Y,Q.Z);
                assert(X>120. && Q.X>X);
                ++RubyCount;
            }
        }
        assert(EdgeCount>=64);
        if (Front<0) assert(RubyCount==3*40*4);
        Count+=EdgeCount+RubyCount;
    }
    return Count;
}
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        std::cout<<"id "<<Id<<std::flush;
        for (int Panel:{0,5,6}) std::cout<<" "<<Inspect(Root,Id,Panel)<<std::flush;
        std::cout<<std::endl;
    }
    std::cout<<"24 stock cars, 96 light assemblies OK\n";
}
