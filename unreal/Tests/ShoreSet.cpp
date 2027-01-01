// №93. Причал на реальных треугольниках ночной реки и откоса.
#include "../Source/Posadka35/PosadkaShoreSet.h"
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

struct Summary
{
    double Height=0.,Water=0.,Free=0.;
    int Count=0;
    std::set<unsigned> Colours;
    std::set<std::pair<float,float>> Finishes;
};

void Check(const Mesh& M,Summary& S)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    for (const auto& V:M.Vertices)
    {
        for (float X:V.Position) assert(std::isfinite(X));
        const auto N=Read(V.Normal);
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        for (float X:V.UV) assert(X>=-13.f && X<=-12.f);
        assert(V.Color[3]==255);
        S.Colours.insert((V.Color[0]<<16)+(V.Color[1]<<8)+V.Color[2]);
        S.Finishes.emplace(V.UV[0],V.UV[1]);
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
        // Считаем всю площадь каждой грани. Даже кончик шпильки
        // не должен попасть в объём у лица и в место упора руками.
        const auto Clear=[&](Point Lo,Point Hi)
        {
            return std::min({U.X,V.X,W.X})>Hi.X || std::max({U.X,V.X,W.X})<Lo.X ||
                   std::min({U.Y,V.Y,W.Y})>Hi.Y || std::max({U.Y,V.Y,W.Y})<Lo.Y ||
                   std::min({U.Z,V.Z,W.Z})>Hi.Z || std::max({U.Z,V.Z,W.Z})<Lo.Z;
        };
        assert(Clear({-158.,5880.,-612.999},{-18.,5915.,-480.}));
        assert(Clear({-165.,5480.,-780.},{-11.,5879.999,-452.}));
        assert(Clear({-11.,5440.,-655.},{421.,5877.,-390.}));
    }
    assert(S.Colours.size()>70 && S.Finishes.size()>100);
    assert(M.Indices.size()/3<50000);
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

double Surface(const Mesh& M,double X,double Y)
{
    const double T=Hit(M,{X,Y,0.},{X,Y,-850.});
    assert(T>0. && T<1.);
    return -850.*T;
}
}

int main()
{
    const auto Pier=PosadkaShore::Jetty(),Bank=PosadkaCross::Bridge::Bank();
    Summary S;
    Check(Pier,S);
    for (int I=-7;I<=7;++I)
    {
        const double X=-88.+10.*I;
        const double Y=5800.+100.*Hit(Pier,{X,5800.,-624.},{X,5900.,-624.});
        assert(std::abs(Y-5880.)<.001);
        S.Water=std::max(S.Water,std::abs(Surface(Bank,X,5879.)+635.));
        for (int J=0;J<=7;++J)
        {
            const double H=Surface(Pier,X,5880.+J*5.);
            S.Height=std::max(S.Height,std::abs(H+613.));
            ++S.Count;
        }
    }
    assert(S.Height<.001 && S.Water<2.31);
    // К настилу можно подойти с воды. За ним склон справа резко
    // поднимается. Ступени над ним должны оставаться открытыми.
    S.Free=1.e6;
    for (double X:{-104.,-44.,16.})
    {
        for (int I=0;I<20;++I)
        {
            const double Y=6192.+24.*I;
            const double H=Surface(Pier,X,Y);
            assert(std::abs(H-(-613.+16.*(I+1)))<.15);
            S.Free=std::min(S.Free,H-Surface(Bank,X,Y));
        }
    }
    assert(S.Free>1.);
    for (double X:{-232.9,56.9})
    {
        assert(std::abs(Surface(Pier,X,5890.)+613.)<.2);
        assert(Surface(Bank,X,6179.)<-615.);
    }
    std::puts("part,vertices,triangles,colours,finishes,palm_samples,top_error_cm,water_error_cm,stairs_clearance_cm");
    std::printf("jetty,%zu,%zu,%zu,%zu,%d,%.5f,%.4f,%.4f\n",Pier.Vertices.size(),
        Pier.Indices.size()/3,S.Colours.size(),S.Finishes.size(),S.Count,S.Height,S.Water,S.Free);
}
