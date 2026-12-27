// c++ -std=c++20 -O2 unreal/Tests/Troyka.cpp -o Troyka
// Необязательный аргумент — каталог для выгрузки обработанных P35M.
#include "../Source/PosadkaBake/Private/P35Troyka.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Vertices=std::vector<FRefinedSection>;
struct Source
{
    std::vector<std::uint8_t> Bytes;
    std::vector<FSection> Parts;
    explicit Source(const fs::path& Path)
    {
        std::ifstream File(Path,std::ios::binary);
        assert(File);
        Bytes.assign(std::istreambuf_iterator<char>(File),{});
        assert(!Parse(Bytes,Parts));
    }
};

void Write(const fs::path& File,const std::vector<FSection>& Parts)
{
    fs::create_directories(File.parent_path());
    std::ofstream Out(File,std::ios::binary);
    auto U32=[&](std::uint32_t V){ Out.write(reinterpret_cast<const char*>(&V),4); };
    Out.write("P35M",4);
    U32(1); U32(std::uint32_t(Parts.size()));
    for (const auto& S:Parts)
    {
        U32(S.Material); U32(S.NumVertices); U32(S.NumIndices);
        Out.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
        Out.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*4);
    }
    assert(Out);
}

void Inspect(const fs::path& Data,int Panel,bool Traffic,const fs::path& Dump)
{
    constexpr int Base=1;
    const std::string Key="klassik";
    const std::string Name=Panel<0 ? Key : Key+"_"+std::to_string(Panel);
    Source Body(Data/(Panel<0 ? "meshes" : "panels")/(Name+".p35"));
    auto& P=Body.Parts;
    std::vector<std::uint8_t> Trim;
    FRefinedSection Chassis,Arches;
    std::array<FRefinedSection,4> Hubs;
    if (Panel<0)
    {
        const Source Steering(Data/"meshes"/"saray_steering.p35");
        assert(SplitSteering(Base,P,Steering.Parts,Trim));
    }
    else if (Panel==0)
    {
        assert(FactoryBrake::Split(Base,P,Chassis,Hubs));
    }
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(Base,P,Fitted);
    assert(Arch::Fit(Base,P,Arches));
    Vertices Storage;
    assert(RefineBody(P,Storage,Traffic ? Refinement::LimitCM : 6.,Arch::Detail(Traffic ? 0 : Base)));
    assert(Coachwork::Dress(Base,Name,P,Storage));
    assert(Coachwork::ShapeBody(Base,Storage));
    Coachwork::MarkGlass(P,Storage);
    assert(Coachwork::Finish(Base,P,Storage));
    assert(!Troyka::Build(-2,P,Storage) && !Troyka::Build(15,P,Storage));
    assert(Troyka::Build(Panel,P,Storage));
    assert(P.size()==Storage.size());
    double Front=-300.,Rear=300.;
    unsigned Heads=0,Stops=0,Lenses=0,Guards=0,Needles=0,Fogs=0;
    for (std::size_t I=0;I<P.size();++I)
    {
        const auto& M=Storage[I];
        const auto& Part=P[I];
        assert(Part.NumIndices && Part.NumIndices%3==0 && Part.NumIndices==M.Indices.size());
        assert(Part.NumVertices==M.Vertices.size() && Part.Vertices==M.View(Part.Material).Vertices);
        assert(Part.Indices==M.View(Part.Material).Indices);
        for (const auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=Vintage::Point(V);
            assert(X>=-204.401 && X<=207.201 && std::abs(Y)<100. && Z>=0 && Z<146.);
            Front=std::max(Front,X);
            Rear=std::min(Rear,X);
            const double D=std::hypot(V.Normal[0],V.Normal[1],V.Normal[2]);
            assert(std::abs(D-1.)<1.e-4 || D<1.e-6);
            if (Panel==5 || Panel==6) assert(Y*(Panel==5 ? -1 : 1)>36.);
            if (Part.Material==3 || (Part.Material==5 && X>0.))
            {
                const int K=(Y>0. ? 2 : 0)+(std::abs(Y)>53.);
                const double R=std::hypot(std::abs(Y)-(K%2 ? 61.84 : 45.06),Z-67.);
                assert(R<6.7 && X>193.);
                if (Part.Material==3) Heads|=1u<<K;
                else Lenses|=1u<<K;
            }
            if (Part.Material==4)
            {
                assert(X< -191. && Z>72.13 && Z<78. && std::abs(Y)>40.);
                Stops|=1u<<(Y>0.);
            }
            if (Part.Material==1 && V.Color[0]==226 && V.Color[1]==62 && V.Color[2]==11 &&
                X>44. && X<50. && Z>80. && Z<98.) ++Needles;
            if (Part.Material==1 && std::abs(std::abs(Y)-25.)<5. && Z>54. && Z<60. && X>206.)
                Fogs|=1u<<(Y>0.);
            if (Part.Material==18 && X>0.) assert(Z>38. && Z<51.);
            if (Part.Material==17 && std::abs(X)>182. && std::abs(Y)>65.) assert(Z>24.);
            if (Part.Material==1 && (X>207.19 || X< -204.39))
            {
                assert(std::abs(std::abs(Y)-40.6)<2.55);
                Guards|=1u<<((X>0. ? 2 : 0)+(Y>0.));
            }
        }
        for (std::size_t J=0;J<M.Indices.size();J+=3)
        {
            const auto& A=M.Vertices.at(M.Indices[J]);
            const auto& B=M.Vertices.at(M.Indices[J+1]);
            const auto& C=M.Vertices.at(M.Indices[J+2]);
            const bool Corner=Part.Material==17 && std::abs(A.Position[0])>169. && A.Position[2]<40.;
            if (!Corner && Panel!=2 && Panel!=3 && Panel!=14 && (Panel<5 || Panel>7) &&
                Part.Material!=3 && Part.Material!=4 && Part.Material!=5) continue;
            const auto N=(Vintage::Point(B)-Vintage::Point(A)).Cross(Vintage::Point(C)-Vintage::Point(A));
            for (const auto* T:{A.Normal,B.Normal,C.Normal}) assert(N.Dot({T[0],T[1],T[2]})<0.);
        }
    }
    assert(Heads==(Panel<0 ? 15u : Panel==5 ? 3u : Panel==6 ? 12u : 0u));
    assert(Lenses==Heads);
    assert(Panel<=0 ? Needles>=24 : !Needles);
    assert(Fogs==(Panel<0 || Panel==2 ? 3u : 0u));
    assert(Stops==(Panel<=0 ? 3u : 0u));
    assert(Guards==(Panel<0 ? 15u : Panel==2 ? 12u : Panel==3 ? 3u : 0u));
    if (Panel<0) assert(std::abs(Front-Rear-411.6)<.001);
    if (!Dump.empty()) Write(Dump/(Name+(Traffic ? "_traffic" : "")+".p35"),P);
}
}
int main(int Argc,char** Argv)
{
    const fs::path Root="unreal/Content/PosadkaData";
    const fs::path Dump=Argc>1 ? Argv[1] : "";
    for (int I=-1;I<15;++I) Inspect(Root,I,false,Dump);
    Inspect(Root,-1,true,Dump);
    std::cout<<"2103: 15 panels, drive and traffic, 4 lamps, tail lamps, 4 guards, 4116 mm OK\n";
}
