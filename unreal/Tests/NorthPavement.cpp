// C++20. Из unreal — NorthPavement [папка P35M] [отдельная папка для проверки].
#include "P35NorthRoad.h"
#include "P35StreetLamps.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaBake;
using Mesh=std::vector<FSection>;
using File=std::vector<uint8_t>;

void Check(bool Good)
{
    if (!Good) throw std::runtime_error("North road regression");
}

File Load(const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    File Bytes(std::istreambuf_iterator<char>(In),{});
    Mesh Parts;
    Check(!Parse(Bytes,Parts));
    return Bytes;
}

void Save(const fs::path& Path,const Mesh& Parts)
{
    fs::create_directories(Path.parent_path());
    std::ofstream Out(Path,std::ios::binary);
    const auto Write=[&](const void* P,size_t N){Out.write(static_cast<const char*>(P),std::streamsize(N));};
    const uint32_t Header[]={1,uint32_t(Parts.size())};
    Write("P35M",4);
    Write(Header,sizeof(Header));
    for (const auto& S:Parts)
    {
        const uint32_t Part[]={S.Material,S.NumVertices,S.NumIndices};
        Write(Part,sizeof(Part));
        Write(S.Vertices,S.NumVertices*sizeof(FVertex));
        Write(S.Indices,S.NumIndices*sizeof(uint32_t));
    }
    Out.close();
    Check(Out.good());
    Load(Path);
}

unsigned Street(std::string_view Name,Mesh Parts,const fs::path& Path)
{
    const StreetLamps::Layout Sites(Name,Parts);
    std::vector<Molodezhnaya::Buffer> Out(Parts.size());
    for (size_t K=0;K<Parts.size();++K)
        Parts[K]=Sites.Prepare(Name,Parts[K],Out[K].Vertices,Out[K].Indices);
    Save(Path,Parts);
    return unsigned(Sites.Lamps.size());
}

void Run(std::string_view Name,const fs::path& Root,const fs::path& Out)
{
    const auto FileName=std::string(Name)+".p35";
    const auto A=Load(Root/FileName),B=Load(Root/(std::string(Porches::Partner(Name))+".p35"));
    Mesh Before,After;
    Porches::Storage Base;
    NorthRoad::Storage Result;
    Check(Porches::Prepare(Name,A,B,Before,Base));
    Check(NorthRoad::Prepare(Name,A,B,After,Result) && After.size()==Before.size()+(Name=="city_96"));
    const auto Reject=[&](std::string_view Key,const File& X,const File& Y)
    {
        const auto Prior=After;
        Check(!NorthRoad::Prepare(Key,X,Y,After,Result));
        Check(After.size()==Prior.size());
        for (size_t K=0;K<After.size();++K)
            Check(After[K].Vertices==Prior[K].Vertices && After[K].Indices==Prior[K].Indices);
    };
    Reject("city_960",A,B);
    Reject(Name,B,A);
    Reject(Name,A,{});
    Reject(Name,{},B);
    auto Bad=A;
    Bad.at(50)^=1;
    Reject(Name,Bad,B);
    Bad=B;
    Bad.back()^=1;
    Reject(Name,A,Bad);
    if (Name=="city_96")
    {
        const auto& G=After.back();
        Check(G.Material==75 && G.NumIndices>0);
        std::cout<<Name<<" MI75 verts "<<G.NumVertices<<", faces "<<G.NumIndices/3<<'\n';
    }
    const auto Lamps=Street(Name,Before,Out/"Before"/FileName);
    Check(Street(Name,After,Out/"After"/FileName)==Lamps);
    for (size_t K=0;K<Before.size();++K)
    {
        const auto& S=After[K];
        const auto& Original=Before[K];
        Check(S.Material==Original.Material);
        std::vector<bool> Used(S.NumVertices);
        for (uint32_t I=0;I<S.NumIndices;++I) Used.at(S.IndexAt(I))=true;
        if (S.NumIndices==Original.NumIndices)
        {
            Check(S.NumVertices==Original.NumVertices);
            Check(!std::memcmp(S.Indices,Original.Indices,S.NumIndices*4));
            Check(!std::memcmp(S.Vertices,Original.Vertices,S.NumVertices*sizeof(FVertex)));
            continue;
        }
        Check(std::all_of(Used.begin(),Used.end(),[](bool X){return X;}));
        if (S.Material==63)
        {
            Check(!std::memcmp(S.Vertices,Original.Vertices,80*sizeof(FVertex)));
            Check(!std::memcmp(S.Indices,Original.Indices,192*4));
        }
        else Check(S.Material==78 || S.Material==80);
        std::cout<<Name<<" MI"<<S.Material<<" verts "<<Original.NumVertices<<" -> "<<S.NumVertices
                 <<", faces "<<Original.NumIndices/3<<" -> "<<S.NumIndices/3<<", lamps "<<Lamps<<'\n';
    }
}
}

int main(int Argc,char** Argv)
{
    if (Argc!=3) return 2;
    Run("city_96",Argv[1],Argv[2]);
    Run("detail_96",Argv[1],Argv[2]);
}
