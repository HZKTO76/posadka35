// Export only the replaced MI167. All other sections must keep their source views.
#include "P35StreamFit.h"
#include "P35KharovskStation.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaBake;
void Check(bool Ok)
{
    if (!Ok) throw std::runtime_error("StreamFit regression");
}

bool Same(const FSection& A,const FSection& B)
{
    return A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices &&
           A.Vertices==B.Vertices && A.Indices==B.Indices;
}

void Export(const FSection& S,const std::filesystem::path& Path)
{
    const uint32_t Header[]={1,1,S.Material,S.NumVertices,S.NumIndices};
    std::ofstream Out(Path,std::ios::binary);
    Out.write("P35M",4);
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
    Out.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*sizeof(uint32_t));
    Out.close();
    Check(Out.good());
}

void Run(const std::filesystem::path& Root,const std::filesystem::path& Folder)
{
    int Count=0;
    std::filesystem::create_directories(Folder);
    for (const auto& File:std::filesystem::directory_iterator(Root))
    {
        const auto Name=File.path().stem().string();
        if (!Name.starts_with("detail_") || File.path().extension()!=".p35") continue;
        std::ifstream Input(File.path(),std::ios::binary);
        const std::vector<uint8_t> Raw(std::istreambuf_iterator<char>{Input},{});
        std::vector<FSection> Source;
        Check(!Parse(Raw,Source));
        // The station and a reach of the stream share detail_39.
        // Exercise the same storage lifetime and order as the commandlet.
        KharovskStation::Storage Station;
        if (Name=="detail_39")
        {
            std::ifstream City(Root/"city_39.p35",std::ios::binary);
            const std::vector<uint8_t> Main(std::istreambuf_iterator<char>{City},{});
            Check(KharovskStation::Prepare(Name,Raw,Main,Source,Station));
        }
        StreamFit::Storage Water;
        auto Parts=Source;
        const auto* T=StreamFit::Find(Name);
        if (!T)
        {
            Check(!StreamFit::Prepare(Name,Parts,Water));
            for (const auto& S:Parts) Check(S.Material!=167 || Name=="detail_73");
            continue;
        }
        Check(StreamFit::Prepare(Name,Parts,Water));
        Check(Source.size()==Parts.size());
        for (size_t I=0;I<Source.size();++I)
        {
            if (Source[I].Material!=167)
            {
                Check(Same(Source[I],Parts[I]));
                continue;
            }
            ++Count;
            const auto S=Parts[I];
            Check(S.Material==167 && S.NumVertices==T->VertexCount && S.NumIndices==T->FaceCount*3);
            Export(S,Folder/File.path().filename());
            Check(!StreamFit::Prepare(Name,Parts,Water));
            auto Bad=Source;
            Bad.push_back(Source[I]);
            Check(!StreamFit::Prepare(Name,Bad,Water));
            Bad=Source;
            --Bad[I].NumIndices;
            Check(!StreamFit::Prepare(Name,Bad,Water));
            std::vector<uint8_t> Corrupt(Source[I].Vertices,Source[I].Vertices+Source[I].NumVertices*sizeof(FVertex));
            Corrupt[0]^=1;
            Bad=Source;
            Bad[I].Vertices=Corrupt.data();
            Check(!StreamFit::Prepare(Name,Bad,Water));
            Check(Same(Parts[I],S));
        }
    }
    Check(Count==16);
    std::cout<<"MI167 replaced "<<Count<<" sections, other views retained\n";
}
}
int main(int Argc,char** Argv)
{
    if (Argc!=3) return 2;
    try { Run(Argv[1],Argv[2]); }
    catch (const std::exception& E) { std::cerr<<E.what()<<'\n'; return 1; }
}
