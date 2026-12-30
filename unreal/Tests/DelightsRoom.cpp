// №30. Касса и зал с эстрадой. Габариты, контакты, просветы по реальным треугольникам.
// c++ -std=c++20 -O2 -UNDEBUG Tests/DelightsRoom.cpp -o DelightsRoom
// ./DelightsRoom [OUT] экспортирует статичный зал в hall.p35.
#include "../Source/Posadka35/PosadkaDelightsRoom.h"
#include "../Source/Posadka35/PosadkaDelightsStage.h"
#include "DelightsReview.h"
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
// Цель камеры может находиться внутри переносного реквизита, поэтому
// проверяем именно неподвижный зал. Коробка отсечения включает весь
// ожидаемый ход осей, выход нового плана за её пределы — ошибка теста.
int Cameras(const Mesh& M)
{
    struct Face { Point A,U,V; };
    std::vector<Face> Candidates;
    const auto Read=[&](std::size_t K)
    {
        const auto [X,Y,Z]=M.Vertices[M.Indices[K]].Position;
        return Point{X,Y,Z};
    };
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=Read(I),B=Read(I+1),C=Read(I+2);
        if (std::min({A.X,B.X,C.X})>405. || std::max({A.X,B.X,C.X})< -195. ||
            std::min({A.Y,B.Y,C.Y})>215. || std::max({A.Y,B.Y,C.Y})< -215. ||
            std::min({A.Z,B.Z,C.Z})>250. || std::max({A.Z,B.Z,C.Z})<104.01) continue;
        Candidates.push_back({A,Minus(B,A),Minus(C,A)});
    }
    assert(!Candidates.empty());
    const auto Dot=[](Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;};
    unsigned long long Seen=0;
    int Checks=0;
    for (int Hz:{30,60,120}) for (int Mix:{1,2,3})
    {
        auto N=DelightsReview::Start(Mix);
        for (int I=0;I<DelightsReview::Ticks;I+=120/Hz)
        {
            const auto Shot=PosadkaDelights::Camera(N.Show);
            assert(Shot.Cut>=48 && Shot.Cut<=61);
            Seen|=1ull<<Shot.Cut;
            const Point Eye{Shot.Eye.X,Shot.Eye.Y,Shot.Eye.Z},Aim{Shot.Target.X,Shot.Target.Y,Shot.Target.Z};
            for (const auto P:{Eye,Aim})
                assert(P.X>=-195. && P.X<=405. && std::abs(P.Y)<=215. && P.Z>=104.01 && P.Z<=250.);
            const Point Ray=Minus(Aim,Eye);
            assert(Dot(Ray,Ray)>100.);
            for (const auto& F:Candidates)
            {
                const auto P=Cross(Ray,F.V);
                const double D=Dot(F.U,P);
                if (std::abs(D)<1.e-8) continue;
                const auto T=Minus(Eye,F.A);
                const double U=Dot(T,P)/D;
                if (U<0. || U>1.) continue;
                const auto Q=Cross(T,F.U);
                const double V=Dot(Ray,Q)/D;
                if (V<0. || U+V>1.) continue;
                const double W=Dot(F.V,Q)/D;
                if (W<0. || W>1.) continue;
                std::fprintf(stderr,"Shot %d at %.3f s blocked at %.3f %.3f %.3f\n",
                    Shot.Cut,I/120.,Eye.X+Ray.X*W,Eye.Y+Ray.Y*W,Eye.Z+Ray.Z*W);
                assert(false);
            }
            ++Checks;
            DelightsReview::Next(N,I,Hz,Mix);
        }
        assert(N.Show.Review() && N.Show.Choice==Mix);
    }
    assert(Seen==(0x3fffull<<48));
    return Checks;
}
}
int main(int argc,char** argv)
{
    const auto M=PosadkaDelights::Set::Room();
    const auto Faces=M.Indices.size()/3;
    const auto Bytes=36*M.Vertices.size()+4*M.Indices.size();
    std::puts("name,vertices,triangles,bytes,counter_cm,stage_cm,ceiling_cm,axes_checked");
    std::printf("hall,%zu,%zu,%zu,%.3f,%.3f,%.3f,%d\n",M.Vertices.size(),Faces,Bytes,
                Below(M,50.,0.,120.),Below(M,340.,0.,260.),Below(M,121.,80.,428.),Cameras(M));
    std::fflush(stdout);
    Inspect(M,"hall");
    assert(Faces<=110000 && Bytes<6400000);
    // Свободный проход вдоль стойки и над ней, камера на стороне зала.
    Clear(M,{-185.,-205.,.1},{39.95,205.,265.});
    Clear(M,{108.1,-205.,.1},{205.,205.,265.});
    Clear(M,{39.97,-70.,104.001},{108.1,70.,265.});
    for (int X=45;X<=102;X+=5) for (int Y=-68;Y<=68;Y+=4)
        assert(std::abs(Below(M,X,Y,120.)-104.)<.001);
    // На обоих краях настила и в зоне центральной хореографии.
    Clear(M,{300.,-112.,60.001},{545.,112.,260.});
    for (int X=304;X<=600;X+=8) for (int Y=-89;Y<=89;Y+=5)
        assert(std::abs(Below(M,X,Y,260.)-60.)<.001);
    for (double X:{-177.,0.,188.}) for (double Y:{-153.,0.,167.})
    {
        assert(std::abs(Below(M,X,Y,1.))<=.16);
        assert(std::abs(Below(M,X,Y,428.)-425.)<.001);
    }
    if (argc==2)
    {
        fs::create_directories(argv[1]);
        Export(M,fs::path(argv[1])/"hall.p35");
    }
}
