// №93. Треугольники двух секций у башни и опора в точках расстановки.
#include "../Source/Posadka35/PosadkaCrossTower.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;

Point Read(const float* P) {return {P[0],P[1],P[2]};}
double Dot(Point A,Point B) {return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}

struct Volume
{
    Point Lo,Hi;

    // Проверяем весь ограничивающий объём каждой грани. Крупная грань
    // перекрытия без единой вершины в кадре тоже не пройдёт.
    bool Clear(Point A,Point B,Point C) const
    {
        return std::min({A.X,B.X,C.X})>Hi.X || std::max({A.X,B.X,C.X})<Lo.X ||
               std::min({A.Y,B.Y,C.Y})>Hi.Y || std::max({A.Y,B.Y,C.Y})<Lo.Y ||
               std::min({A.Z,B.Z,C.Z})>Hi.Z || std::max({A.Z,B.Z,C.Z})<Lo.Z;
    }
};

void Check(const char* Name,const Mesh& M,std::vector<Point> Feet)
{
    constexpr Volume Stage{{-280.,-190.,.001},{550.,190.,270.}},
        Camera{{-50.,-620.,.001},{495.,620.,270.}},
        Patrol{{600.,-670.,.001},{1200.,-66.,290.}};
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    std::set<unsigned> Colours;
    std::set<std::pair<float,float>> Finishes;
    for (const auto& V:M.Vertices)
    {
        for (float P:V.Position) assert(std::isfinite(P));
        const auto N=Read(V.Normal);
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        for (float U:V.UV) assert(U>=-13.f && U<=-12.f);
        assert(V.Color[3]==255);
        Colours.insert((V.Color[0]<<16)+(V.Color[1]<<8)+V.Color[2]);
        Finishes.emplace(V.UV[0],V.UV[1]);
    }
    const auto Supports=Feet.size();
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]);
        const auto& B=M.Vertices.at(M.Indices[I+1]);
        const auto& C=M.Vertices.at(M.Indices[I+2]);
        const auto U=Read(A.Position),V=Read(B.Position),W=Read(C.Position);
        const auto N=Cross(Minus(V,U),Minus(W,U));
        const auto D=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(C.Normal)));
        assert(Dot(N,N)>1.e-15 && Dot(N,D)<0.);
        for (const auto& Box:{Stage,Camera,Patrol}) assert(Box.Clear(U,V,W));
        if (U.Z!=0. || V.Z!=0. || W.Z!=0. || N.Z>=0.) continue;
        std::erase_if(Feet,[&](Point P)
        {
            return Cross(Minus(V,U),Minus(P,U)).Z<=0. && Cross(Minus(W,V),Minus(P,V)).Z<=0. &&
                   Cross(Minus(U,W),Minus(P,W)).Z<=0.;
        });
    }
    assert(Feet.empty() && Colours.size()>80 && Finishes.size()>100);
    std::printf("%s,%zu,%zu,%zu,%zu,%zu\n",Name,M.Vertices.size(),M.Indices.size()/3,
        Colours.size(),Finishes.size(),Supports);
}
}

int main()
{
    using namespace PosadkaCross::Tower;
    const auto Front=Porch(),Road=Street();
    assert((Front.Indices.size()+Road.Indices.size())/3<120000);
    std::puts("part,vertices,triangles,colours,finishes,support_points");
    Check("porch",Front,{{0.,-47.,0.},{0.,47.,0.},{385.,0.,0.}});
    Check("street",Road,{{900.,-367.,0.},{776.,-440.,0.},{1024.,-440.,0.},
        {776.,-294.,0.},{1024.,-294.,0.}});
}
