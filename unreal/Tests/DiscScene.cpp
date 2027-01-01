// №93. Контроль сетки, зазора под разъёмом диска и полного хода маятника.
#include "../Source/Posadka35/PosadkaDiscScene.h"
#include "../Source/Posadka35/PosadkaDiscPose.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace D=PosadkaDisc;
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;

Point At(const Mesh& M,std::size_t K)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(K)).Position;
    return {X,Y,Z};
}
double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}

struct Bounds
{
    double X=1.e4,U=-1.e4,Y=1.e4,V=-1.e4,Z=1.e4,W=-1.e4;
    void Add(Point P)
    {
        X=std::min(X,P.X);U=std::max(U,P.X);
        Y=std::min(Y,P.Y);V=std::max(V,P.Y);
        Z=std::min(Z,P.Z);W=std::max(W,P.Z);
    }
};

Bounds Check(const Mesh& M,int Piece)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    Bounds B;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Normal;
        assert(std::abs(X*X+Y*Y+Z*Z-1.)<1.e-4);
        for (float A:V.UV) assert(A>=-13.f && A<=-12.f);
        for (float A:V.Position) assert(std::isfinite(A));
        B.Add({V.Position[0],V.Position[1],V.Position[2]});
    }
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto A=At(M,K),N=Cross(Minus(At(M,K+1),A),Minus(At(M,K+2),A));
        double Dn=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices.at(M.Indices[K+J]).Normal;
            Dn+=Dot(N,{X,Y,Z});
        }
        if (!(Dn<0. && Dot(N,N)>1.e-15))
            std::fprintf(stderr,"piece %d triangle %zu at %g %g %g dot %g area %g\n",Piece,K/3,A.X,A.Y,A.Z,Dn,Dot(N,N));
        assert(Dn<0. && Dot(N,N)>1.e-15);
    }
    constexpr const char* Names[D::Total]={"suite","city","gallery","table","lamps","host","drive","clock_case","pendulum"};
    const auto Bytes=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Names[Piece],
        M.Vertices.size(),M.Indices.size()/3,Bytes,B.X,B.U,B.Y,B.V,B.Z,B.W);
    return B;
}

// Если даже описанный вокруг треугольника параллелепипед вне зоны
// движения детали, то зазор сохраняется и на промежуточных кадрах.
void Clear(const Mesh& M,Bounds Zone)
{
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        Bounds B;
        for (int J=0;J<3;++J) B.Add(At(M,K+J));
        assert(B.U<=Zone.X || B.X>=Zone.U || B.V<=Zone.Y || B.Y>=Zone.V || B.W<=Zone.Z || B.Z>=Zone.W);
    }
}

double Surface(const Mesh& M,double X,double Y)
{
    double Top=-1.e4;
    for (std::size_t K=0;K<M.Indices.size();K+=3)
    {
        const auto A=At(M,K),U=Minus(At(M,K+1),A),V=Minus(At(M,K+2),A);
        const double Det=U.X*V.Y-U.Y*V.X;
        if (std::abs(Det)<1.e-12) continue;
        const double F=((X-A.X)*V.Y-(Y-A.Y)*V.X)/Det;
        const double G=((Y-A.Y)*U.X-(X-A.X)*U.Y)/Det;
        if (F>=-1.e-7 && G>=-1.e-7 && F+G<=1.+1.e-7)
            Top=std::max(Top,A.Z+F*U.Z+G*V.Z);
    }
    return Top;
}

void Slide(const Mesh& Table,const Mesh& Lamps,Bounds Disk)
{
    assert(Disk.Z==0. && Disk.W>.93 && Disk.W<1.1);
    assert(Disk.U-Disk.X>=10. && Disk.V-Disk.Y>6.98);
    D::Take V;
    V.Now=D::Phase::Grab;
    Bounds Travel;
    for (int I=0;I<=6*120;++I)
    {
        V.Clock=V.T=I/120.;
        const auto P=D::DiskPlace(V);
        assert(P.Z>=95.);
        Travel.Add({P.X+Disk.X,P.Y+Disk.Y,P.Z});
        Travel.Add({P.X+Disk.U,P.Y+Disk.V,P.Z+Disk.W});
    }
    V.T=0.;
    const auto Start=D::DiskPlace(V);
    V.T=3.2;
    const auto End=D::DiskPlace(V);
    assert(Start.X==47. && Start.Y==28. && Start.Z==95.);
    assert(End.X==38. && End.Y==37. && End.Z==95.);
    Clear(Table,Travel);
    Clear(Lamps,Travel);
    // Центр и передние углы на опоре. Под задним торцом при съёме
    // остаются два сантиметра для захода пальца под разъём.
    for (int K=0;K<=9;++K)
    {
        V.T=2.4+K/15.;
        const auto [X,Y,Z]=D::DiskPlace(V);
        assert(Z==95.);
        for (double DX:{0.,Disk.U-.1})
            for (double DY:{Disk.Y+.1,0.,Disk.V-.1})
                assert(std::abs(Surface(Table,X+DX,Y+DY)-95.)<1.e-5);
    }
    assert(std::abs(Surface(Table,47.+Disk.X,28.)-95.)<1.e-5);
    assert(38.+Disk.X<=33.);
    Clear(Table,{38.+Disk.X,35.,37.+Disk.Y,37.+Disk.V,91.,95.});
}

void Swing(const Mesh& Case,Bounds Bob)
{
    // Консервативная огибающая: ±9° вокруг Y, вся длина от оси
    // до нижнего конца резьбы. Запас до гирь и задней стенки.
    for (int I=0;I<=180;++I)
    {
        const double T=I/120.;
        assert(std::abs(D::Swing(T))<=9. && std::abs(D::Swing(T)-D::Swing(T+1.5))<1.e-9);
    }
    const double S=std::sin(9.*Pi/180.);
    const double X=std::max(Bob.U,-Bob.X),Z=std::max(Bob.W,-Bob.Z);
    assert(Bob.Z<=-67. && X>9. && Bob.Y<-2.);
    Clear(Case,{208.-X-S*Z,208.+X+S*Z,382.+Bob.Y-.2,382.+Bob.V,176.+Bob.Z-X*S,176.+Bob.W+X*S});
}
}
int main()
{
    std::puts("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z");
    std::array<Mesh,D::Total> Parts;
    std::array<Bounds,D::Total> Boxes;
    for (int I=0;I<D::Total;++I)
    {
        Parts[I]=D::Part(I);
        Boxes[I]=Check(Parts[I],I);
    }
    assert(D::Part(D::Total).Vertices.empty());
    Slide(Parts[D::Table],Parts[D::Lamps],Boxes[D::Drive]);
    Swing(Parts[D::ClockCase],Boxes[D::Pendulum]);
}
