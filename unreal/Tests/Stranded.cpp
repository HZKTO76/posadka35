// c++ -std=c++20 -O2 Tests/Stranded.cpp -o /tmp/Stranded
// /tmp/Stranded [OUT] пишет bus.p35 и hazards.p35 для сравнения вне UE.
#include "../Source/Posadka35/PosadkaStranded.h"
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

void Inspect(const Mesh& M,bool On)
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
        assert(std::abs(X)<=410.f && std::abs(Y)<=153.f && Z>=0.f && Z<=286.f);
        if (std::abs(Y)>125.f) assert(X>360.f && Z>180.f);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        if (On)
        {
            assert(V.Color[0]==255 && V.Color[1]==121 && V.Color[2]==9);
            if (std::abs(X)>400.f)
            {
                assert(std::abs(std::abs(Y)-92.f)<7.1 && std::abs(Z-(X>0 ? 111.:102.))<4.);
                Mask|=1u<<((X>0 ? 2:0)+(Y>0));
            }
            else
            {
                assert(std::abs(X-266.f)<3.6 && std::abs(Y)>123.f && std::abs(Z-129.f)<2.1);
                Mask|=1u<<(4+(Y>0));
            }
        }
        else if (Z==0.f)
        {
            assert(std::abs(X)==207.f && std::abs(std::abs(Y)-106.f)<=7.f);
            Mask|=1u<<((X>0 ? 2:0)+(Y>0));
        }
    }
    assert(Mask==(On ? 63u:15u));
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
    std::printf("%s,%zu,%zu,%zu\n",On ? "hazards":"bus",M.Vertices.size(),M.Indices.size()/3,
                M.Vertices.size()*36+M.Indices.size()*4);
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    const auto Coach=PosadkaStranded::Bus();
    const auto Lamps=PosadkaStranded::Hazards();
    std::puts("section,vertices,triangles,bytes");
    Inspect(Coach,false);
    Inspect(Lamps,true);
    if (argc==2)
    {
        const fs::path Folder(argv[1]);
        fs::create_directories(Folder);
        Export(Coach,Folder/"bus.p35");
        Export(Lamps,Folder/"hazards.p35");
    }
}
