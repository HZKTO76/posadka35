// C++20, из unreal/ с -ISource/PosadkaBake/Private. Вход — восстановленные P35M.
// Второй режим с параметром --probe читает относительные DX DY в сантиметрах.
#include "P35Kubena.h"
#include "PosadkaForestRange.h"
#include <algorithm>
#include "PosadkaNorthRoad.h"
#include <iomanip>
#include <map>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
using namespace PosadkaBake;

void Check(bool Good)
{
    if (!Good) throw std::runtime_error("Kubena regression");
}

bool Same(const FSection& A,const FSection& B)
{
    return A.Material==B.Material && A.NumVertices==B.NumVertices && A.NumIndices==B.NumIndices &&
           A.Vertices==B.Vertices && A.Indices==B.Indices;
}

void Surface(const FSection& S,const std::filesystem::path& File)
{
    Check(S.Material==167 && S.NumVertices==276 && S.NumIndices==274*3);
    double Area=0.;
    std::map<std::pair<uint32_t,uint32_t>,int> Edges;
    for (uint32_t I=0;I<S.NumVertices;++I)
    {
        const auto V=S.Vertex(I);
        Check(V.Position[2]==-200. && V.Normal[2]>.999 &&
              std::abs(82000.-170000.*V.UV[0]-V.Position[1])<.006 &&
              std::abs(-56000.+110000.*V.UV[1]-V.Position[0])<.004);
        Check(V.Color[0]==2 && V.Color[1]==3 && V.Color[2]==3 && V.Color[3]==255);
    }
    for (uint32_t I=0;I<S.NumIndices;I+=3)
    {
        for (uint32_t J=0;J<3;++J)
        {
            const auto A=S.IndexAt(I+J),B=S.IndexAt(I+(J+1)%3);
            Check(A<S.NumVertices && B<S.NumVertices && A!=B && ++Edges[{A,B}]==1);
        }
        const auto A=S.Vertex(S.IndexAt(I)),B=S.Vertex(S.IndexAt(I+1)),C=S.Vertex(S.IndexAt(I+2));
        const double X=B.Position[0]-A.Position[0],Y=B.Position[1]-A.Position[1];
        const double U=C.Position[0]-A.Position[0],V=C.Position[1]-A.Position[1];
        const double Face=(U*Y-X*V)/20000.;
        Check(Face>.14);
        Area+=Face;
    }
    uint32_t Border=0;
    for (const auto& Item:Edges)
    {
        const auto [A,B]=Item.first;
        if (Edges.contains({B,A})) continue;
        Check((A+1)%S.NumVertices==B || (B+1)%S.NumVertices==A);
        ++Border;
    }
    Check(Border==S.NumVertices && std::abs(Area-267685.45)<.01);
    std::cout<<"MI167 area m2 "<<std::fixed<<std::setprecision(3)<<Area<<" and "<<(S.NumIndices-Border)/2<<" shared edges\n";
    const uint32_t Head[]={1,1,S.Material,S.NumVertices,S.NumIndices};
    std::ofstream Out(File,std::ios::binary);
    Out.write("P35M",4);
    Out.write(reinterpret_cast<const char*>(Head),sizeof(Head));
    Out.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
    Out.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*sizeof(uint32_t));
    Out.close();
    Check(Out.good());
}

