// №84. Проверка собранного селектора, обоих состояний ламп и экрана.
#include "../Source/Posadka35/PosadkaPriceScene.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace P=PosadkaPrice;
namespace W=PosadkaWharf;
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
    const char* Names[]{"selector","keycap","call","live","phone","record"};
    const auto Bytes=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Part==W::Hatch ? "frost":Names[Part-P::Selector],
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

void Check()
{
    std::array<Mesh,P::Total> Parts;
    std::array<Box,P::Total> B;
    std::size_t Bytes=0;
    for (int I=P::Selector;I<P::Total;++I)
    {
        Parts[I]=P::Part(I);
        Bytes+=Measure(Parts[I],I,B[I]);
    }
    // Измеряем только добавленные вершины и треугольники неподвижного
    // стекла. В №83 позади движущейся тени была деревянная основа.
    const auto Original=W::Part(W::Hatch),Shadow=W::Part(W::Shadow);
    auto Pane=P::Part(W::Hatch);
    Pane.Vertices.erase(Pane.Vertices.begin(),Pane.Vertices.begin()+Original.Vertices.size());
    Pane.Indices.erase(Pane.Indices.begin(),Pane.Indices.begin()+Original.Indices.size());
    for (auto& J:Pane.Indices)
    {
        assert(J>=Original.Vertices.size());
        J-=Mesh::Index(Original.Vertices.size());
    }
    Box Glass;
    Bytes+=Measure(Pane,W::Hatch,Glass);
    assert(Glass.MinX>200.46 && Glass.MaxX<200.54);
    assert(Glass.MinY<=-48. && Glass.MaxY>=48. && Glass.MinZ<=112. && Glass.MaxZ>=198.);
    for (const auto& V:Shadow.Vertices) assert(V.Position[0]+1.<Glass.MinX);
    assert(Bytes<3*1024*1024);
    assert(P::Part(P::Total).Vertices.empty());
    const auto& S=B[P::Selector];
    assert(B[P::Recorder].MinZ==95.);
    int Pads=0;
    for (const auto& V:Parts[P::Selector].Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        if (X<=94. && Y<68. && Z>89.) assert(Z>=95.);
        if (Z==95.f && X<66.) ++Pads;
    }
    assert(Pads>0);
    const auto A=P::Part(W::Archive),D=P::Part(W::Drive);
    for (const auto& V:A.Vertices) assert(V.Position[1]>S.MaxY+1.);
    for (const auto& V:D.Vertices)
        assert(37.+V.Position[1]<S.MinY-1.);
    for (int X=-6;X<=6;++X) for (int Y=-6;Y<=6;++Y)
    {
        const double Z=Surface(Parts[P::Keycap],P::KeyTop.X+.5*X,P::KeyTop.Y+.5*Y);
        assert(std::abs(Z-P::KeyTop.Z)<1.e-5);
        assert(Z-.3>Surface(Parts[P::Selector],P::KeyTop.X+.5*X,P::KeyTop.Y+.5*Y));
    }
    for (int I=P::Selector;I<P::Total;++I) if (I!=P::Keycap)
        for (const auto& V:Parts[I].Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            if (std::hypot(X-P::KeyTop.X,Y-P::KeyTop.Y)<8.) assert(Z<=99.3);
        }
    for (int I:{P::CallLight,P::LiveLight})
    {
        const double Y=I==P::LiveLight ? 61.:54.;
        const double Idle=Surface(Parts[P::Selector],53.,Y);
        assert(Idle>100. && Surface(Parts[I],53.,Y)>Idle+.02);
    }
    assert(Surface(Parts[P::RecordLight],41.43,-42.)>Surface(Parts[P::Recorder],41.43,-42.));
}
}
int main()
{
    std::puts("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z");
    Check();
}
