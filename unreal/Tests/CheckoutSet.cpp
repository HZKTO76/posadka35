// №33. Контрольный экспорт в тех же координатах, что у стойки Room::Desk.
#include "../Source/Posadka35/PosadkaCheckoutSet.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace
{
namespace fs=std::filesystem;
using namespace PosadkaCheckout::Set;
using PosadkaStory::Handset::Point;
using namespace PosadkaStory::FirstDeck::Detail;

void Export(const Mesh& M,const fs::path& File)
{
    std::ofstream Out(File,std::ios::binary);
    Out.exceptions(std::ios::badbit | std::ios::failbit);
    const std::uint32_t Head[]{0x4d353350,1,1,1,std::uint32_t(M.Vertices.size()),std::uint32_t(M.Indices.size())};
    static_assert(sizeof(M.Vertices[0])==36);
    Out.write(reinterpret_cast<const char*>(Head),sizeof(Head));
    Out.write(reinterpret_cast<const char*>(M.Vertices.data()),M.Vertices.size()*sizeof(M.Vertices[0]));
    Out.write(reinterpret_cast<const char*>(M.Indices.data()),M.Indices.size()*sizeof(M.Indices[0]));
    Out.close();
}

void Measure(const Mesh& M,const char* Name,bool Moving)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double X0=0.,X1=-1.e3,Y1=0.,Z0=1.e3,Z1=0.,Gap=1.e3;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1.)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        X0=std::min(X0,double(X)); X1=std::max(X1,double(X));
        Y1=std::max(Y1,std::abs(double(Y)));
        Z0=std::min(Z0,double(Z)); Z1=std::max(Z1,double(Z));
        Gap=std::min(Gap,std::hypot(X-Button.X,Y-Button.Y,Z-Button.Z));
        if (Moving && std::abs(Y)>103.9) assert(std::abs(X+218.)<1.14);
    }
    // Короб и направляющие не заходят в вертикальный канал.
    int Bad=0;
    for (size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto Read=[&](int J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[I+J]).Position;
            return Point{X,Y,Z};
        };
        const auto A=Read(0),B=Read(1),C=Read(2);
        const auto N=Cross(Minus(B,A),Minus(C,A));
        double Sum=0.;
        for (int J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            Sum+=N.X*X+N.Y*Y+N.Z*Z;
        }
        if (Sum>=0. || N.X*N.X+N.Y*N.Y+N.Z*N.Z<1.e-13)
        {
            if (Bad<4) std::fprintf(stderr,"%s #%zu %.3f %.3f %.3f dot %.4g\n",Name,I,A.X,A.Y,A.Z,Sum);
            ++Bad;
        }
        if (!Moving)
        {
            const bool Left=std::max({A.Y,B.Y,C.Y})<=-106.4;
            const bool Right=std::min({A.Y,B.Y,C.Y})>=106.4;
            const double R=std::max({A.Z,B.Z,C.Z})<230. ? 1.21:1.78;
            assert(Left || Right || std::min({A.X,B.X,C.X})>=-218.+R || std::max({A.X,B.X,C.X})<=-218.-R);
        }
    }
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f\n",Name,M.Vertices.size(),M.Indices.size()/3,
        M.Vertices.size()*36+M.Indices.size()*4,X0,X1,Y1,Z0,Z1);
    std::fflush(stdout);
    assert(!Bad && X1< -198.);
    if (Moving)
    {
        assert(Z0==0. && Z1>230. && X0> -219.78 && X1< -216.22 && Y1<=106.4 && Lift>=217.);
    }
    else assert(Gap<.001 && Z1>=270. && Z1<=290. && Z0>=-10. && X0>=-720. && X0<=-690. && Y1>=450. && Y1<480.);
}
double TraceX(const Mesh& M,Point Origin,Point Towards)
{
    // X ближайшей поверхности. Лучи из вестибюля идут в сторону улицы.
    const auto Ray=Minus(Towards,Origin);
    const auto Dot=[](Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;};
    double Best=-1.e6;
    for (size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto VertexAt=[&](int J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[K+J]].Position;
            return Point{X,Y,Z};
        };
        const auto A=VertexAt(0),U=Minus(VertexAt(1),A),V=Minus(VertexAt(2),A);
        const auto To=Minus(Origin,A),P=Cross(Ray,V),Q=Cross(To,U);
        const double Det=Dot(U,P);
        if (std::abs(Det)<1.e-10) continue;
        const double S=Dot(To,P)/Det,T=Dot(Ray,Q)/Det,D=Dot(V,Q)/Det;
        if (S<-.00001 || T<-.00001 || S+T>1.00001 || D<0.) continue;
        Best=std::max(Best,Origin.X+D*Ray.X);
    }
    return Best;
}

void View(const Mesh& A,const Mesh& B)
{
    // В кадре со стойки на вход за поднятой роллетой должен быть двор.
    // Ящики или ограда должны скрываться при закрытии.
    const Point Eye{-36.,-6.,165.},Offset{0.,0.,Lift};
    for (double Z:{89.,112.,148.,184.}) for (int J=-3;J<=3;++J)
    {
        const Point Aim{-218.,33.*J,Z};
        const double Yard=TraceX(A,Eye,Aim);
        assert(Yard>=-704. && Yard<-241.);
        assert(TraceX(B,Minus(Eye,Offset),Minus(Aim,Offset))<Yard);
        const double Closed=TraceX(B,Eye,Aim);
        assert(Closed>=-218. && Closed<-216.);
    }
    // В перебивке на кнопку корпус или короб не должны перекрывать грибок.
    assert(std::abs(TraceX(A,{-155.,-94.,137.},Button)-Button.X)<.01);
}
}

int main(int argc,char** argv)
{
    if (argc>2) return 2;
    std::puts("part,vertices,triangles,bytes,x_min,x_max,abs_y,z_min,z_max");
    const auto A=Frame(),B=Shutter();
    Measure(A,"frame",false);
    Measure(B,"shutter",true);
    assert(A.Indices.size()+B.Indices.size()<3*90000);
    View(A,B);
    if (argc==2)
    {
        const fs::path Dir=argv[1];
        fs::create_directories(Dir);
        Export(A,Dir/"frame.p35");
        Export(B,Dir/"shutter.p35");
    }
}
