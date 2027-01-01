// №93. Кордон ставится без подгонки и на мост, и на проезд у башни.
#include "../Source/Posadka35/PosadkaCrossCordon.h"
#include <cassert>
#include <cstdio>
#include <set>

namespace
{
using namespace PosadkaStory::FirstDeck::Detail;
using namespace PosadkaCross::Cordon;
using PosadkaStory::Handset::Vertex;

Point Read(const float* V) {return {V[0],V[1],V[2]};}
double Dot(Point A,Point B) {return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
unsigned Colour(const Vertex& V) {return (V.Color[0]<<16)+(V.Color[1]<<8)+V.Color[2];}

void Inspect(const Mesh& M)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    assert(M.Indices.size()/3<42000);
    std::set<unsigned> Paint;
    unsigned Pads=0;
    int RedGlass=0,BlueGlass=0;
    const Point AxisX=Unit({Red.Y-Blue.Y,Blue.X-Red.X,0.});
    for (const auto& V:M.Vertices)
    {
        const auto P=Read(V.Position),N=Read(V.Normal);
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        for (float U:V.UV) assert(U>=-13.f && U<=-12.f);
        assert(V.Color[3]==255);
        Paint.insert(Colour(V));
        // Единый габарит на поверхности дороги, запас до сцены и бордюра.
        assert(P.X>=700. && P.X<=1000. && P.Y>=-632. && P.Y<=-197.);
        assert(P.Z>=0. && P.Z<=173.);
        // Правильный цвет и радиус обеих линз, источник снаружи.
        for (bool Warm:{false,true})
        {
            const auto D=Minus(P,Warm ? Red:Blue);
            const auto A=Dot(AxisX,D);
            const auto R=std::sqrt(std::max(0.,Dot(D,D)-A*A));
            if (R<12.) assert(A>3.);
            if (Colour(V)!=(Warm ? Detail::LightRed:Detail::LightBlue).RGB) continue;
            assert(R<10.5 && A>=3.4 && A<7.2);
            if (Warm) ++RedGlass;
            else ++BlueGlass;
        }
    }
    assert(RedGlass>300 && RedGlass==BlueGlass && Paint.size()>12);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]);
        const auto& B=M.Vertices.at(M.Indices[I+1]);
        const auto& C=M.Vertices.at(M.Indices[I+2]);
        const auto U=Read(A.Position),V=Read(B.Position),W=Read(C.Position);
        const auto N=Cross(Minus(V,U),Minus(W,U));
        const auto D=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(C.Normal)));
        if (!(Dot(N,N)>1.e-15 && Dot(N,D)<0.))
        {
            std::fprintf(stderr,"triangle %zu at %.2f %.2f %.2f\n",I/3,U.X,U.Y,U.Z);
            assert(false);
        }
        if (std::min({U.Z,V.Z,W.Z})>.09) continue;
        // Вся грань опоры находится вне приподнятых полос моста.
        for (double Mark:{-192.,-530.})
            assert(std::min({U.Y,V.Y,W.Y})>Mark+6. || std::max({U.Y,V.Y,W.Y})<Mark-6.);
        if (U.Z==0. && V.Z==0. && W.Z==0.)
        {
            assert(N.Z>0.);
            ++Pads;
        }
    }
    // На шести пятках штативов по 20 секторов, на трёх основаниях по 24.
    assert(Pads==6*20+3*24);
    std::puts("part,vertices,triangles,colours,ground_triangles,red_lens_vertices,blue_lens_vertices");
    std::printf("cordon,%zu,%zu,%zu,%u,%d,%d\n",M.Vertices.size(),M.Indices.size()/3,
        Paint.size(),Pads,RedGlass,BlueGlass);
}
}

int main()
{
    Inspect(PosadkaCross::Cordon::Fence());
}
