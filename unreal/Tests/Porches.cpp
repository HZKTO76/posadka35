// C++20. Из unreal — Porches [папка P35M] [отдельная папка для проверки].
#include "P35Porches.h"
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
    if (!Good) throw std::runtime_error("Porch regression");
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
    const auto Other=Porches::Partner(Name);
    Check(Porches::Partner(Other)==Name);
    const auto FileName=std::string(Name)+".p35";
    const auto A=Load(Root/FileName),B=Load(Root/(std::string(Other)+".p35"));
    Mesh Before,Mate,After;
    Check(!Parse(A,Before) && !Parse(B,Mate));
    std::vector<Molodezhnaya::Buffer> Shed;
    if (Name=="city_96" || Name=="detail_96") Check(Molodezhnaya::Prepare(Name,Before,Mate,Shed));
    Porches::Storage Storage;
    const auto Reject=[&](std::string_view Key,const File& X,const File& Y)
    {
        Check(!Porches::Prepare(Key,X,Y,After,Storage));
        Check(After.empty() && Storage.Shed.empty() && Storage.PorchParts.empty());
    };
    Reject("city_960",A,B);
    Reject(Name,B,A);
    Reject(Name,A,{});
    Reject(Name,{},B);
    auto Changed=A;
    Changed.at(48)^=1;
    Reject(Name,Changed,B);
    Changed=B;
    Changed.at(48)^=1;
    Reject(Name,A,Changed);
    Check(Porches::Prepare(Name,A,B,After,Storage) && Before.size()==After.size());
    unsigned Removed=0;
    for (size_t K=0;K<After.size();++K)
    {
        const auto& X=Before[K];
        const auto& Y=After[K];
        Check(X.Material==Y.Material && X.NumIndices>=Y.NumIndices);
        Removed+=(X.NumIndices-Y.NumIndices)/3;
        std::vector<bool> Used(Y.NumVertices);
        for (uint32_t I=0;I<Y.NumIndices;++I) Used.at(Y.IndexAt(I))=true;
        Check(std::all_of(Used.begin(),Used.end(),[](bool B0){return B0;}));
    }
    const bool Three=Name=="city_82" || Name=="detail_82";
    Check(Removed==(Name.starts_with("city_") ? 46u : 132u)*(Three ? 3u : 1u));
    Check(fs::weakly_canonical(Root/FileName)!=fs::weakly_canonical(Out/"Before"/FileName));
    Check(fs::weakly_canonical(Root/FileName)!=fs::weakly_canonical(Out/"After"/FileName));
    const auto Left=Street(Name,Before,Out/"Before"/FileName);
    const auto Right=Street(Name,After,Out/"After"/FileName);
    Check(Left==Right);
    std::cout<<Name<<": removed "<<Removed<<", lamps "<<Left<<", rejected six invalid inputs\n";
}
}

int main(int Argc,char** Argv)
{
    for (const auto& P:PosadkaBake::Porches::Pairs)
        for (const auto Name:{P.City,P.Detail})
            Run(Name,Argc>1 ? Argv[1] : "Content/PosadkaData/meshes",Argc>2 ? Argv[2] : "Saved/Porches");
}
