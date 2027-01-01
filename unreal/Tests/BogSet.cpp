// №93. Из unreal/ запустить BogSet > bog-set.csv. Проверяем комнату,
// опору аппаратуры и свободный коридор для проезда камеры.
#include "../Source/Posadka35/PosadkaBogSet.h"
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

struct Volume
{
    Point Low,High;
    bool Clear(Point A,Point B,Point C) const
    {
        return std::min({A.X,B.X,C.X})>High.X || std::max({A.X,B.X,C.X})<Low.X ||
               std::min({A.Y,B.Y,C.Y})>High.Y || std::max({A.Y,B.Y,C.Y})<Low.Y ||
               std::min({A.Z,B.Z,C.Z})>High.Z || std::max({A.Z,B.Z,C.Z})<Low.Z;
    }
};

// Вертикальный луч к верхней грани в заданной точке XY.
double Height(const Mesh& M,double X,double Y,double Ceiling)
{
    double Top=-900.;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto At=[&](int K){return Read(M.Vertices[M.Indices[I+K]].Position);};
        const auto P=At(0),U=Minus(At(1),P),V=Minus(At(2),P);
        const auto D=Minus({X,Y,0.},P);
        const auto N=Cross(U,V);
        if (N.Z>=-1.e-9) continue;
        const auto A=Cross(D,V).Z/N.Z,B=Cross(U,D).Z/N.Z;
        if (A<0. || B<0. || A+B>1.) continue;
        const double Z=P.Z+A*U.Z+B*V.Z;
        if (Z<=Ceiling) Top=std::max(Top,Z);
    }
    return Top;
}
}

int main()
{
    const auto M=PosadkaBog::Room();
    std::set<unsigned> Colours;
    std::set<std::pair<float,float>> Finishes;
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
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
    constexpr Volume Console{{-34.,-77.,90.001},{48.,77.,184.}},
        Camera{{-255.,-139.,91.},{-11.,139.,176.}},
        Bulb{{-19.,-7.,182.},{-5.,7.,196.}},
        Window{{-101.,-225.,160.},{-83.,-207.,178.}};
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]);
        const auto& B=M.Vertices.at(M.Indices[I+1]);
        const auto& C=M.Vertices.at(M.Indices[I+2]);
        const auto U=Read(A.Position),V=Read(B.Position),W=Read(C.Position);
        const auto N=Cross(Minus(V,U),Minus(W,U));
        const auto D=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(C.Normal)));
        if (Dot(N,N)<=1.e-15 || Dot(N,D)>=0.)
            std::fprintf(stderr,"triangle %zu at %.3f %.3f %.3f area %.7g dot %.7g\n",
                I/3,U.X,U.Y,U.Z,Dot(N,N),Dot(N,D));
        assert(Dot(N,N)>1.e-15 && Dot(N,D)<0.);
        for (const auto& Box:{Console,Camera,Bulb,Window}) assert(Box.Clear(U,V,W));
    }
    int Supports=0;
    for (int I=0;I<=8;++I) for (int J=-7;J<=7;++J)
    {
        assert(std::abs(Height(M,-34.+10.25*I,J*11.,180.)-90.)<.001);
        ++Supports;
    }
    for (double S:{-1.,1.})
    {
        const auto Seat=Height(M,S<0. ? -40.:-59.,51.*S,72.);
        assert(Seat>55. && Seat<58.);
    }
    std::printf("part,vertices,triangles,bytes,colours,finishes,bench_supports\n"
        "room,%zu,%zu,%zu,%zu,%zu,%d\n",M.Vertices.size(),M.Indices.size()/3,
        M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(M.Indices[0]),
        Colours.size(),Finishes.size(),Supports);
    assert(M.Indices.size()/3<=145000 && Colours.size()>200 && Finishes.size()>1000);
}
