// c++ -std=c++20 -O2 Tests/RimBarrel.cpp -o Saved/RimBarrel
// Saved/RimBarrel Content/PosadkaData/meshes [Saved/Barrels]
#include "../Source/PosadkaBake/Private/P35RimBarrel.h"
#include "../Source/PosadkaBake/Private/P35TyreFlex.h"
#include "../Source/PosadkaBake/Private/P35OrbitRim.h"
#include "../Source/Posadka35/PosadkaFactoryWheel.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Point=std::array<int,3>;
using Edge=std::pair<Point,Point>;

Point Key(const FVertex& P)
{
    return {int(std::lround(P.Position[0]*10000.)),int(std::lround(P.Position[1]*10000.)),
            int(std::lround(P.Position[2]*10000.))};
}

void Verify(const std::string& Name,bool Whole,const FSection& Old,const FSection& New)
{
    const auto Check=[&](bool Ok){if (!Ok) throw std::runtime_error(Name+" / barrel topology");};
    Check(New.Material==Old.Material && New.NumVertices>Old.NumVertices && New.NumIndices>Old.NumIndices);
    Check(!std::memcmp(Old.Vertices,New.Vertices,Old.NumVertices*sizeof(FVertex)) &&
          !std::memcmp(Old.Indices,New.Indices,Old.NumIndices*sizeof(std::uint32_t)));
    FRefinedSection Again;
    Check(!RimBarrel::Close(Name,Whole,New,Again));
    Check(!RimBarrel::Close("steering",Whole,Old,Again));
    std::map<Edge,int> Added;
    const auto Visit=[&](unsigned I,bool Original)
    {
        FVertex Corner[3];
        for (int J=0;J<3;++J) Corner[J]=New.Vertex(New.IndexAt(I+J));
        for (int J=0;J<3;++J)
        {
            const auto A=Key(Corner[J]),B=Key(Corner[(J+1)%3]);
            const Edge E=std::minmax(A,B);
            if (!Original || Added.contains(E)) Added[E]+=A<B ? 1 : -1;
        }
        if (Original) return;
        // In UE the geometric cross product opposes the authored normal.
        const auto* A=Corner[0].Position;
        const auto* B=Corner[1].Position;
        const auto* C=Corner[2].Position;
        const auto* N=Corner[0].Normal;
        double Area=0.;
        for (int K=0;K<3;++K)
        {
            const int U=(K+1)%3,V=(K+2)%3;
            Area+=N[K]*((B[U]-A[U])*(C[V]-A[V])-(B[V]-A[V])*(C[U]-A[U]));
        }
        Check(Area<-.001 && std::abs(std::hypot(N[0],N[1],N[2])-1.)<1.e-5);
    };
    for (unsigned I=Old.NumIndices;I<New.NumIndices;I+=3) Visit(I,false);
    const auto Boundary=[&]()
    {
        unsigned Count=0;
        for (const auto& Pair:Added) Count+=Pair.second!=0;
        return Count;
    };
    Check(Boundary()==(Name.starts_with("mod_rims_") ? 128u : 96u));
    for (unsigned I=0;I<Old.NumIndices;I+=3) Visit(I,true);
    Check(!Boundary());
    unsigned Anchor=0;
    const int Side=Name.ends_with('r') ? 1 : -1;
    for (unsigned I=Old.NumVertices;I<New.NumVertices;++I)
    {
        const auto P=New.Vertex(I);
        if (std::abs(P.Position[1]*Side-5.4)<.001) ++Anchor;
        Check(FactoryRim::Radius(P)>=18.89);
    }
    Check(Anchor==(Name.starts_with("mod_rims_") ? 128u : 96u));
}

