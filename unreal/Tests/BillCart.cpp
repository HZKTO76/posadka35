// c++ -std=c++20 -O2 Tests/BillCart.cpp -o /tmp/BillCart
// /tmp/BillCart [OUT] — те же секции MI_1, что при постановке в UE.
#include "../Source/Posadka35/PosadkaBillCart.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>

namespace
{
namespace fs=std::filesystem;
namespace F=PosadkaBill::Props;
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
    unsigned Landmarks=0;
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
        if (!Bag)
        {
            if (Z==0.f) Landmarks|=1u<<((X>0 ? 2:0)+(Y>0));
            if (std::abs(Y+109)<.1 && std::abs(X)<21. && Z>99.f) Landmarks|=16;
            if (Z>113.f && Y<-70.f) Landmarks|=32;
            if (Z>100.f && std::abs(X)<12.f && std::abs(Y)<32.f) Landmarks|=64;
            if (Z>99.f && Y>71.f && std::abs(X)<20.f) Landmarks|=128;
        }
        else if (V.Color[0]==8 && V.Color[1]==20 && V.Color[2]==23)
        {
            if (X<-13.97f && Z>8.f && Z<13.f) Landmarks|=1;
            if (std::abs(X)<1.4f && Z>2.385f && Z<2.42f) Landmarks|=2;
        }
        for (float U:V.UV) assert(U>=-13.f && U<=-12.f);
        const auto [R,G,B0,Alpha]=V.Color;
        assert(Alpha==255);
        Paint.insert((R<<16)|(G<<8)|B0);
    }
    std::printf("%s,%zu,%zu,%zu,%zu,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",Name,M.Vertices.size(),
        M.Indices.size()/3,M.Vertices.size()*36+M.Indices.size()*4,Paint.size(),Lo[0],Hi[0],Lo[1],Hi[1],Lo[2],Hi[2]);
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
        // Ничто не перекрывает проход к метке на дне сумки.
        if (Bag && std::max({A.Z,B.Z,C.Z})>2.41)
        {
            const auto Outside=[](double U,double V,double W,double R)
            {
                return std::min({U,V,W})>=R || std::max({U,V,W})<=-R;
            };
            assert(Outside(A.X,B.X,C.X,10.) || Outside(A.Y,B.Y,C.Y,15.));
        }
    }
    assert(Failed==0 && Paint.size()>5 && std::abs(Lo[2])<1.e-6);
    for (int J=0;J<3;++J) assert(Hi[J]-Lo[J]>=Min[J] && Hi[J]-Lo[J]<=Max[J]);
    assert(Landmarks==(Bag ? 3u:255u));
}
}

int main(int Argc,char** Argv)
{
    std::puts("mesh,vertices,triangles,bytes,colors,x_min,x_max,y_min,y_max,z_min,z_max");
    if (Argc>1) fs::create_directories(Argv[1]);
    const auto Save=[&](const char* Name,const Mesh& M,BBox Min,BBox Max,bool Bag=false)
    {
        Check(M,Name,Min,Max,Bag);
        if (Argc>1) Export(M,fs::path(Argv[1])/(std::string(Name)+".p35"));
    };
    const auto M=F::Cart(),Base=PosadkaBeat::Gurney(false);
    // Матрас, механика ножниц, подушка и все поручни из №21 сохранены.
    assert(M.Vertices.size()>Base.Vertices.size() && M.Indices.size()>Base.Indices.size());
    assert(std::equal(Base.Indices.begin(),Base.Indices.end(),M.Indices.begin()));
    for (std::size_t I=0;I<Base.Vertices.size();++I)
    {
        const auto& A=Base.Vertices[I];
        const auto& B=M.Vertices[I];
        assert(std::equal(A.Position,A.Position+3,B.Position));
        assert(std::equal(A.Normal,A.Normal+3,B.Normal));
        assert(std::equal(A.UV,A.UV+2,B.UV));
        assert(std::equal(A.Color,A.Color+4,B.Color));
    }
    for (auto I=Base.Vertices.size();I<M.Vertices.size();++I)
    {
        const auto [X,Y,Z]=M.Vertices[I].Position;
        assert(Y>=-93. && Y<=96. && std::abs(X)<=47. && Z<=122.);
        // Руки на продольных бортах и у изголовья не должны попасть в реквизит.
        assert(std::abs(X)<38. || Z<97.);
    }
    Save("bill-cart",M,{93.,222.,117.},{94.,223.,122.});
    Save("bill-bag",F::Bag(),{33.,43.,26.},{36.,46.,27.},true);
}
