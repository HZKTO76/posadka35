// №85. Геометрия сцены, фаски и нормали, оси и клиренс обеих катушек.
#include "../Source/Posadka35/PosadkaGraceScene.h"
#include "../Source/Posadka35/PosadkaGraceStage.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace G=PosadkaGrace;
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Mesh;

Point At(const Mesh& M,std::size_t K)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(K)).Position;
    return {X,Y,Z};
}
double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}

struct Box
{
    double MinX=1.e4,MaxX=-1.e4,MinY=1.e4,MaxY=-1.e4,MinZ=1.e4,MaxZ=-1.e4;
    void Add(double X,double Y,double Z)
    {
        MinX=std::min(MinX,X);MaxX=std::max(MaxX,X);
        MinY=std::min(MinY,Y);MaxY=std::max(MaxY,Y);
        MinZ=std::min(MinZ,Z);MaxZ=std::max(MaxZ,Z);
    }
};

std::size_t Measure(const Mesh& M,int Part,Box& B)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Normal;
        assert(std::abs(X*X+Y*Y+Z*Z-1.)<1.e-4);
        for (float A:V.UV) assert(A>=-13.f && A<=-12.f);
        for (float A:V.Position) assert(std::isfinite(A));
        B.Add(V.Position[0],V.Position[1],V.Position[2]);
    }
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto A=At(M,K),N=Cross(Minus(At(M,K+1),A),Minus(At(M,K+2),A));
        double D=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[K+J]).Normal;
            D+=Dot(N,{X,Y,Z});
        }
        if (!(D<0. && Dot(N,N)>1.e-15)) std::fprintf(stderr,"part %d at %g %g %g dot %g area %g\n",Part,A.X,A.Y,A.Z,D,Dot(N,N));
        assert(D<0. && Dot(N,N)>1.e-15);
    }
    const char* Names[]{"suite","city","gallery","table","lamps","host","deck","supply","takeup","keycap"};
    const auto Bytes=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Names[Part],
        M.Vertices.size(),M.Indices.size()/3,Bytes,B.MinX,B.MaxX,B.MinY,B.MaxY,B.MinZ,B.MaxZ);
    std::fflush(stdout);
    return Bytes;
}

// Максимальная высота реального треугольника под вертикальным лучом.
double Surface(const Mesh& M,double X,double Y)
{
    double Top=-1.e4;
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto A=At(M,K),U=Minus(At(M,K+1),A),V=Minus(At(M,K+2),A);
        const double D=U.X*V.Y-U.Y*V.X;
        if (std::abs(D)<1.e-12) continue;
        const double F=((X-A.X)*V.Y-(Y-A.Y)*V.X)/D;
        const double G=((Y-A.Y)*U.X-(X-A.X)*U.Y)/D;
        if (F>=-1.e-7 && G>=-1.e-7 && F+G<=1.+1.e-7)
            Top=std::max(Top,A.Z+F*U.Z+G*V.Z);
    }
    return Top;
}

void Motion(int Hz,int Pick)
{
    G::Take V;
    V.Now=G::Phase::Listen;V.Pick=Pick;
    const double Center=V.First()+.25;
    for (int Frame=1;Frame<=int(std::ceil(Center*Hz));++Frame)
    {
        const double Dt=1./Hz;
        const auto Prev=V;
        V.Advance(Dt,0,false);
        for (auto I:{G::Supply,G::Takeup})
        {
            const double R=I==G::Supply ? G::SupplyRadius:G::TakeupRadius;
            const double D=G::Turn(Prev,I)-G::Turn(V,I);
            assert(std::abs(D*R*3.141592653589793/180.-19.05*Dt)<1.e-7);
        }
    }
    V.T=Center;
    assert(V.Window() && std::abs(G::Turn(V,G::Takeup))<1.e-8);
    V.Advance(1./Hz,0,true);
    assert(V.Matched);
    double Travel=0.;
    while (V.Now==G::Phase::Listen)
    {
        for (auto I:{G::Supply,G::Takeup}) assert(std::abs(G::Turn(V,I))<1.e-8);
        Travel=std::max(Travel,-G::Place(V,G::Keycap).Z);
        V.Advance(1./Hz,0,false);
    }
    assert(std::abs(Travel-.3)<1.e-6);
}

void Check()
{
    std::array<Mesh,G::Total> Parts;
    std::array<Box,G::Total> B;
    std::size_t Bytes=0;
    for (int I=0;I<G::Total;++I)
    {
        Parts[I]=G::Part(I);
        Bytes+=Measure(Parts[I],I,B[I]);
    }
    for (double Y:{13.,77.}) for (double X:{39.,88.})
        assert(std::abs(Surface(Parts[G::Table],X,Y)-95.)<1.e-5);
    // Горизонтальный верх под пальцами, включая утопленное положение.
    for (int J=-6;J<=6;++J) for (int K=-6;K<=6;++K)
    {
        const double X=G::KeyTop.X+.5*J,Y=G::KeyTop.Y+.5*K;
        const double Top=Surface(Parts[G::Keycap],X,Y);
        assert(std::abs(Top-G::KeyTop.Z)<1.e-5 && Top-.30>Surface(Parts[G::Deck],X,Y));
    }
    // Полный оборот, в том числе загиб скотча на наружном краю.
    for (auto I:{G::Supply,G::Takeup})
    {
        for (const auto& V:Parts[I].Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            assert(std::hypot(X,Y)<13.30 && Z>=.169 && Z<=4.331);
        }
    }
    for (const auto& V:Parts[G::Deck].Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        if (std::hypot(X-G::KeyTop.X,Y-G::KeyTop.Y)<8.) assert(Z<=99.30);
        if (Z>101.65 && Z<102.4)
            for (auto H:{G::SupplyHub,G::TakeupHub}) assert(std::hypot(X-H.X,Y-H.Y)>13.30);
    }
    assert(Surface(Parts[G::Takeup],-10.,0.)>2.2);
    assert(Surface(Parts[G::Deck],G::CueMark.X-.3,G::CueMark.Y)>102.24);
    for (int Hz:{30,60,120}) for (int Pick:{1,2}) Motion(Hz,Pick);
    assert(Bytes<14*1024*1024);
    assert(G::Part(G::Total).Vertices.empty());
}

}
int main()
{
    std::puts("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z");
    Check();
}
