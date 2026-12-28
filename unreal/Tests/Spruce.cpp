// Экспорт точных секций PosadkaBake до передачи в MeshDescription.
// Из unreal/ запустить python3 -B Tests/check_spruce.py
#include "P35Spruce.h"
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaBake;
using Spruce::V3;
using Spruce::Position;
void Check(bool OK,const char* Why) { if(!OK) throw std::runtime_error(Why); }
std::vector<std::uint8_t> Read(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    Check(bool(In),"open file");
    return {std::istreambuf_iterator<char>(In),{}};
}
void Export(const fs::path& File,const Spruce::Level& L)
{
    fs::create_directories(File.parent_path());
    std::ofstream Out(File,std::ios::binary);
    const auto Put=[&](const void* Data,std::size_t Bytes)
    {
        Out.write(static_cast<const char*>(Data),std::streamsize(Bytes));
    };
    const std::uint32_t Start[]{1,2};
    Put("P35M",4);
    Put(Start,sizeof(Start));
    for(const auto& S:L.Parts())
    {
        const std::uint32_t Header[]{S.Material,S.NumVertices,S.NumIndices};
        Put(Header,sizeof(Header));
        Put(S.Vertices,sizeof(FVertex)*S.NumVertices);
        Put(S.Indices,sizeof(std::uint32_t)*S.NumIndices);
    }
    Out.close();
    Check(bool(Out),"write file");
}
bool Equal(const FSection& A,const FSection& B)
{
    return A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices &&
        !std::memcmp(A.Vertices,B.Vertices,A.NumVertices*sizeof(FVertex)) &&
        !std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(std::uint32_t));
}
struct Bounds
{
    double Radius=0.,Low=1.e9,High=-1.e9,Thin=1.e9,Area=0.;
    unsigned Flips=0;
};

Bounds Measure(const FSection& S)
{
    Bounds B;
    for(std::uint32_t I=0;I<S.NumVertices;++I)
    {
        const V3 P=Position(S.Vertex(I));
        B.Radius=std::max(B.Radius,std::hypot(P.X,P.Y));
        B.Low=std::min(B.Low,P.Z);
        B.High=std::max(B.High,P.Z);
    }
    for(std::uint32_t I=0;I<S.NumIndices;I+=3)
    {
        const auto A=S.Vertex(S.IndexAt(I)),U=S.Vertex(S.IndexAt(I+1)),V=S.Vertex(S.IndexAt(I+2));
        const V3 E=Position(U)-Position(A),F=Position(V)-Position(A),Outward=F.Cross(E);
        const auto N=[](FVertex P){return V3{P.Normal[0],P.Normal[1],P.Normal[2]};};
        B.Flips+=Outward.Dot(N(A)+N(U)+N(V))<=0.;
        const double Det=(U.UV[0]-A.UV[0])*(V.UV[1]-A.UV[1])-(U.UV[1]-A.UV[1])*(V.UV[0]-A.UV[0]);
        Check(std::abs(Det)>1.e-7,"singular UV");
        B.Area+=.5*Outward.Size();
        B.Thin=std::min(B.Thin,Outward.Size()/std::max({E.Size(),F.Size(),(E-F).Size()}));
    }
    return B;
}

void Asset(const fs::path& Source,const fs::path& Out,int Id)
{
    const auto Key="nature_"+std::to_string(Id),Name=Key+".p35";
    const auto Raw=Read(Source/Name);
    std::vector<FSection> S;
    Check(!Parse(Raw,S) && S.size()==2,"original");
    const auto OriginalBark=Measure(S.front()),OriginalLeaf=Measure(S.back());
    Spruce::Tree T,Copy;
    Check(Spruce::Species(Key)==Id && Spruce::Build(Id,S,T) && Spruce::Build(Id,S,Copy),"build twice");
    const char* Dirs[]={"Near","Mid","Far"};
    for(int I=0;I<3;++I)
    {
        const auto File=Out/Dirs[I]/Name;
        Export(File,T[I]);
        const auto Bytes=Read(File);
        std::vector<FSection> Replay;
        Check(!Parse(Bytes,Replay) && Replay.size()==2,"reopen generated sections");
        for(int J=0;J<2;++J)
        {
            const auto& Part=Replay[J];
            Check(Equal(Part,Copy[I].Parts()[J]),"not deterministic");
            Check(Part.Material==61u+J,"material slot");
            for(std::uint32_t K=0;K<Part.NumVertices;++K)
            {
                const auto P=Part.Vertex(K);
                const V3 N{P.Normal[0],P.Normal[1],P.Normal[2]};
                Check(std::abs(N.Size()-1.)<.001,"normal length");
            }
            const auto B=Measure(Part);
            Check(!B.Flips && B.Thin>.04,"winding or thin face");
            Check(B.Radius<=OriginalLeaf.Radius+.001,"crown expands");
            if(J==1)
            {
                Check(B.Low>18. && std::abs(B.High-OriginalLeaf.High)<.001 && B.Area<OriginalLeaf.Area,
                      "needles, height or card area");
                Check(Equal(Part,T[0].Parts()[1]),"LOD changes alpha silhouette");
            }
            else Check(std::abs(B.Low-OriginalBark.Low)<.001 && std::abs(B.High-OriginalBark.High)<.001,
                       "trunk anchors");
            std::cout<<Key<<','<<I<<','<<Part.Material<<','<<Part.NumVertices<<','<<Part.NumIndices/3
                     <<','<<B.Low<<','<<B.High<<','<<B.Radius<<','<<B.Thin*10.<<','<<B.Area*.0001<<'\n';
        }
    }
    Check(T[0].Triangles()<11000 && T[1].Triangles()<2800 && T[2].Triangles()<2000,"triangle budget");
    auto Broken=S;
    Broken[0].Material=62;
    Check(!Spruce::Build(Id,Broken,T),"wrong slot");
    Broken=S;
    --Broken[1].NumVertices;
    Check(!Spruce::Build(Id,Broken,T),"truncated crown");
    auto Mutated=Raw;
    const auto Offset=S[1].Vertices-Raw.data()+sizeof(FVertex)+offsetof(FVertex,UV);
    std::memset(Mutated.data()+Offset,0,sizeof(float));
    Check(!Parse(Mutated,Broken) && !Spruce::Build(Id,Broken,T),"unknown UV layout");
    Check(!Spruce::Build(7,S,T) && !Spruce::Build(11,S,T) && !Spruce::Build(Id,{},T),"wrong source");
    for(int I=0;I<3;++I)
        for(int J=0;J<2;++J) Check(Equal(T[I].Parts()[J],Copy[I].Parts()[J]),"changed on failure");
}
}
int main(int Argc,char** Argv)
{
    if(Argc!=3) return 2;
    for(const auto* Name:{"nature_7","nature_80","nature_11","detail_96","nature_9.p35",""})
        Check(!Spruce::Species(Name),"wrong asset");
    std::cout<<std::setprecision(10)<<"asset,lod,slot,vertices,triangles,low_cm,high_cm,radius_cm,thin_mm,area_m2\n";
    for(int Id:{8,9,10}) Asset(Argv[1],Argv[2],Id);
    return std::cout ? 0 : 1;
}
