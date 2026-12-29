// Run from unreal/ with C++20, -ISource/PosadkaBake/Private and restored P35M.
#include "P35Fence.h"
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
    if (!Good) throw std::runtime_error("Fence regression");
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

void CheckProfile(const FSection& S)
{
    for(uint32_t J=0;J<S.NumIndices;J+=3)
    {
        const auto V=[&](int N){return S.Vertex(S.IndexAt(J+N));};
        const auto P=[&](int N){const auto B=V(N);return Fence::Vec{B.Position[0],B.Position[1],B.Position[2]};};
        const auto D=(P(2)-P(0)).Cross(P(1)-P(0)).Unit();
        for(int I=0;I<3;++I)
        {
            const auto A=V(I);
            Check(A.Color[3]==V(0).Color[3]);
            const Fence::Vec N{A.Normal[0],A.Normal[1],A.Normal[2]};
            if(!(N.Dot(D)>.95))
            {
                std::cerr<<"Bad normal at "<<J/3<<" dot "<<N.Dot(D)<<'\n';
                Check(false);
            }
        }
    }
}
void Run(const fs::path& Root,const fs::path& Out,const std::string& Name)
{
    const auto FileName=Name+".p35";
    const auto A=Load(Root/FileName);
    Mesh Base;
    Check(!Parse(A,Base));
    Mesh Final=Base;
    Fence::Storage Storage;
    Check(Fence::Prepare(Name,A,Final,Storage));
    CheckProfile(Storage.View());
    for(size_t J=0;J<Base.size();++J) if(Base[J].Material!=79)
        Check(Base[J].Vertices==Final[J].Vertices && Base[J].Indices==Final[J].Indices);
    Check(fs::weakly_canonical(Out/"Before"/FileName)!=fs::weakly_canonical(Root/FileName));
    Check(fs::weakly_canonical(Out/"After"/FileName)!=fs::weakly_canonical(Root/FileName));
    Save(Out/"Before"/FileName,Base);
    Save(Out/"After"/FileName,Final);
    const auto View=Storage.View();
    Fence::Storage Repeat;
    auto Remains=Base;
    Check(Fence::Split(Name,A,Remains,Repeat));
    Check(Remains.size()+1==Base.size());
    Check(StreetLamps::Layout(Name,Base).Lamps.size()==StreetLamps::Layout(Name,Remains).Lamps.size());
    size_t End=0;
    for(const auto& S:Base) if(S.Material!=79)
    {
        const auto& T=Remains.at(End++);
        Check(T.Vertices==S.Vertices && T.Material==S.Material && T.Indices==S.Indices);
    }
    Check(Repeat.Indices==Storage.Indices && Repeat.Vertices.size()==Storage.Vertices.size());
    Check(!std::memcmp(Repeat.Vertices.data(),Storage.Vertices.data(),View.NumVertices*sizeof(FVertex)));
    const size_t Heads=std::count_if(Repeat.Vertices.begin(),Repeat.Vertices.end(),
        [](const FVertex& V){return V.Color[3]==64;});
    Check(Heads==size_t(Fence::Count(Name))*8*(29*4+6*11));
    Check(!Fence::Split(Name,A,Remains,Repeat));
    auto Bad=A;
    Bad.back()^=1;
    auto Original=Base;
    Check(!Fence::Split(Name,Bad,Original,Repeat));
    Check(!Fence::Split(Name,{},Original,Repeat));
    Check(!Fence::Split("city_15",A,Original,Repeat));
    Check(!Fence::Split(Name=="detail_15" ? "detail_34" : "detail_15",A,Original,Repeat));
    Check(!Fence::Split(Name,A,Final,Repeat));
    Original.push_back(View);
    Check(!Fence::Split(Name,A,Original,Repeat));
    Check(Repeat.Indices==Storage.Indices && Original.size()==Base.size()+1);
    std::cout<<Name<<" original slots "<<Base.size()<<", lamps "<<StreetLamps::Layout(Name,Remains).Lamps.size()
             <<", 7 invalid inputs rejected, repeat identical\n";
    std::cout<<Name<<' '<<View.NumVertices<<" vertices "<<View.NumIndices/3<<" triangles\n";
}
}
int main(int Argc,char** Argv)
{
    for(auto Name:{"detail_15","detail_34"})
        Run(Argc>1 ? Argv[1] : "Content/PosadkaData/meshes",Argc>2 ? Argv[2] : "Saved/Fences",Name);
}
