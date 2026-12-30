// c++ -std=c++20 -O2 Tests/Bronze.cpp -o /tmp/Bronze
// /tmp/Bronze [OUT] — те же секции MI_1, что при постановке в UE.
#include "../Source/Posadka35/PosadkaBronze.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>

namespace
{
namespace fs=std::filesystem;
namespace F=PosadkaStarlet::Find;
using F::Mesh;
using PosadkaStory::Handset::Point;
using namespace PosadkaStory::FirstDeck::Detail;

void Export(const Mesh& M,const fs::path& Path)
{
    std::ofstream Out(Path,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    const std::uint32_t Header[]{0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36);
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(M.Vertices.data()),M.Vertices.size()*sizeof(M.Vertices[0]));
    Out.write(reinterpret_cast<const char*>(M.Indices.data()),M.Indices.size()*sizeof(M.Indices[0]));
    Out.close();
}

using BBox=std::array<double,3>;
void Check(const Mesh& M,const char* Name,BBox Min,BBox Max,bool Bag=false)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    BBox Lo{99.,99.,99.},Hi{-99.,-99.,-99.};
    std::set<unsigned> Paint;
    double Diameter=0.;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1)<1.e-4);
        for (int J=0;J<3;++J)
        {
            Lo[J]=std::min(Lo[J],double(V.Position[J]));
            Hi[J]=std::max(Hi[J],double(V.Position[J]));
        }
        Diameter=std::max(Diameter,2.*std::hypot(X,Y));
        for (float U:V.UV) assert(U>=-13.f && U<=-12.f);
        const auto [R,G,B0,Alpha]=V.Color;
        assert(Alpha==255);
        Paint.insert((R<<16)|(G<<8)|B0);
    }
    std::printf("%s,%zu,%zu,%zu,%zu,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",Name,M.Vertices.size(),
        M.Indices.size()/3,M.Vertices.size()*36+M.Indices.size()*4,Paint.size(),Lo[0],Hi[0],Lo[1],Hi[1],Lo[2],Hi[2],Diameter);
    std::fflush(stdout);
    int Failed=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto Read=[&](int J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[I+J]).Position;
            return Point{X,Y,Z};
        };
        const auto A=Read(0),B=Read(1),C=Read(2);
        const auto N=Cross(Minus(B,A),Minus(C,A));
        double Dot=0.;
        for (int J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            Dot+=N.X*X+N.Y*Y+N.Z*Z;
        }
        if (N.X*N.X+N.Y*N.Y+N.Z*N.Z<=1.e-14 || Dot>=0.)
        {
            if (Failed<5) std::fprintf(stderr,"%s #%zu %.3f %.3f %.3f dot %.8g\n",Name,I,A.X,A.Y,A.Z,Dot);
            ++Failed;
        }
        // Сечение для прохода предметов до самой подкладки.
        if (Bag && std::max({A.Z,B.Z,C.Z})>2.87)
        {
            const auto Outside=[](double U,double V,double W,double R)
            {
                return std::min({U,V,W})>=R || std::max({U,V,W})<=-R;
            };
            assert(Outside(A.X,B.X,C.X,8.) || Outside(A.Y,B.Y,C.Y,15.));
        }
    }
    assert(Failed==0 && Paint.size()>5 && std::abs(Lo[2])<1.e-6);
    for (int J=0;J<3;++J) assert(Hi[J]-Lo[J]>=Min[J] && Hi[J]-Lo[J]<=Max[J]);
    if (!Bag) assert(Diameter<=14. && Hi[2]<=26.);
}
}

int main(int Argc,char** Argv)
{
    std::puts("mesh,vertices,triangles,bytes,colors,x_min,x_max,y_min,y_max,z_min,z_max,diameter_xy");
    if (Argc>1) fs::create_directories(Argv[1]);
    const auto Save=[&](const char* Name,const Mesh& M,BBox Min,BBox Max,bool Bag=false)
    {
        Check(M,Name,Min,Max,Bag);
        if (Argc>1) Export(M,fs::path(Argv[1])/(std::string(Name)+".p35"));
    };
    Save("statue",F::Statuette(),{10.,10.,21.},{14.,14.,26.});
    Save("disk",F::Disk(),{.94,6.98,9.99},{1.,7.,10.01});
    Save("recorder",F::Recorder(),{1.9,4.,10.},{2.2,4.3,11.});
    Save("openbag",F::OpenBag(),{24.,40.,21.},{28.,41.,27.},true);
}
