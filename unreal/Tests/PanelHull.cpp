// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/PanelHull.cpp -o PanelHull
// ./PanelHull <корень 24 экспортов Coachwork> [папка обновлённых капотов]
// Сравниваем с полным P35M по независимым направлениям. Все расстояния в метрах.
#include "../Source/Posadka35/PosadkaPanelSamples.h"
#include "../Source/Posadka35/PosadkaLineup.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
namespace fs=std::filesystem;
using PosadkaSoft::Vec;
using PosadkaPanels::Outline;
using Cloud=std::vector<Vec>;
using Clock=std::chrono::steady_clock;

Cloud Read(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    if (!In) throw std::runtime_error(File.string());
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    std::vector<PosadkaBake::FSection> Sections;
    if (const auto* Error=PosadkaBake::Parse(Bytes,Sections)) throw std::runtime_error(Error);
    Cloud Points;
    for (const auto& S:Sections)
        for (unsigned I=0;I<S.NumVertices;++I)
        {
            const auto V=S.Vertex(I);
            Points.push_back(Vec{-V.Position[1],V.Position[2],V.Position[0]}*.01);
        }
    return Points;
}

void Check(const Cloud& Points,const Cloud& Hull)
{
    if (Hull.empty()!=Points.empty() || Hull.size()>120) throw std::runtime_error("bad support count");
    const auto Equal=[](Vec A,Vec B){return (A-B).Squared()==0.;};
    for (auto I=Hull.begin();I!=Hull.end();++I)
    {
        const auto Same=[&](Vec P){return Equal(P,*I);};
        if (std::none_of(Points.begin(),Points.end(),Same) || std::any_of(Hull.begin(),I,Same))
            throw std::runtime_error("invented or duplicate support");
    }
}

double Extent(const Cloud& Points,Vec Axis)
{
    double High=Points.front().Dot(Axis);
    for (Vec V:Points) High=std::max(High,V.Dot(Axis));
    return High;
}

Cloud Directions()
{
    Cloud Out;
    for (int I=-1;I<=1;++I)
        for (int J=-1;J<=1;++J)
            for (int K=-1;K<=1;++K)
                if (I || J || K)
                {
                    const Vec N{double(I),double(J),double(K)};
                    Out.push_back(N*(1./std::sqrt(N.Squared())));
                }
    // Сферическая спираль, включая почти касательные направления к плоским листам.
    for (int I=0;I<512;++I)
    {
        const double H=(I+.5)/256.-1.,R=std::sqrt(1.-H*H),A=2.399963229728653*I;
        Out.push_back({R*std::cos(A),R*std::sin(A),H});
    }
    return Out;
}

void Degenerate(const Cloud& Axes)
{
    Check({},Outline({}));
    for (double Depth:{0.,1.e-10,.004})
    {
        Cloud Points;
        for (int I=0;I<720;++I)
        {
            const double A=I*std::acos(-1.)/360.,X=std::cos(A),Y=.63*std::sin(A);
            Points.push_back({X,Y,1.+.11*X-.08*Y+Depth*std::sin(5.*A)});
        }
        Points.push_back(Points.front());
        const auto Hull=Outline(Points);
        Check(Points,Hull);
        for (Vec N:Axes)
            if (Extent(Points,N)-Extent(Hull,N)>.01) throw std::runtime_error("flat panel gap");
    }
    const Cloud Line{{1,1,1},{3,3,3},{0,0,0},{2,2,2},{1,1,1}};
    if (Outline(Line).size()!=2 || Outline(Cloud(9,{1,1,1})).size()!=1)
        throw std::runtime_error("degenerate support");
}
}

int main(int argc,char** argv)
try
{
    if (argc<2 || argc>3) return 2;
    const auto Axes=Directions();
    Degenerate(Axes);
    std::cout<<"model,panel,vertices,baked,contacts,gap_mm,baked_gap_mm,runtime_us\n";
    bool Ok=true;
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
    {
        const int Source=PosadkaLineup::Cars[Id].Source;
        const std::string Name=Source ? PosadkaFleet::Cabin(Source).Id : "saray";
        for (int K=1;K<=14;++K)
        {
            if (K==4) continue; // двигатель
            const fs::path Root=K==1 && argc==3 ? argv[2] : argv[1];
            const auto Points=Read(Root/std::to_string(Id)/(Name+"_"+std::to_string(K)+".p35"));
            const auto Full=Outline(Points);
            Check(Points,Full);
            const auto Baked=PosadkaPanels::SampleSkin(Points);
            const auto Start=Clock::now();
            const auto Hull=Outline(Baked);
            const auto Time=std::chrono::duration<double,std::micro>(Clock::now()-Start).count();
            Check(Baked,Hull);
            double Gap=0.,Packed=0.;
            for (Vec N:Axes)
            {
                const double D=Extent(Points,N);
                Gap=std::max(Gap,D-Extent(Full,N));
                Packed=std::max(Packed,D-Extent(Hull,N));
            }
            std::cout<<Id<<','<<K<<','<<Points.size()<<','<<Baked.size()<<','<<Hull.size()<<','
                     <<Gap*1000.<<','<<Packed*1000.<<','<<Time<<'\n';
            Ok&=Gap<.01 && Packed<.01;
        }
    }
    return Ok ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
