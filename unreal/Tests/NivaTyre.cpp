// NivaTyre [каталог экспорта] [каталог со stock_steel_tyre_l/r.p35]
#include "../Source/PosadkaBake/Private/P35NivaTyre.h"
#include "../Source/PosadkaBake/Private/P35WheelTrim.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
using namespace PosadkaBake;
namespace fs=std::filesystem;

// На срезе выше дна канавок должен остаться ряд раздельных шашек.
void Pattern(const FRefinedSection& G,double Y)
{
    constexpr int Samples=2048;
    std::array<bool,Samples> Filled{};
    for (std::size_t I=0;I<G.Indices.size();I+=3)
    {
        const auto At=[&](int K){return Niva::Point(G.Vertices[G.Indices[I+K%3]]);};
        double A[2]{};
        unsigned Count=0;
        for (int K=0;K<3;++K)
        {
            const auto P=At(K),Q=At(K+1);
            if ((P.Y<Y)==(Q.Y<Y)) continue;
            const auto R=P+(Q-P)*((Y-P.Y)/(Q.Y-P.Y));
            if (std::hypot(R.X,R.Z)>27.7) A[Count++]=std::atan2(R.Z,R.X);
        }
        if (Count<2) continue;
        const double Step=2.*Niva::Pi/Samples;
        const int Start=int(std::lround(A[0]/Step));
        const int End=Start+int(std::lround(std::remainder(A[1]-A[0],2.*Niva::Pi)/Step));
        for (int J=std::min(Start,End);J<=std::max(Start,End);++J)
            Filled[(J+Samples)%Samples]=true;
    }
    int Rows=0;
    for (int I=0;I<Samples;++I) Rows+=Filled[I] && !Filled[(I+1)%Samples];
    assert(Rows==NivaTyre::PitchCount);
}

void Check(int Corner,const FSection& Stock,const fs::path& Output)
{
    std::vector<FRefinedSection> Data;
    std::vector<FSection> Tyre;
    assert(NivaTyre::Build(Corner,Stock,Data,Tyre));
    assert(Data.size()==1 && Tyre.size()==1 && Tyre.front().Material==1);
    const auto& G=Data.front();
    const auto S=Tyre.front();
    assert(S.NumVertices==G.Vertices.size() && S.NumIndices==G.Indices.size());
    assert(S.Vertices==G.View(1).Vertices && S.Indices==G.View(1).Indices);
    std::size_t Count=0;
    for (unsigned I=0;I<Stock.NumIndices;I+=3)
    {
        double R=0.;
        for (unsigned J=0;J<3;++J)
            R=std::max(R,FactoryRim::Radius(Stock.Vertex(Stock.IndexAt(I+J))));
        if (R>26.149) continue;
        for (unsigned J=0;J<3;++J)
        {
            const auto V=Stock.Vertex(Stock.IndexAt(I+J));
            assert(!std::memcmp(&V,&G.Vertices.at(Count++),sizeof(V)));
        }
    }
    assert(Count>5000);
    double Inner=30.,Outer=0.,Width=0.;
    for (const auto& V:G.Vertices)
    {
        const double R=FactoryRim::Radius(V);
        Inner=std::min(Inner,R); Outer=std::max(Outer,R);
        Width=std::max(Width,std::abs(double(V.Position[1])));
        assert(V.Color[0]<=7 && V.Color[0]==V.Color[1] && V.Color[0]==V.Color[2]);
        assert(V.UV[0]<=-12.5f && V.UV[0]>=-13.f && V.UV[1]==-12.f);
    }
    assert(std::abs(Inner-18.9)<.001 && std::abs(Outer-28.48)<.001 && std::abs(Width-8.925)<.001);
    for (std::size_t I=0;I<G.Indices.size();I+=3)
    {
        const auto F=G.Indices.data()+I;
        const auto A=Niva::Point(G.Vertices.at(F[0]));
        const auto N=(Niva::Point(G.Vertices.at(F[2]))-A).Cross(Niva::Point(G.Vertices.at(F[1]))-A);
        for (int J=0;J<3;++J)
        {
            auto V=G.Vertices.at(F[J]).Normal;
            const Niva::Vec Normal{V[0],V[1],V[2]};
            if (N.Dot(Normal)<=0.) std::cerr<<I/3<<" at "<<A.X<<" "<<A.Y<<" "<<A.Z<<"\n";
            assert(N.Dot(Normal)>0. && std::abs(Normal.Dot(Normal)-1.)<.0001);
        }
    }
    for (double Y:{-5.4,-1.4,1.4,5.4}) Pattern(G,Y);
    if (Corner<2 && !Output.empty())
    {
        const auto File=Output/(Corner ? "stock_niva_trail_tyre_r.p35" : "stock_niva_trail_tyre_l.p35");
        std::ofstream Out(File,std::ios::binary);
        const std::uint32_t Info[]={1,1,1,S.NumVertices,S.NumIndices};
        Out.write("P35M",4);
        Out.write(reinterpret_cast<const char*>(Info),sizeof(Info));
        Out.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
        Out.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*4);
        assert(Out);
    }
}
}

int main(int Argc,char** Argv)
{
    assert(Argc<=3);
    const fs::path Output=Argc>1 ? Argv[1] : "";
    if (!Output.empty()) fs::create_directories(Output);
    for (int Side=0;Side<2;++Side)
    {
        const auto Name=std::string("klassik_wheel_f")+(Side ? "r" : "l");
        const auto File=Argc>2 ? fs::path(Argv[2])/(Side ? "stock_steel_tyre_r.p35" : "stock_steel_tyre_l.p35") :
            fs::path(__FILE__).parent_path().parent_path()/"Content/PosadkaData/meshes"/(Name+".p35");
        std::ifstream In(File,std::ios::binary);
        assert(In);
        const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
        std::vector<FSection> Source,Tyre,Rim;
        assert(!Parse(Bytes,Source));
        std::vector<FRefinedSection> Storage;
        FRefinedSection Dressed;
        if (Argc>2) Tyre=Source;
        else
        {
            assert(WheelTrim::Prepare(Name,Source,Dressed));
            assert(FactoryRim::Split(Source[0],2,true,Storage,Rim,Tyre));
        }
        assert(Tyre.size()==1);
        for (int Axle:{0,2}) Check(Side+Axle,Tyre[0],Output);
    }
    std::cout<<"21214 MT: beads, sidewalls, tyre envelope and winding OK\n";
}
