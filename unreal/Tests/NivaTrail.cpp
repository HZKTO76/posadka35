// Без параметров — проверка 21214. Для garage_review: NivaTrail <панели 21214> <выход>.
#include "../Source/PosadkaBake/Private/P35NivaTrail.h"
#include "../Source/Posadka35/PosadkaNivaParts.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaBake;
using Niva::Vec;
using Niva::Point;

void Read(const fs::path& Path,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Data)
{
    std::ifstream In(Path,std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<std::uint8_t> Buffer(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Buffer.data()),Buffer.size()) && !Parse(Buffer,Parts));
    for (auto& S:Parts)
    {
        auto& G=Data.emplace_back();
        G.Vertices.resize(S.NumVertices);
        G.Indices.resize(S.NumIndices);
        std::memcpy(G.Vertices.data(),S.Vertices,sizeof(FVertex)*S.NumVertices);
        std::memcpy(G.Indices.data(),S.Indices,sizeof(std::uint32_t)*S.NumIndices);
        S=G.View(S.Material);
    }
}

void Write(const fs::path& Path,const std::vector<FSection>& Parts)
{
    std::ofstream Out(Path,std::ios::binary);
    const auto Field=[&](std::uint32_t I){Out.write(reinterpret_cast<const char*>(&I),4);};
    Out.write("P35M",4); Field(1); Field(std::uint32_t(Parts.size()));
    for (auto& S:Parts)
    {
        Field(S.Material); Field(S.NumVertices); Field(S.NumIndices);
        Out.write(reinterpret_cast<const char*>(S.Vertices),sizeof(FVertex)*S.NumVertices);
        Out.write(reinterpret_cast<const char*>(S.Indices),sizeof(std::uint32_t)*S.NumIndices);
    }
    assert(Out);
}

void Check(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Data)
{
    const auto Old=Data;
    const auto Base=Parts;
    assert(NivaTrail::Apply(Panel,Parts,Data));
    assert(Parts.size()==Data.size() && Parts.size()>=Base.size());
    std::set<unsigned> Slots;
    std::set<int> Lights,Feet;
    double Low=200.,High=0.,Start=200.,End=-200.;
    bool Contact=false;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& S=Parts[K];
        const auto& G=Data[K];
        assert(Slots.insert(S.Material).second);
        assert(S.NumVertices==G.Vertices.size() && S.NumIndices==G.Indices.size());
        assert(S.Vertices==G.View(S.Material).Vertices && S.Indices==G.View(S.Material).Indices);
        std::size_t First=0,Index=0;
        if (K<Old.size())
        {
            First=Old[K].Vertices.size(); Index=Old[K].Indices.size();
            assert(S.Material==Base[K].Material && S.NumVertices>=First && S.NumIndices>=Index);
            assert(!std::memcmp(G.Vertices.data(),Old[K].Vertices.data(),First*sizeof(FVertex)));
            assert(!std::memcmp(G.Indices.data(),Old[K].Indices.data(),Index*sizeof(std::uint32_t)));
        }
        for (auto J=First;J<G.Vertices.size();++J)
        {
            const auto& V=G.Vertices[J];
            const auto [X,Y,Z]=Point(V);
            Low=std::min(Low,Z); High=std::max(High,Z);
            assert(std::isfinite(X+Y+Z+V.UV[0]+V.UV[1]));
            if (!Panel)
            {
                if (Z>PosadkaNiva::RackBottom)
                {
                    assert(Z<=PosadkaNiva::RackTop && std::abs(Y)<=PosadkaNiva::RackSide);
                    assert(X>=PosadkaNiva::RackRear && X<=PosadkaNiva::RackFront);
                }
                if (S.Material==3) Lights.insert(int(std::lround(Y/22.)));
                if (std::hypot(std::abs(Y)-65.,Z-Niva::Gutter)<.78)
                    Feet.insert(int(std::round((X+132.)/68.))+(Y>0 ? 3 : 0));
                continue;
            }
            assert(S.Material==1 && (Panel%2 ? Y : -Y)>62.);
            if (Z>108.)
            {
                assert(Panel>=12 && X<Niva::Pillar-4. && Z<156.);
                const auto T=(Z-Niva::Belt)/(Niva::Gutter-Niva::Belt);
                assert(std::abs(Y)>Niva::Car::CabinY(X,T)+.12);
            }
            else
            {
                Start=std::min(Start,X); End=std::max(End,X);
                assert(Z>86.65 && Z<94.05);
                const auto D=std::abs(Y)-Niva::Car::Width(X,Z);
                const bool Reflector=std::abs(X)>158. && std::abs(X)<168.;
                assert(D>-.65 && D<(Reflector ? .71 : .65));
                Contact|=D<0.;
            }
        }
        for (auto J=Index;J<G.Indices.size();J+=3)
        {
            const auto* F=G.Indices.data()+J;
            const auto A=Point(G.Vertices.at(F[0]));
            const auto N=(Point(G.Vertices.at(F[2]))-A).Cross(Point(G.Vertices.at(F[1]))-A);
            for (int I=0;I<3;++I)
            {
                const auto* V=G.Vertices[F[I]].Normal;
                const Vec Normal{V[0],V[1],V[2]};
                assert(F[I]>=First && N.Dot(Normal)>0. && std::abs(Normal.Dot(Normal)-1.)<.0001);
            }
        }
    }
    if (Panel==0) assert(Low>157. && High<=189. && High>184. && Lights.size()==5 && Feet.size()==6);
    else if (Panel>=8 && Panel<=13)
    {
        assert(Contact && End>Start+96.);
        if (Panel<10) assert(Start>68.18 && End<170.);
        else if (Panel<12) assert(Start> -41.82 && End<67.82);
        else assert(Start> -170. && End< -42.18 && High>154.);
    }
    else assert(!High && Parts.size()==Base.size());
}
}

int main(int Argc,char** Argv)
{
    assert(Argc==1 || Argc==3);
    if (Argc==3)
    {
        fs::create_directories(Argv[2]);
        fs::copy_file(fs::path(Argv[1])/"lineup.json",fs::path(Argv[2])/"lineup.json",fs::copy_options::overwrite_existing);
    }
    for (int Panel=0;Panel<=14;++Panel)
    {
        std::vector<FRefinedSection> Data;
        std::vector<FSection> Parts;
        const auto File="klassik_"+std::to_string(Panel)+".p35";
        if (Argc==3) Read(fs::path(Argv[1])/File,Parts,Data);
        else
        {
            Niva::Car Donor{false,Panel};
            Donor.Box({Panel==4 ? 106. : 0.,0.,53.},{6.,6.,6.},Niva::Black);
            Data.push_back(std::move(Donor.Out[1]));
            Parts.push_back(Data[0].View(1));
            assert(Niva::Build(false,Panel,Parts,Data));
        }
        Check(Panel,Parts,Data);
        if (Argc==3) Write(fs::path(Argv[2])/File,Parts);
    }
    std::cout<<"21214 trail: 15 panels, six mounts, window guards, lamps and winding OK\n";
}
