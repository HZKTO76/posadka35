// c++ -std=c++20 -O2 Tests/ClashVan.cpp -o /tmp/clash-van
#include "../Source/Posadka35/PosadkaClashVan.h"
#include <cassert>
#include <cstdio>


namespace V=PosadkaClash::Van;
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;

Point Read(const float* P){return {P[0],P[1],P[2]};}
double Dot(Point A,Point B){return A.X*B.X+A.Y*B.Y+A.Z*B.Z;}
void Check(const char* Name,const Mesh& M)
{
    unsigned Flat=0,Reverse=0;
    assert(M.Indices.size()%3==0 && !M.Vertices.empty());
    for (const auto& U:M.Vertices)
    {
        for (float P:U.Position) assert(std::isfinite(P));
        const auto N=Read(U.Normal);
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        for (float T:U.UV) assert(T>=-13.f && T<=-12.f);
    }
    for (const auto I:M.Indices) assert(I<M.Vertices.size());
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices[M.Indices[I]];
        const auto& B=M.Vertices[M.Indices[I+1]];
        const auto& C=M.Vertices[M.Indices[I+2]];
        const auto N=Cross(Minus(Read(B.Position),Read(A.Position)),Minus(Read(C.Position),Read(A.Position)));
        const auto D=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(C.Normal)));
        if (Dot(N,N)<1.e-15) ++Flat;
        else if (Dot(N,D)>=0.)
        {
            ++Reverse;
        }
    }
    std::printf("%s: %zu vertices, %zu triangles, flat %u, reversed %u\n",Name,M.Vertices.size(),M.Indices.size()/3,Flat,Reverse);
    assert(!Flat && !Reverse);
}
// Координаты заданы в кузове и в локальном пространстве дверей.
// Кромки по обе стороны пятна совпадают при переключении секции.
int main()
{
    const auto Body=V::Body();
    Check("body",Body);
    for (int S:{-1,1})
    {
        const auto D=V::Door(S);
        Check("door",D);
        unsigned Grip=0,Handle=0,Seat=0,Light=0;
        for (const auto& A:Body.Vertices)
        {
            const auto P=Read(A.Position);
            const auto H=std::hypot(P.X+169.,P.Y-46.*S);
            if (P.Z>=112. && P.Z<=154. && std::abs(H-1.3)<.001) ++Grip;
            if (P.Z==106. && P.Y*S>=42. && P.Y*S<=81. && std::abs(P.X+131.)<38.) ++Seat;
            if (P.Z>=239.8 && P.Z<249. && std::hypot(P.X-116.,P.Y-47.*S)<10.) ++Light;
            if (std::abs(P.Y)<40. && P.X>-208. && P.X<30.) assert(P.Z<62.12 || P.Z>208.);
        }
        for (const auto& A:D.Vertices)
        {
            const auto P=Read(A.Position);
            const auto H=std::hypot(P.X-11.,P.Y+S*62.);
            if (P.Z>=107.7 && P.Z<=138.3 && std::abs(H-1.35)<.001) ++Handle;
            for (int Deg=0;Deg<=98;Deg+=2)
            {
                const auto B=Deg*std::numbers::pi/180.;
                const double Y=76.+S*P.Y*std::cos(B)-P.X*std::sin(B);
                assert(Y>0.);
            }
        }
        assert(Grip>=36 && Handle>=36 && Seat>=16 && Light>=160);
    }
    const auto A=V::Panel(),B=V::Panel(true);
    Check("whole",A);Check("crushed",B);
    assert(B.Vertices.size()>A.Vertices.size());
    assert(std::equal(A.Indices.begin(),A.Indices.end(),B.Indices.begin()));
    double Peak=0.;int Lower=0;
    for (std::size_t I=0;I<A.Vertices.size();++I)
    {
        const auto P=Read(A.Vertices[I].Position);
        const auto Q=Read(B.Vertices[I].Position);
        assert(P.Y<=-72. && Q.Y<=-72. && P.Z==Q.Z);
        const auto H=Minus(Q,P);
        assert(H.X>=0. && H.X<=6.001 && H.Y>=0. && H.Y<18.);
        if (P.X<=-68. || P.X>=28. || P.Z>=138.) assert(!H.X && !H.Y);
        if (P.Z==39. && P.Y<-94. && Q.X>=-30. && Q.X<=-17.)
        {
            assert(Q.Y>-83. && H.X>5.9);
            ++Lower;
        }
        Peak=std::max(Peak,H.Y);
    }
    assert(Lower>=8 && Peak>15.);
    std::printf("local deformation %.2f cm, %d lower contact points\n",Peak,Lower);
}