void Save(const fs::path& Path,const std::vector<FSection>& Sections)
{
    std::ofstream Out(Path,std::ios::binary);
    Out.exceptions(std::ios::failbit|std::ios::badbit);
    const auto Write=[&](const void* Data,std::size_t N){Out.write(static_cast<const char*>(Data),N);};
    Write("P35M",4);
    const std::uint32_t Header[]={1,std::uint32_t(Sections.size())};
    Write(Header,sizeof(Header));
    for (auto S:Sections)
    {
        const std::uint32_t Meta[]={S.Material,S.NumVertices,S.NumIndices};
        Write(Meta,sizeof(Meta));
        Write(S.Vertices,S.NumVertices*sizeof(FVertex));
        Write(S.Indices,S.NumIndices*sizeof(std::uint32_t));
    }
}

struct Matrix
{
    fs::path Output;
    int Complete=0,Factory=0,Custom=0;
    void Test(const std::string& Name,std::vector<FSection> Parts,bool Whole=false)
    {
        FRefinedSection Barrel;
        int Filled=0;
        unsigned Extra=0;
        for (auto& S:Parts)
        {
            FRefinedSection Next;
            if (!RimBarrel::Close(Name,Whole,S,Next)) continue;
            if (++Filled!=1) throw std::runtime_error(Name+" / multiple barrels");
            Barrel=std::move(Next);
            const auto T=Barrel.View(S.Material);
            Verify(Name,Whole,S,T);
            Extra=(T.NumIndices-S.NumIndices)/3;
            S=T;
        }
        if (Filled!=1) throw std::runtime_error(Name+" / open barrel");
        if (Whole) ++Complete;
        else if (Name.starts_with("mod_rims_")) ++Custom;
        else ++Factory;
        if (!Output.empty()) Save(Output/(Name+".p35"),Parts);
        std::cout<<Name<<','<<Extra<<'\n';
    }
};
}

int main(int Argc,char** Argv)
{
    if (Argc<2 || Argc>3) return 2;
    Matrix M;
    if (Argc>2) { M.Output=Argv[2]; fs::create_directories(M.Output); }
    std::cout<<"name,added_triangles\n";
    for (const auto& File:fs::directory_iterator(Argv[1]))
    {
        const auto Name=File.path().stem().string();
        const bool Custom=Name.starts_with("mod_rims_");
        if (File.path().extension()!=".p35" || (!Custom && Name.find("_wheel_")==Name.npos)) continue;
        std::ifstream Input(File.path(),std::ios::binary);
        const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(Input),{});
        std::vector<FSection> Parts;
        if (Parse(Bytes,Parts)) throw std::runtime_error(Name);
        FRefinedSection Trim,Dome;
        WheelTrim::RimHub::Mount Mount;
        if (Custom)
        {
            if (!WheelTrim::RimHub::Prepare(Name,Parts,Trim,&Mount) || !OrbitRim::Prepare(Name,Parts,Dome))
                throw std::runtime_error(Name);
            M.Test(Name,Parts);
            continue;
        }
        if (!WheelTrim::Bake(Name,Parts,Trim)) throw std::runtime_error(Name);
        if (Parts.size()!=1 || Trim.Vertices.empty()) continue;
        const bool Steel=Name.starts_with("klassik_");
        if ((Steel || Name.starts_with("granit_")) && (Name.ends_with("_fl") || Name.ends_with("_fr")))
        {
            for (int D=0;D<4;++D)
            {
                std::vector<FRefinedSection> Storage;
                std::vector<FSection> Rim,Tyre;
                if (!FactoryRim::Split(Parts[0],D,Steel,Storage,Rim,Tyre)) throw std::runtime_error(Name);
                M.Test(PosadkaFactory::Part(Steel,Name.ends_with('r'),D),Rim);
            }
        }
        FRefinedSection Split[2];
        if (!TyreFlex::StockWheelSections(Parts.front(),Steel,Split)) throw std::runtime_error(Name);
        M.Test(Name,{Split[0].View(1),Split[1].View(1)},true);
    }
    std::cerr<<"whole="<<M.Complete<<" stock="<<M.Factory<<" mod="<<M.Custom<<'\n';
    return M.Complete==24 && M.Factory==16 && M.Custom==184 ? 0 : 1;
}
