// C++20. Из unreal — KharovskStation [папка P35M] [отдельная папка для проверки].
#include "P35KharovskStation.h"
#include "P35StreetLamps.h"
#include "PosadkaStationLights.h"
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
    if (!Good) throw std::runtime_error("Station regression");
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
    KharovskStation::Storage Out(Parts.size());
    for (size_t K=0;K<Parts.size();++K)
        Parts[K]=Sites.Prepare(Name,Parts[K],Out[K].V,Out[K].I);
    Save(Path,Parts);
    return unsigned(Sites.Lamps.size());
}

// Проверяем фактический обход и нормали всех перемещённых и новых граней.
// У круглых креплений исходная нормаль сглажена между соседними гранями.
void Winding(const FSection& Old,const FSection& New)
{
    for (uint32_t I=0;I<New.NumIndices;I+=3)
    {
        FVertex T[3];
        bool Changed=false;
        for (unsigned J=0;J<3;++J)
        {
            T[J]=New.Vertex(New.IndexAt(I+J));
            if (I>=Old.NumIndices) Changed=true;
            else
            {
                const auto V=Old.Vertex(Old.IndexAt(I+J));
                if (std::memcmp(&V,&T[J],sizeof(V))!=0) Changed=true;
            }
        }
        if (!Changed) continue;
        double A[3],B[3],Normal[3];
        for (int J=0;J<3;++J)
        {
            A[J]=double(T[2].Position[J])-T[0].Position[J];
            B[J]=double(T[1].Position[J])-T[0].Position[J];
        }
        for (int J=0;J<3;++J)
            Normal[J]=A[(J+1)%3]*B[(J+2)%3]-A[(J+2)%3]*B[(J+1)%3];
        const auto Length=std::hypot(Normal[0],Normal[1],Normal[2]);
        Check(Length>1.e-5);
        for (const auto& V:T)
        {
            double Dot=0.;
            for (int J=0;J<3;++J) Dot+=V.Normal[J]*Normal[J];
            Check(Dot>.85*Length);
        }
    }
}

// Сравниваем таблицу для PosadkaMode с действительной геометрией линз.
void Lights(const FSection& Before,const FSection& After)
{
    using namespace PosadkaStationLights;
    Check(Before.Material==72 && After.Material==72);
    Check(std::size(Row)==7);
    unsigned J=0;
    for (const auto& P:Row)
    {
        double X=0.,Y=0.;
        for (unsigned K=0;K<4;++K)
        {
            auto A=Before.Vertex(4*J+K),B=After.Vertex(4*J+K);
            X+=A.Position[0]*.25;
            Y+=A.Position[1]*.25;
            Check(std::abs(B.Position[2]-A.Position[2]-P.Shift)<.001);
            Check(B.Position[0]==A.Position[0] && B.Position[1]==A.Position[1]);
        }
        X+=39000.;
        Y+=39000.;
        Check(std::abs(P.X-X)<.01 && std::abs(P.Y-Y)<.01);
        Check(std::abs(Height(X,Y,597.)-597.-P.Shift)<.001);
        Check(Height(X+.1,Y,597.)==597. && Height(X,Y+.1,597.)==597. && Height(X,Y,598.)==598.);
        ++J;
    }
}

void Run(std::string_view Name,const fs::path& Root,const fs::path& Out)
{
    const std::string_view Other=Name=="city_39" ? "detail_39" : "city_39";
    const auto FileName=std::string(Name)+".p35";
    const auto A=Load(Root/FileName),B=Load(Root/(std::string(Other)+".p35"));
    Mesh Before,Mate,After;
    Check(!Parse(A,Before) && !Parse(B,Mate));
    KharovskStation::Storage Storage;
    const auto Reject=[&](std::string_view Key,const File& X,const File& Y)
    {
        Check(!KharovskStation::Prepare(Key,X,Y,After,Storage));
        Check(After.empty() && Storage.empty());
    };
    Check(KharovskStation::Partner("city_390").empty() && KharovskStation::Partner("detail_3").empty());
    Check(KharovskStation::Partner(Name)==(Name=="city_39" ? "detail_39" : "city_39"));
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
    Check(KharovskStation::Prepare(Name,A,B,After,Storage) && Before.size()==After.size());
    if (Name=="detail_39") Lights(Before[10],After[10]);
    unsigned Added=0;
    for (size_t K=0;K<After.size();++K)
    {
        const auto& X=Before[K];
        const auto& Y=After[K];
        Check(X.Material==Y.Material && X.NumIndices<=Y.NumIndices);
        Winding(X,Y);
        Added+=(Y.NumIndices-X.NumIndices)/3;
        std::vector<bool> Used(Y.NumVertices);
        for (uint32_t I=0;I<Y.NumIndices;++I) Used.at(Y.IndexAt(I))=true;
        Check(std::all_of(Used.begin(),Used.end(),[](bool B0){return B0;}));
    }
    Check(Added==(Name=="city_39" ? 950u+5796u+64u : 3120u+2520u));
    Check(fs::weakly_canonical(Root/FileName)!=fs::weakly_canonical(Out/"Before"/FileName));
    Check(fs::weakly_canonical(Root/FileName)!=fs::weakly_canonical(Out/"After"/FileName));
    const auto Left=Street(Name,Before,Out/"Before"/FileName);
    const auto Right=Street(Name,After,Out/"After"/FileName);
    Check(Left==Right);
    std::cout<<Name<<": added "<<Added<<", lamps "<<Left<<", rejected six invalid inputs\n";
}
}

int main(int Argc,char** Argv)
{
    for (const auto Name:{"city_39","detail_39"})
        Run(Name,Argc>1 ? Argv[1] : "Content/PosadkaData/meshes",Argc>2 ? Argv[2] : "Saved/KharovskStation");
}
