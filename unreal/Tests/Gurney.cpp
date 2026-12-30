// c++ -std=c++20 -O2 Tests/Gurney.cpp -o /tmp/Gurney
// /tmp/Gurney [OUT] пишет gurney.p35 для сравнения вне UE.
#include "../Source/Posadka35/PosadkaGurney.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace
{
using PosadkaStory::Handset::Mesh;
namespace fs=std::filesystem;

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

void Inspect(const Mesh& M)
{
    using namespace PosadkaStory::FirstDeck::Detail;
    using PosadkaStory::Handset::Point;
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    unsigned Mask=0;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1)<1.e-4);
        assert(std::abs(X)<=47.f && std::abs(Y)<=112.f && Z>=0.f && Z<=107.f);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        if (Z==0.f)
        {
            assert(std::abs(Y)==79.5f && std::abs(std::abs(X)-30.f)<1.f);
            Mask|=1u<<((X>0 ? 2:0)+(Y>0));
        }
        if (Z>106.f && std::abs(X)>40.f) Mask|=1u<<(4+(X>0));
        if (Z>84.f && std::abs(X)<25.f && std::abs(Y)>45.f && std::abs(Y)<95.f) Mask|=1u<<(6+(Y>0));
    }
    assert(Mask==255u);
    assert(M.Vertices.size()*36+M.Indices.size()*4<2*1024*1024);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto Read=[&](int J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[I+J]).Position;
            return Point{X,Y,Z};
        };
        const auto N=Cross(Minus(Read(1),Read(0)),Minus(Read(2),Read(0)));
        assert(N.X*N.X+N.Y*N.Y+N.Z*N.Z>1.e-12);
        double Dot=0.;
        for (int J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            Dot+=N.X*X+N.Y*Y+N.Z*Z;
        }
        assert(Dot<0.);
    }
    std::printf("%s,%zu,%zu,%zu\n","gurney",M.Vertices.size(),M.Indices.size()/3,
                M.Vertices.size()*36+M.Indices.size()*4);
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    const auto Bed=PosadkaBeat::Gurney();
    std::puts("section,vertices,triangles,bytes");
    Inspect(Bed);
    if (argc==2)
    {
        const fs::path Folder(argv[1]);
        fs::create_directories(Folder);
        Export(Bed,Folder/"gurney.p35");
    }
}
