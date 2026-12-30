// Из unreal/: c++ -std=c++20 -O2 -UNDEBUG Tests/BulletinCafe.cpp -o BulletinCafe
// ./BulletinCafe [OUT] — кафе и пульт в см исходных сеток.
#include "../Source/Posadka35/PosadkaBulletinStage.h"
#include "../Source/Posadka35/PosadkaBulletinCafe.h"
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

double Dot(Point A,Point B)
{
    return A.X*B.X+A.Y*B.Y+A.Z*B.Z;
}

// Пересечение луча с ближайшим треугольником в обеих ориентациях.
// При попадании именно в заданную точку на стекле параметр равен 1.
double Ray(const Mesh& M,Point Eye,Point Target)
{
    const Point D=Minus(Target,Eye);
    double Near=1.e6;
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto At=[&](int Offset)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[K+Offset]].Position;
            return Point{X,Y,Z};
        };
        const auto A=At(0),B=Minus(At(1),A),C=Minus(At(2),A),P=Cross(D,C);
        const double Div=Dot(B,P);
        if (std::abs(Div)<1.e-9) continue;
        const auto E=Minus(Eye,A);
        const double U=Dot(E,P)/Div;
        if (U<-.0000001 || U>1.0000001) continue;
        const auto Q=Cross(E,B);
        const double V=Dot(D,Q)/Div;
        if (V<-.0000001 || U+V>1.0000001) continue;
        const double T=Dot(C,Q)/Div;
        if (T>0.) Near=std::min(Near,T);
    }
    return Near;
}

void ScreenTest(const Mesh& Bar)
{
    namespace B=PosadkaBulletin;
    static_assert(B::Screen.X==170. && B::Screen.Y==0. && B::Screen.Z==174.);
    const auto Probe=[&](Point Eye)
    {
        for (double U:{-52.,-26.,0.,26.,52.}) for (double V:{-29.25,0.,29.25})
        {
            const double Hit=Ray(Bar,Eye,{170.,U,174.+V});
            if (std::abs(Hit-1.)>=1.e-6)
                std::fprintf(stderr,"Blocked %.2f %.2f %.2f -> %.2f %.2f @ %.8f\\n",Eye.X,Eye.Y,Eye.Z,U,V,Hit);
            assert(std::abs(Hit-1.)<1.e-6);
        }
    };
    Probe({-160.,-100.,158.});
    Probe({-40.,10.,162.});
    for (const auto P:{B::Phase::Lead,B::Phase::Faces})
        for (double S:{0.,1.5,3.})
        {
            B::Take View;
            View.Now=P;
            View.T=S;
            const auto O=B::Camera(View).Eye;
            Probe({O.X,O.Y,O.Z});
        }
    B::Take Replay;
    Replay.Now=B::Phase::Replay;
    const auto O=B::Camera(Replay).Eye;
    assert(Ray(Bar,{O.X,O.Y,O.Z},{B::Pad.X-5.8,B::Pad.Y,B::Pad.Z+2.22})>1.);
}
}

int main(int argc,char** argv)
{
    using namespace PosadkaBulletin::Cafe;
    if (argc>2) return 2;
    const fs::path Out=argc==2 ? argv[1]:"";
    if (!Out.empty()) fs::create_directories(Out);
    std::puts("section,vertices,triangles,bytes");
    const auto Bar=Room(),Control=Remote();
    const auto Output=[&](const Mesh& M,const char* Name)
    {
        Inspect(M,Name);
        if (!Out.empty()) Export(M,Out/Name);
    };
    Output(Bar,"cafe.p35");
    Output(Control,"remote.p35");
    ScreenTest(Bar);
    Clear(Bar,{-220.,-3.,1.},{-113.,88.,195.});
    Clear(Bar,{0.,-20.,105.05},{24.,20.,199.});
    Clear(Bar,{-175.,-113.,145.},{-145.,-81.,178.});
    Clear(Bar,{36.,-29.,125.},{72.,5.,180.});
    Clear(Bar,{-65.,-29.,1.},{-8.,45.,196.});
    Clear(Bar,{168.8,-51.999,144.75},{170.,51.999,203.25});
    for (double X:{3.,12.,21.}) for (double Y:{-16.,-6.,15.})
        assert(std::abs(Below(Bar,X,Y,124.)-105.)<.02);
    assert(std::abs(Below(Control,-5.8,0.,4.)-2.22)<.001);
    unsigned Feet=0;
    for (const auto& V:Control.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(std::abs(X)<=9.61 && std::abs(Y)<=2.47 && Z>=0 && Z<=2.24);
        if (Z==0.f) Feet|=1u<<((X>0 ? 2:0)+(Y>0));
    }
    assert(Feet==15);
}
