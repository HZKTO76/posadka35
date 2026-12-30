// Из unreal/: c++ -std=c++20 -O2 -UNDEBUG Tests/ShiftProps.cpp -o ShiftProps
// ./ShiftProps [OUT] — заказы и чай в см исходных сеток.
#include "../Source/Posadka35/PosadkaShift.h"
#include "../Source/Posadka35/PosadkaBulletinCafe.h"
#include "../Source/Posadka35/PosadkaShiftProps.h"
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


void Orders(const Mesh& M,int Number)
{
    double MaxZ=0.,MinZ=1.;
    int Address=0;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(std::abs(X)<=8. && std::abs(Y)<=5.5 && Z>=0 && Z<=.4);
        MaxZ=std::max(MaxZ,double(Z));
        MinZ=std::min(MinZ,double(Z));
        if (V.Color[0]==7 && V.Color[1]==21 && V.Color[2]==62)
        {
            ++Address;
            assert(V.Normal[2]<-.999 && Z<.005 && std::abs(X)<4.19);
        }
    }
    assert(MaxZ>.17 && MinZ==0.);
    assert(Number==35 ? Address>60:Address==0);
    assert(std::abs(Below(M,-5.,0.,1.)-.035)<.0001);
}

void Carrier(const Mesh& M)
{
    double MaxZ=0.,MinZ=1.;
    unsigned Feet=0;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const double R=std::hypot(X,Y);
        assert(R<=5. && Z>=0. && Z<=11.71);
        MaxZ=std::max(MaxZ,double(Z));MinZ=std::min(MinZ,double(Z));
        if (Z==0.f && R>2.) Feet|=1u<<((X>0. ? 2:0)+(Y>0.));
    }
    assert(Feet==15 && MinZ==0. && MaxZ>=11.);
    const double Tea=Below(M,0.,0.,12.);
    assert(Tea>8.2 && Tea<8.5);
}
}

int main(int argc,char** argv)
{
    namespace Props=PosadkaShift::Props;
    if (argc>2) return 2;
    const fs::path Out=argc==2 ? argv[1]:"";
    if (!Out.empty()) fs::create_directories(Out);
    std::puts("section,vertices,triangles,bytes");
    const auto Output=[&](const Mesh& M,const char* Name)
    {
        Inspect(M,Name);
        if (!Out.empty()) Export(M,Out/Name);
    };
    assert(Props::Ticket(33).Vertices.empty() && Props::Ticket(37).Vertices.empty());
    const auto Counter=PosadkaBulletin::Cafe::Room();
    for (int I=0;I<3;++I)
    {
        const int N=34+I;
        const double Y=-20.+I*14.;
        const auto Check=Props::Ticket(N);
        const std::string Name="ticket"+std::to_string(N)+".p35";
        Output(Check,Name.c_str());
        Orders(Check,N);
        Clear(Counter,{4.,Y-5.5,105.05},{20.,Y+5.5,105.45});
        for (double X:{7.,12.,17.}) assert(std::abs(Below(Counter,X,Y,107.)-105.)<.03);
    }
    const auto Cup=Props::Glass();
    Output(Cup,"glass.p35");
    Carrier(Cup);
    Clear(Counter,{0.,15.,105.05},{55.,25.,117.});
}
