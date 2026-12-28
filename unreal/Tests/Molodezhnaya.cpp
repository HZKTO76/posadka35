// C++20. Из unreal: Molodezhnaya [каталог P35M] [выход для сравнения].
#include "P35Molodezhnaya.h"
#include "P35StreetLamps.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Mesh=std::vector<FSection>;

void Check(bool Ok)
{
    if (!Ok) throw std::runtime_error("Molodezhnaya regression");
}

struct Source
{
    std::vector<uint8_t> Bytes;
    Mesh Sections;
    explicit Source(const fs::path& Path)
    {
        std::ifstream Input(Path,std::ios::binary);
        Bytes.assign(std::istreambuf_iterator<char>(Input),{});
        Check(!Parse(Bytes,Sections));
    }
};

void Export(const fs::path& Path,const Mesh& Sections)
{
    if (Path.empty()) return;
    fs::create_directories(Path.parent_path());
    std::ofstream Out(Path,std::ios::binary);
    const auto Write=[&](const void* Data,size_t Size)
        {Out.write(static_cast<const char*>(Data),std::streamsize(Size));};
    const uint32_t Header[]={1,uint32_t(Sections.size())};
    Write("P35M",4);
    Write(Header,sizeof(Header));
    for (const FSection& S:Sections)
    {
        const uint32_t Part[]={S.Material,S.NumVertices,S.NumIndices};
        Write(Part,sizeof(Part));
        Write(S.Vertices,S.NumVertices*sizeof(FVertex));
        Write(S.Indices,S.NumIndices*sizeof(uint32_t));
    }
    Out.close();
    Check(Out.good());
    Source RoundTrip(Path);
}

// Измеренный контур, в метрах UE. Отдельная проверка в системе сарая
// без опоры на номера граней. Дорога пересекает этот объём и сохраняется.
bool Inside(const FVertex& V)
{
    constexpr double Angle=.561;
    const double X=1170.-V.Position[1]*.01-1248.691153;
    const double Z=V.Position[0]*.01-1690.+1575.437130;
    return std::abs(X*std::cos(Angle)-Z*std::sin(Angle))<2.90 &&
           std::abs(X*std::sin(Angle)+Z*std::cos(Angle))<1.90 &&
           V.Position[2]>70.f && V.Position[2]<450.f;
}

void Compare(const Mesh& Before,const Mesh& After,bool City)
{
    Check(Before.size()==After.size());
    unsigned Removed=0,Orphans=0;
    for (size_t I=0;I<Before.size();++I)
    {
        const FSection& A=Before[I];
        const FSection& B=After[I];
        Check(A.Material==B.Material);
        std::vector<uint32_t> Original(B.NumVertices,UINT32_MAX);
        uint32_t Read=0;
        std::vector<bool> Kept(A.NumVertices),Cut(A.NumVertices);
        for (uint32_t J=0;J<A.NumIndices;J+=3)
        {
            unsigned Hits=0;
            if (A.Material!=63)
                for (uint32_t K=0;K<3;++K) Hits+=Inside(A.Vertex(A.IndexAt(J+K)));
            Check(Hits==0 || Hits==3);
            for (uint32_t K=0;K<3;++K)
            {
                const auto Id=A.IndexAt(J+K);
                if (Hits) Cut[Id]=true;
                else
                {
                    Kept[Id]=true;
                    Check(Read<B.NumIndices);
                    const uint32_t To=B.IndexAt(Read++);
                    Check(To<B.NumVertices && (Original[To]==UINT32_MAX || Original[To]==Id));
                    Original[To]=Id;
                    Check(!std::memcmp(A.Vertices+Id*sizeof(FVertex),B.Vertices+To*sizeof(FVertex),sizeof(FVertex)));
                }
            }
            if (Hits) ++Removed;
        }
        uint32_t Out=0;
        for (uint32_t J=0;J<A.NumVertices;++J)
        {
            if (Cut[J]) {Check(!Kept[J]); ++Orphans;}
            else Check(Out<Original.size() && Original[Out++]==J);
        }
        Check(Read==B.NumIndices && Out==B.NumVertices);
    }
    Check(Removed==(City ? 28u : 140u) && Orphans==(City ? 56u : 280u));
}

