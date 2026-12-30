// Из unreal/: c++ -std=c++20 -O2 -UNDEBUG Tests/StarletRoom.cpp -o StarletRoom
// ./StarletRoom [OUT] — стойка, ключ и комната, отдельно в см исходных сеток.
#include "../Source/Posadka35/PosadkaStarletRoom.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace
{
namespace fs=std::filesystem;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaStory::FirstDeck::Detail::Cross;
using PosadkaStory::FirstDeck::Detail::Minus;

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
            if (Failed<8) std::fprintf(stderr,"%s #%zu at %.3f %.3f %.3f dot %.6g\n",Label,I,Read(0).X,Read(0).Y,Read(0).Z,Dot);
            ++Failed;
        }
    }
    assert(!Failed);
}

// Первая поверхность под точкой. Проверяем фактическую высоту сетки
// и боковые зазоры, чтобы пустой компонент не считался опорой.
double Below(const Mesh& M,double X,double Y,double From)
{
    double Best=-1.e6;
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto* A=M.Vertices[M.Indices[K]].Position;
        const auto* B=M.Vertices[M.Indices[K+1]].Position;
        const auto* C=M.Vertices[M.Indices[K+2]].Position;
        const double U=B[0]-A[0],V=B[1]-A[1],R=C[0]-A[0],S=C[1]-A[1];
        const double Det=U*S-R*V;
        if (std::abs(Det)<1.e-7) continue;
        const double P=((X-A[0])*S-(Y-A[1])*R)/Det;
        const double Q=((Y-A[1])*U-(X-A[0])*V)/Det;
        if (P<-.00001 || Q<-.00001 || P+Q>1.00001) continue;
        const double H=A[2]+P*(B[2]-A[2])+Q*(C[2]-A[2]);
        if (H<=From) Best=std::max(Best,H);
    }
    return Best;
}

void Clear(const Mesh& M,Point Lo,Point Hi)
{
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto* A=M.Vertices[M.Indices[K]].Position;
        const auto* B=M.Vertices[M.Indices[K+1]].Position;
        const auto* C=M.Vertices[M.Indices[K+2]].Position;
        const auto Outside=[&](int I,double L,double R)
        {
            return std::max({A[I],B[I],C[I]})<=L || std::min({A[I],B[I],C[I]})>=R;
        };
        assert(Outside(0,Lo.X,Hi.X) || Outside(1,Lo.Y,Hi.Y) || Outside(2,Lo.Z,Hi.Z));
    }
}

}

int main(int argc,char** argv)
{
    using namespace PosadkaStarlet::Room;
    if (argc>2) return 2;
    const fs::path Out=argc==2 ? argv[1]:"";
    if (!Out.empty()) fs::create_directories(Out);
    std::puts("section,vertices,triangles,bytes");
    const auto Counter=Desk(),Fob=Key();
    const auto Output=[&](const Mesh& M,const char* Name)
    {
        Inspect(M,Name);
        if (!Out.empty()) Export(M,Out/Name);
    };
    Output(Counter,"desk.p35");
    Output(Fob,"key.p35");
    const auto Signal=Torch();
    Output(Signal,"torch.p35");
    // Пятно корпуса с запасом в 1 мм не задевает тетрадь, ручку
    // или брелок. Низ двух полос подошвы лежит на одной плоскости.
    Clear(Counter,{-12.4,-20.4,105.02},{-5.4,-15.6,114.});
    unsigned Feet=0;
    for (const auto& V:Signal.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(X>=-4.3 && X<=2.5 && std::abs(Y)<=2.3 && Z>=0. && Z<=8.88);
        if (Z==0.f)
        {
            Feet|=1u<<((Y>0 ? 2:0)+(X>0));
            assert(std::abs(Below(Counter,X-8.,Y-18.,140.)-105.)<.02);
        }
    }
    assert(Feet==15);
    const auto Suite=Bedroom();
    Output(Suite,"bedroom.p35");
    for (double X:{-15.,-4.,0.}) assert(std::abs(Below(Counter,X,0.,170.)-105.)<.02);
    assert(std::abs(Below(Counter,-4.,35.,160.)-113.71)<.011);
    assert(std::abs(Below(Suite,-97.,-19.,190.))<.001);
    for (double X:{-31.,0.,31.}) for (double Y:{-52.,0.,48.,86.})
        assert(std::abs(Below(Suite,X,Y,127.)-58.)<.001);
    const double Pillow=Below(Suite,0.,-79.,119.);
    assert(Pillow>72. && Pillow<73.4);
    for (double X:{80.,112.,144.}) for (double Y:{-27.,0.,44.,69.})
        assert(std::abs(Below(Suite,X,Y,180.)-76.)<.02);
    Clear(Suite,{74.,-36.,76.02},{146.,69.,204.});
    Clear(Suite,{-121.,-108.,1.},{-63.,108.,195.});
    Clear(Suite,{-124.,123.,133.},{-96.,153.,166.});
    Clear(Suite,{-36.,-59.,58.},{36.,93.,199.});
    Clear(Counter,{-21.,-11.,105.02},{2.,11.,120.});
    Clear(Counter,{-100.,-16.,0.},{-33.,41.,192.});
    assert(Suite.Vertices.size()<65536 && Counter.Vertices.size()<65536);
    for (const auto& V:Fob.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(std::abs(X)<6 && std::abs(Y)<11 && Z>=0 && Z<1.3);
    }
}
