// C++20. Из unreal — NorthEnd [папка P35M] [отдельная папка для проверки].
#include "P35NorthEnd.h"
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
    if (!Good) throw std::runtime_error("North end regression");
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

void Run(const fs::path& Root,const fs::path& Out)
{
    const auto A=Load(Root/"city_95.p35"),B=Load(Root/"detail_95.p35");
    Mesh Before,After;
    Porches::Storage Base;
    NorthEnd::Storage Result;
    Check(Porches::Prepare("city_95",A,B,Before,Base));
    const auto Reject=[&](std::string_view Name,const File& X,const File& Y)
    {
        const auto Prior=After;
        Check(!NorthEnd::Prepare(Name,X,Y,After,Result));
        Check(After.size()==Prior.size());
        for(size_t K=0;K<After.size();++K)
            Check(After[K].Vertices==Prior[K].Vertices && After[K].Indices==Prior[K].Indices);
    };
    Reject("detail_95",B,A);
    Check(NorthEnd::Prepare("city_95",A,B,After,Result));
    Check(Before.size()==After.size());
    const auto Test=[&]
    {
        int Changed=0;
        for(size_t K=0;K<Before.size();++K)
        {
            const auto& X=Before[K];
            const auto& Y=After[K];
            Check(X.Material==Y.Material);
            if(X.Material!=63)
            {
                Check(Y.NumVertices==X.NumVertices && Y.NumIndices==X.NumIndices);
                Check(!std::memcmp(Y.Vertices,X.Vertices,X.NumVertices*sizeof(FVertex)));
                Check(!std::memcmp(Y.Indices,X.Indices,X.NumIndices*4));
                continue;
            }
            ++Changed;
            Check(Y.NumVertices==1864 && Y.NumIndices==1742*3);
            Check(!std::memcmp(Y.Indices,X.Indices,1698*3*4));
            Check(!std::memcmp(Y.Indices+1734*3*4,X.Indices+1720*3*4,8*3*4));
            Check(!std::memcmp(Y.Vertices,X.Vertices,1835*sizeof(FVertex)));
            for(uint32_t I:{1837u,1839u,1841u,1858u,1859u,1860u})
                Check(!std::memcmp(Y.Vertices+I*sizeof(FVertex),X.Vertices+I*sizeof(FVertex),sizeof(FVertex)));
            std::vector<bool> Used(Y.NumVertices);
            for(uint32_t I=0;I<Y.NumIndices;++I) Used.at(Y.IndexAt(I))=true;
            Check(std::all_of(Used.begin(),Used.end(),[](bool U){return U;}));
            Molodezhnaya::Buffer Again;
            Check(!NorthEnd::Shape(Y,Again));
        }
        Check(Changed==1);
    };
    Test();
    const auto FileName="city_95.p35";
    for(const auto& Stage:{"Before","After"})
        Check(fs::weakly_canonical(Root/FileName)!=fs::weakly_canonical(Out/Stage/FileName));
    const auto Lamps=Street("city_95",Before,Out/"Before"/FileName);
    Check(Street("city_95",After,Out/"After"/FileName)==Lamps);
    Reject("city_950",A,B);
    Reject("city_95",B,A);
    Reject("city_95",A,{});
    Reject("city_95",{},B);
    auto Bad=A;
    Bad.at(50)^=1;
    Reject("city_95",Bad,B);
    Bad=B;
    Bad.back()^=1;
    Reject("city_95",A,Bad);
    Reject("city_95",Load(Out/"After"/FileName),B);
    Test();
    const auto V=Result.Road.Vertices;
    const auto I=Result.Road.Indices;
    Check(NorthEnd::Prepare("city_95",A,B,After,Result));
    Test();
    Check(V.size()==Result.Road.Vertices.size() && I==Result.Road.Indices &&
          !std::memcmp(V.data(),Result.Road.Vertices.data(),V.size()*sizeof(FVertex)));
    std::cout<<"city_95 MI63 verts 1861 -> 1864, faces 1728 -> 1742, lamps "
             <<Lamps<<", 8 invalid inputs rejected, repeat OK\n";
}
}

int main(int Argc,char** Argv)
{
    if(Argc!=3) return 2;
    Run(Argv[1],Argv[2]);
}