struct Street
{
    Mesh Sections;
    std::vector<std::vector<FVertex>> Vertices;
    std::vector<std::vector<uint32_t>> Indices;
    Street(std::string_view Name,const Mesh& Input):Vertices(Input.size()),Indices(Input.size())
    {
        const StreetLamps::Layout Sites(Name,Input);
        Check(Sites.Lamps.size()==(Name=="city_96" ? 0u : 1u));
        for (size_t I=0;I<Input.size();++I)
            Sections.push_back(Sites.Prepare(Name,Input[I],Vertices[I],Indices[I]));
    }
};

// Любое отличие одного файла пары оставляет оба слоя в первоначальном виде.
unsigned Unknown(Source& A,Source& B,const std::string& Name)
{
    unsigned Cases=0;
    const auto Reject=[&](std::string_view Key,Mesh Parts,const Mesh& Partner)
    {
        const Mesh Copy=Parts;
        std::vector<Molodezhnaya::Buffer> Output(1);
        Output[0].Indices={5,9};
        Check(!Molodezhnaya::Prepare(Key,Parts,Partner,Output));
        Check(Output.size()==1 && Output[0].Indices==std::vector<uint32_t>({5,9}) && Parts.size()==Copy.size());
        for (size_t I=0;I<Copy.size();++I)
        {
            const auto& U=Copy[I];
            const auto& V=Parts[I];
            Check(U.Material==V.Material && U.NumIndices==V.NumIndices && U.NumVertices==V.NumVertices &&
                  U.Vertices==V.Vertices && U.Indices==V.Indices);
        }
        ++Cases;
    };
    Reject("city_960",A.Sections,B.Sections);
    Reject(Name,A.Sections,{});
    Reject(Name,B.Sections,A.Sections);
    for (Source* File:{&A,&B})
    {
        for (auto& S:File->Sections)
        {
            const FSection Original=S;
            ++S.Material;
            Reject(Name,A.Sections,B.Sections);
            S=Original;
            S.NumIndices-=3;
            Reject(Name,A.Sections,B.Sections);
            S=Original;
            S.NumVertices=UINT32_MAX;
            Reject(Name,A.Sections,B.Sections);
            S=Original;
            S.Indices=nullptr;
            Reject(Name,A.Sections,B.Sections);
            S=Original;
            S.Vertices=nullptr;
            Reject(Name,A.Sections,B.Sections);
            S=Original;
            for (const uint8_t* Address:{S.Vertices,S.Indices})
            {
                auto& Byte=File->Bytes.at(size_t(Address-File->Bytes.data()));
                Byte^=1;
                Reject(Name,A.Sections,B.Sections);
                Byte^=1;
            }
        }
    }
    return Cases;
}

void Run(const fs::path& Input,const fs::path& Output,bool City)
{
    const std::string Name=City ? "city_96" : "detail_96";
    const auto File=Name+".p35";
    Source A(Input/File),B(Input/(City ? "detail_96.p35" : "city_96.p35"));
    const unsigned Cases=Unknown(A,B,Name);
    Mesh Parts=A.Sections;
    std::vector<Molodezhnaya::Buffer> Storage;
    Check(Molodezhnaya::Prepare(Name,Parts,B.Sections,Storage));
    Compare(A.Sections,Parts,City);
    const Street Before(Name,A.Sections),After(Name,Parts);
    Compare(Before.Sections,After.Sections,City);
    Check(!Molodezhnaya::Prepare(Name,Parts,B.Sections,Storage));
    Compare(A.Sections,Parts,City);
    if (!Output.empty())
    {
        Check(fs::weakly_canonical(Input/File)!=fs::weakly_canonical(Output/File));
        Export(Output/File,Parts);
        Export(Output/"Baked"/"Before"/File,Before.Sections);
        Export(Output/"Baked"/"After"/File,After.Sections);
    }
    std::cout<<Name<<" OK, "<<Cases<<" mismatched inputs rejected\n";
}
}

int main(int Argc,char** Argv)
{
    for (const bool City:{true,false})
        Run(Argc>1 ? Argv[1] : "Content/PosadkaData/meshes",Argc>2 ? Argv[2] : "",City);
}
