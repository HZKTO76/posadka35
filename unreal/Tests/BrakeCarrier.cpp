// BrakeCarrier <папка готовых колёс RimFittings> <отдельный каталог результата>
#include "../Source/PosadkaBake/Private/P35WheelCarrier.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Index=std::uint32_t;
void Write(const fs::path& File,const std::vector<FSection>& Parts)
{
    std::ofstream Out(File,std::ios::binary);
    auto U32=[&](Index V){ Out.write(reinterpret_cast<const char*>(&V),4); };
    Out.write("P35M",4);
    U32(1); U32(Index(Parts.size()));
    for(const auto& S:Parts)
    {
        U32(S.Material); U32(S.NumVertices); U32(S.NumIndices);
        Out.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
        Out.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*4);
    }
    Out.close();
    assert(Out);
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    const fs::path Source=argv[1],Target=argv[2];
    fs::create_directories(Target);
    if (fs::equivalent(Source,Target)) return 2;
    int WholeCount=0,SplitCount=0,Other=0;
    for (const auto& Entry:fs::directory_iterator(Source))
    {
        const auto File=Entry.path();
        if (File.extension()!=".p35") continue;
        const auto Name=File.stem().string();
        const bool Whole=Name.find("_wheel_")!=Name.npos && !Name.starts_with("saray_");
        const bool Split=Name.starts_with("stock_") && Name.find("_rim")!=Name.npos;
        std::ifstream In(File,std::ios::binary);
        std::vector<std::uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
        std::vector<FSection> Parts;
        if (Parse(Bytes,Parts)) return 2;
        FRefinedSection Hub;
        bool Added=false;
        for (std::size_t J=0;J<Parts.size();++J)
        {
            auto& S=Parts[J];
            if (Whole && J!=0) continue;
            const bool Want=Whole || (Split && J==2);
            const bool Fit=WheelCarrier::Fit(Name,Whole,S,Hub);
            if (Fit!=Want) { std::cerr<<Name<<" section "<<J<<" unexpected carrier\n"; return 1; }
            if (!Fit) continue;
            assert(!Added && !std::memcmp(Hub.Vertices.data(),S.Vertices,S.NumVertices*sizeof(FVertex)));
            assert(!std::memcmp(Hub.Indices.data(),S.Indices,S.NumIndices*sizeof(Index)));
            int Seat=0;
            for (auto I=S.NumVertices;I<Hub.Vertices.size();++I)
            {
                const auto& V=Hub.Vertices[I];
                const double Y=(Name.ends_with('r') ? 1 : -1)*V.Position[1];
                assert(FactoryRim::Radius(V)<5.31 && Y>=-1.19501 && V.Color[3]==255);
                assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<1.e-5);
                if (std::abs(Y+1.195)<.00001) ++Seat;
            }
            assert(Seat>=96);
            S=Hub.View(1);
            FRefinedSection Duplicate;
            assert(!WheelCarrier::Fit(Name,Whole,S,Duplicate));
            Added=true;
        }
        if (Whole) ++WholeCount;
        else if (Split) ++SplitCount;
        else ++Other;
        assert(Added==(Whole||Split));
        Write(Target/File.filename(),Parts);
    }
    std::cout<<"whole "<<WholeCount<<", split "<<SplitCount<<", unchanged "<<Other<<'\n';
    assert(WholeCount==24 && SplitCount==58 && Other>0);
}
