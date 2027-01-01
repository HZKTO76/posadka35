// №93. Опора на мосту, просветы до патруля и реки на двух реальных сетках.
#include "../Source/Posadka35/PosadkaCrossBridge.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;

double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
Point Read(const float* V){return {V[0],V[1],V[2]};}

void Check(const char* Name,const Mesh& M)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    std::set<unsigned> Colours;
    std::set<std::pair<float,float>> Finishes;
    for (const auto& V:M.Vertices)
    {
        for (float X:V.Position) assert(std::isfinite(X));
        const auto N=Read(V.Normal);
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        for (float X:V.UV) assert(X>=-13.f && X<=-12.f);
        assert(V.Color[3]==255);
        Colours.insert((V.Color[0]<<16)+(V.Color[1]<<8)+V.Color[2]);
        Finishes.emplace(V.UV[0],V.UV[1]);
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]);
        const auto& B=M.Vertices.at(M.Indices[I+1]);
        const auto& C=M.Vertices.at(M.Indices[I+2]);
        const auto U=Read(A.Position),V=Read(B.Position),W=Read(C.Position);
        const auto N=Cross(Minus(V,U),Minus(W,U));
        const auto D=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(C.Normal)));
        assert(Dot(N,N)>1.e-15 && Dot(N,D)<0.);
        // Включаем полную площадь граней, оставляя до двух мм для швов.
        const auto Clear=[&](Point Lo,Point Hi)
        {
            return std::min({U.X,V.X,W.X})>Hi.X || std::max({U.X,V.X,W.X})<Lo.X ||
                   std::min({U.Y,V.Y,W.Y})>Hi.Y || std::max({U.Y,V.Y,W.Y})<Lo.Y ||
                   std::min({U.Z,V.Z,W.Z})>Hi.Z || std::max({U.Z,V.Z,W.Z})<Lo.Z;
        };
        assert(Clear({-220.,-125.,.2},{300.,125.,260.}));
        assert(Clear({600.,-510.,.2},{1200.,-221.,260.}));
    }
    assert(Colours.size()>80 && Finishes.size()>5);
    std::printf("%s,%zu,%zu,%zu,%zu\n",Name,M.Vertices.size(),M.Indices.size()/3,
        Colours.size(),Finishes.size());
}

// Доля отрезка до первого касания, в том числе при попадании на ребро.
double Hit(const Mesh& M,Point Eye,Point Target)
{
    const auto D=Minus(Target,Eye);
    double Best=1.;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int J){return Read(M.Vertices[M.Indices[I+J]].Position);};
        const auto A=At(0),B=Minus(At(1),A),C=Minus(At(2),A);
        const auto P=Cross(D,C);
        const double Det=Dot(P,B);
        if (std::abs(Det)<1.e-12) continue;
        const auto E=Minus(Eye,A);
        const double U=Dot(E,P)/Det;
        if (U<0. || U>1.) continue;
        const auto Q=Cross(E,B);
        const double V=Dot(Q,D)/Det;
        if (V<0. || U+V>1.) continue;
        const double T=Dot(Q,C)/Det;
        if (T>0.) Best=std::min(Best,T);
    }
    return Best;
}

// Проверяем реальные грани в окне прыжка и гребков, включая треугольники,
// пересекающие его границу. Слишком длинная диагональ снова даст крупные
// многоугольники на воде даже при большом числе вершин вдали.
void Water(const Mesh& M)
{
    constexpr double Level=PosadkaCross::Bridge::Detail::Level;
    static_assert(Level==-635.);
    int Count=0;
    double Longest=0.,Height=0.,Slope=0.;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int J){return Read(M.Vertices[M.Indices[I+J]].Position);};
        const auto A=At(0),B=At(1),C=At(2);
        if (std::min({A.X,B.X,C.X})>300. || std::max({A.X,B.X,C.X})< -300. ||
            std::min({A.Y,B.Y,C.Y})>1000. || std::max({A.Y,B.Y,C.Y})<300.) continue;
        ++Count;
        for (int J=0;J<3;++J)
        {
            const auto& V=M.Vertices[M.Indices[I+J]];
            const auto& W=M.Vertices[M.Indices[I+(J+1)%3]];
            const auto Edge=Minus(Read(V.Position),Read(W.Position));
            Height=std::max(Height,std::abs(V.Position[2]-Level));
            Longest=std::max(Longest,std::sqrt(Dot(Edge,Edge)));
            assert(V.Normal[2]>.99f);
            Slope=std::max(Slope,std::hypot(double(V.Normal[0]),double(V.Normal[1])));
            for (int K=0;K<3;++K) assert(std::abs(V.Color[K]-W.Color[K])<=6);
        }
    }
    assert(Count>8000 && Longest<20. && Height>.46 && Height<1. && Slope>.046 && Slope<.12);
    // По обе стороны точки входа и вдоль пути Утюга не должно быть дыр
    // или ступеньки между участками разного разрешения.
    double Entry=0.;
    for (double X:{90.,-88.}) for (double Y:{495.,509.32,510.,524.,540.,630.,730.,820.})
    {
        const double T=Hit(M,{X,Y,Level+5.},{X,Y,Level-5.});
        assert(std::abs(T-.5)<.10);
        if (Y<525.) Entry=std::max(Entry,10.*std::abs(T-.5));
    }
    assert(Entry<.8);
    std::fprintf(stderr,"water: %d triangles, max edge %.3f cm, height %.3f cm, slope %.4f, entry %.3f cm\n",
        Count,Longest,Height,Slope,Entry);
}
}

int main()
{
    using namespace PosadkaCross::Bridge;
    const auto Floor=Deck(),River=Bank();
    assert((Floor.Indices.size()+River.Indices.size())/3<120000);
    std::puts("part,vertices,triangles,colours,finishes");
    Check("deck",Floor);
    Check("bank",River);
    Water(River);
    for (double X:{-220.,0.,300.,776.,1024.})
    {
        const bool Car=X>500.;
        for (double Y:{Car ? -440.:-47.,Car ? -294.:47.})
            assert(std::abs(Hit(Floor,{X,Y,10.},{X,Y,-10.})-.5)<1.e-7);
    }
    for (Point Eye:{Point{-565.,-172.,245.},Point{0.,47.,157.},Point{0.,-47.,161.}})
    {
        for (double H:{31.,105.,173.})
            assert(Hit(Floor,Eye,{900.,-367.,H})==1.);
        constexpr Point Waterline{-470.,5200.,-650.};
        assert(Hit(Floor,Eye,Waterline)==1.);
        const double T=Hit(River,Eye,Waterline);
        assert(T>.97 && T<1.);
    }
    // Контроль попадания в середину поручня, чтобы исключить пустой луч.
    assert(Hit(Floor,{45.,0.,115.},{45.,380.,115.})<.51);
}
