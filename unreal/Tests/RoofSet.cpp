// №86. Геометрия крыши, фаски и нормали, люк и лента.
#include "../Source/Posadka35/PosadkaRoofScene.h"

#include "../Source/Posadka35/PosadkaRoofStage.h"
#include "RoofReview.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace G=PosadkaRoof;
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
    const char* Names[]{"base","city","plant","signals","host","lug","cabinet","lid","streamer","keycap"};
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

double Angle(double A) {return A*3.141592653589793/180.;}

void Motion(int Hz,bool Hit,const Mesh& Fabric)
{
    G::Take V;
    V.Now=G::Phase::Listen;V.Clock=18.;
    double Low=100.,Rise=0.;
    for (int I=0;V.Now==G::Phase::Listen;++I)
    {
        const double Tilt=Angle(G::Pitch(V,G::Lid));
        const double Spin=Angle(G::Turn(V,G::Streamer)),Dip=Angle(G::Pitch(V,G::Streamer));
        assert(Tilt>=Angle(-24.01) && Tilt<=0.);
        Rise=std::max(Rise,-Tilt);
        // Переносим ленту в систему движущегося люка.
        for (const auto& U:Fabric.Vertices)
        {
            const auto [X,Y,Z]=U.Position;
            const double D=X*std::cos(Dip)-Z*std::sin(Dip);
            const double A=G::Vane.X-G::Hinge.X+D*std::cos(Spin)-Y*std::sin(Spin);
            const double B=G::Vane.Y-G::Hinge.Y+D*std::sin(Spin)+Y*std::cos(Spin);
            const double H=G::Vane.Z-G::Hinge.Z+X*std::sin(Dip)+Z*std::cos(Dip);
            const double L=A*std::cos(Tilt)+H*std::sin(Tilt),Q=H*std::cos(Tilt)-A*std::sin(Tilt);
            assert(Q>2.); // штамповки и табличка
            const double Gap=std::max({Q-7.98,std::abs(B)-10.1,std::abs(L+35.)-1.38});
            Low=std::min(Low,Gap);
        }
        V.Advance(1./Hz,0,Hit && I==37*Hz/10);
    }
    std::fprintf(stderr,"%d Hz hit %d conservative cloth clearance %.3f cm\n",Hz,int(Hit),Low);
    assert(Rise>=Angle(23.) && Low>0. && V.Matched==Hit && G::Pitch(V,G::Lid)==0.);
}

// Проверка центра камеры по группам треугольников, укрупнение
// консервативное. Движущиеся предметы проверяем в их локальной системе.
void Cameras(const std::array<Mesh,G::Total>& Parts,const std::array<Box,G::Total>& Bounds)
{
    std::array<std::vector<Box>,G::Total> Regions;
    for (int J=0;J<G::Total;++J)
    {
        const auto& M=Parts[J];
        for (std::size_t I=0;I<M.Indices.size();++I)
        {
            if (I%96==0) Regions[J].push_back({});
            const auto P=At(M,I);
            Regions[J].back().Add(P.X,P.Y,P.Z);
        }
    }
    const auto Clear=[](const Box& B,Point P)
    {
        return std::max({P.X-B.MaxX,P.Y-B.MaxY,P.Z-B.MaxZ,B.MinX-P.X,B.MinY-P.Y,B.MinZ-P.Z})>5.;
    };
    for (int Plan:{1,10,15,20})
    {
        auto N=RoofReview::Start(Plan);
        for (int I=0;I<RoofReview::Ticks;++I)
        {
            const auto& V=N.Roof;
            const auto Eye=G::Camera(V).Eye;
            for (int J=0;J<G::Total;++J)
            {
                const auto P=G::Place(V,J);
                const double A=Angle(G::Turn(V,J)),T=Angle(G::Pitch(V,J));
                const double X=Eye.X-P.X,Y=Eye.Y-P.Y,Z=Eye.Z-P.Z;
                const double F=X*std::cos(A)+Y*std::sin(A);
                const Point L{F*std::cos(T)+Z*std::sin(T),Y*std::cos(A)-X*std::sin(A),Z*std::cos(T)-F*std::sin(T)};
                if (Clear(Bounds[J],L)) continue;
                for (const auto& B:Regions[J]) assert(Clear(B,L));
            }
            RoofReview::Next(N,Plan,I,120);
        }
    }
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
    Cameras(Parts,B);
    assert(Bytes<20*1024*1024);
    assert(B[G::Lid].MinX+G::Hinge.X>52.99 && B[G::Lid].MaxY+G::Hinge.Y<88.);
    for (int I=-5;I<=5;++I) for (int J=-5;J<=5;++J)
    {
        const double X=G::KeyTop.X+I*.6,Y=G::KeyTop.Y+J*.6;
        assert(Surface(Parts[G::Keycap],X,Y)==100.);
        assert(Surface(Parts[G::Cabinet],X,Y)<99.3);
    }
    assert(Surface(Parts[G::Cabinet],51.,102.)>=96.);
    assert(Surface(Parts[G::Cabinet],51.,119.)>=95.);
    for (int Hz:{30,60,120}) for (bool Hit:{false,true}) Motion(Hz,Hit,Parts[G::Streamer]);
}
}
int main()
{
    std::puts("mesh,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z");
    Check();
}
