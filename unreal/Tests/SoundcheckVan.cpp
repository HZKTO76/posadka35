// №47. Проверка фургона выездного звука. Каталог вывода P35M необязателен.
// Из unreal/ — c++ -std=c++20 -O1 Tests/SoundcheckVan.cpp -o SoundcheckVan
#include "../Source/Posadka35/PosadkaSoundcheckVan.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace
{
namespace fs=std::filesystem;
using PosadkaStory::Handset::Mesh;
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Point;

void Export(const Mesh& M,const fs::path& File,unsigned Slot=1)
{
    std::ofstream Out(File,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    const std::uint32_t Header[]{0x4d353350,1,1,Slot,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36);
    Out.write(reinterpret_cast<const char*>(Header),sizeof(Header));
    Out.write(reinterpret_cast<const char*>(M.Vertices.data()),M.Vertices.size()*sizeof(M.Vertices[0]));
    Out.write(reinterpret_cast<const char*>(M.Indices.data()),M.Indices.size()*sizeof(M.Indices[0]));
    Out.close();
}

void Inspect(const Mesh& M,const char* Label)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    std::printf("%s,%zu,%zu,%zu\n",Label,M.Vertices.size(),M.Indices.size()/3,
                M.Vertices.size()*36+M.Indices.size()*4);
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
    }
    int Failed=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto Read=[&](int J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[I+J]).Position;
            return Point{X,Y,Z};
        };
        const auto N=Cross(Minus(Read(1),Read(0)),Minus(Read(2),Read(0)));
        double Dot=0.;
        for (int J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            Dot+=N.X*X+N.Y*Y+N.Z*Z;
        }
        if (N.X*N.X+N.Y*N.Y+N.Z*N.Z<=1.e-12 || Dot>=0.)
        {
            if (Failed<34) std::fprintf(stderr,"%s #%zu at %.3f %.3f %.3f dot %.6g\n",Label,I,Read(0).X,Read(0).Y,Read(0).Z,Dot);
            ++Failed;
        }
    }
    assert(!Failed);
}

void CheckPaint(const Mesh& M)
{
    namespace V=PosadkaSoundcheck::Van::Detail;
    namespace Old=PosadkaMedic::Van;
    int Band=0,Body=0;
    for (const auto& P:M.Vertices)
    {
        const unsigned C=(unsigned(P.Color[0])<<16)|(unsigned(P.Color[1])<<8)|P.Color[2];
        assert(C!=Old::Cream.RGB && C!=Old::Roof.RGB && C!=Old::Band.RGB && C!=Old::Lower.RGB);
        if (C==V::Storm.RGB || C==V::Aqua.RGB)
        {
            const auto F=C==V::Storm.RGB ? V::Storm:V::Aqua;
            assert(P.UV[0]==-12.f-F.Rough && P.UV[1]==-12.f-F.Metal);
            if (C==V::Aqua.RGB) ++Band;
            else ++Body;
        }
    }
    assert(Band && Body);
}

void Bounds(const Mesh& M)
{
    const auto Base=PosadkaMedic::Body(true);
    assert(M.Vertices.size()>Base.Vertices.size());
    int Speakers[2]{},Driver=0,Mic=0;
    for (std::size_t I=Base.Vertices.size();I<M.Vertices.size();++I)
    {
        const auto [X,Y,Z]=M.Vertices[I].Position;
        assert(X>-205.f && X<=214.2f && std::abs(Y)<97.f && Z>=61.f && Z<=272.f);
        if (Z>236.f && std::abs(Y)>80.f) ++Speakers[Y>0.f];
        Driver+=X>=109.f && X<136.f && Y<-37.f && Y>-60.f && Z>163.f && Z<187.f;
        Mic+=X>=-190.f && X<=-184.f && std::abs(Y)<14.f && Z>133.5f && Z<140.f;
    }
    assert(Speakers[0]>500 && Speakers[1]>500 && Driver>500 && Mic<200);
    std::fprintf(stderr,"PA %d/%d, cap %d vertices\n",Speakers[0],Speakers[1],Driver);
}
}

int main(int argc,char** argv)
{
    namespace Van=PosadkaSoundcheck::Van;
    if (argc==3 && std::string_view(argv[2])=="--medic")
    {
        const fs::path Dir=argv[1];
        fs::create_directories(Dir);
        Export(PosadkaMedic::Body(),Dir/"body.p35");
        Export(PosadkaMedic::Windshield(),Dir/"glass.p35",2);
        for (int Side:{-1,1})
        {
            Export(PosadkaMedic::Door(Side),Dir/(Side<0 ? "door_l.p35":"door_r.p35"));
            Export(PosadkaMedic::Wheel(Side),Dir/(Side<0 ? "wheel_l.p35":"wheel_r.p35"));
        }
        return 0;
    }
    if (argc>2) return 2;
    const fs::path Out=argc==2 ? argv[1]:"";
    if (!Out.empty()) fs::create_directories(Out);
    std::puts("section,vertices,triangles,bytes");
    const auto Output=[&](const Mesh& M,const char* Name,unsigned Slot=1)
    {
        Inspect(M,Name);
        if (!Out.empty()) Export(M,Out/Name,Slot);
    };
    const auto Body=Van::Body();
    Output(Body,"body.p35");CheckPaint(Body);Bounds(Body);
    const auto Mic=Van::Microphone();
    Output(Mic,"mic.p35");
    for (const auto& V:Mic.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(X>=-190.f && X<=-184.f && std::abs(Y)<14.f && Z>133.5f && Z<140.f);
    }
    Output(PosadkaMedic::Windshield(),"glass.p35",2);
    for (int S:{-1,1})
    {
        const auto Leaf=Van::Door(S);
        CheckPaint(Leaf);
        Output(Leaf,S<0 ? "door_l.p35":"door_r.p35");
        Output(PosadkaMedic::Wheel(S),S<0 ? "wheel_l.p35":"wheel_r.p35");
    }
}