void Source(const std::filesystem::path& Root,const std::filesystem::path& Output)
{
    int Planes=0,Streams=0;
    uint32_t Triangles=0;
    for (const auto& File:std::filesystem::directory_iterator(Root))
    {
        const auto Name=File.path().stem().string();
        if (File.path().extension()!=".p35" ||
            (!Name.starts_with("detail_") && !Name.starts_with("city_"))) continue;
        std::ifstream In(File.path(),std::ios::binary);
        std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(In),{}};
        std::vector<FSection> Parts;
        Check(!Parse(Bytes,Parts));
        const auto Original=Parts;
        Kubena::Storage Water;
        if (Name!="detail_73")
        {
            Check(!Kubena::Split(Name,Parts,Water) && Parts.size()==Original.size());
            for (size_t I=0;I<Parts.size();++I)
            {
                Check(Same(Parts[I],Original[I]));
                if (Parts[I].Material!=167) continue;
                Check(Name.starts_with("detail_") && Parts[I].NumVertices%6==0);
                ++Streams;
                Triangles+=Parts[I].NumIndices/3;
            }
            continue;
        }
        ++Planes;
        Check(Kubena::Split(Name,Parts,Water) && Parts.size()+1==Original.size());
        Surface(Water.View(),Output);
        uint32_t Count=0;
        for (size_t I=0;I<Parts.size();++I)
        {
            Check(Same(Parts[I],Original[I]) && Parts[I].Material!=167);
            Count+=Parts[I].NumIndices/3;
        }
        std::cout<<Parts.size()<<" retained detail_73 slots, "<<Count<<" triangles + 274 Kubena\n";
        Check(!Kubena::Split(Name,Parts,Water));
        Parts.push_back(Original.back());
        Parts.push_back(Original.back());
        Check(!Kubena::Split(Name,Parts,Water) && Parts.size()==Original.size()+1);
        Parts.pop_back();
        Check(!Kubena::Split("detail_33",Parts,Water));
        auto Changes=[&](size_t Offset)
        {
            Bytes[Offset]^=1;
            Check(!Kubena::Split(Name,Parts,Water) && Parts.size()==Original.size());
            Bytes[Offset]^=1;
        };
        Changes(size_t(Original.back().Vertices-Bytes.data()));
        Changes(size_t(Original.back().Indices-Bytes.data()));
        Check(Kubena::Split(Name,Parts,Water));
    }
    Check(Planes==1 && Streams==16 && Triangles==1500);
    std::cout<<Streams<<" stream sections and "<<Triangles<<" stream triangles unchanged\n";
}

void Bounds()
{
    using namespace PosadkaKubena;
    for (int Axis=0;Axis<2;++Axis) for (int Sign:{-1,1})
    {
        const double Edge=Axis ? (Sign<0 ? Bottom : Top) : (Sign<0 ? Left : Right);
        auto Test=[&](double D,bool Active)
        {
            const double V=Edge+Sign*D;
            return Axis ? Wanted(0.,V,Active) : Wanted(V,0.,Active);
        };
        Check(Test(0.,false) && Test(75999.,false) && !Test(76000.,false));
        Check(Test(76000.,true) && Test(82000.,true) && !Test(82001.,true));
    }
    Check(Wanted(Left-75999.,Top+75999.,false) && !Wanted(Left-76000.,Top+75000.,false));
    // Набережная, 14,61 м до берега. На 05_forest новый контур уже выгружен.
    bool Live=false,Detail=false,Ground=false;
    auto Step=[&](double X,double Y,bool Expected,bool Yard,bool Land)
    {
        const double DX=X+143000.,DY=Y+39000.;
        const double Gap=std::max(std::abs(DX),std::abs(DY))-13000.;
        Live=Wanted(DX,DY,Live);
        Detail=PosadkaForestRange::InDetail(Gap,Detail);
        Ground=Ground ? Gap<=82000. : Gap<76000.;
        Check(Live==Expected && Detail==Yard && Ground==Land);
    };
    for (int Pass=0;Pass<3;++Pass)
    {
        Step(-143000.,-39000.,true,true,true);
        Step(65000.,0.,false,false,false);
        Step(-157730.,21280.,true,false,true);
        Step(-15000.,-65000.,false,false,false);
        Step(-157730.,-125080.,true,false,true);
    }
}
}

int main(int argc,char** argv)
{
    // Экспорт вставки 299 с тем же шагом, что и PosadkaNorthMap::Append.
    if (argc==2 && std::string_view(argv[1])=="--north")
    {
        const auto& R=PosadkaNorthRoad::Road;
        const auto& A=R.Bends[0];
        const auto& B=R.Bends[1];
        const auto Span=[&](double From,double To,int Count)
        {
            for (int I=1;I<=Count;++I)
            {
                const auto P=R.At(From+(To-From)*I/Count);
                std::cout<<std::setprecision(16)<<P.X<<' '<<P.Y<<'\n';
            }
        };
        Span(0.,0.,1); Span(0.,A.Start,6); Span(A.Start,A.End,9);
        Span(B.Start,B.Start,1); Span(B.Start,B.End,22); Span(B.End,R.Length,10);
        return std::cout ? 0 : 1;
    }
    if (argc==2 && std::string_view(argv[1])=="--probe")
    {
        double X,Y;
        while (std::cin>>X>>Y)
            std::cout<<PosadkaKubena::Wanted(X,Y,false)<<' '<<PosadkaKubena::Wanted(X,Y,true)<<'\n';
        return std::cin.eof() && std::cout ? 0 : 1;
    }
    Check(argc==3);
    Source(argv[1],argv[2]);
    Bounds();
    return 0;
}
