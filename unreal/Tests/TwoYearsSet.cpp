// №93. Из unreal/ запустить TwoYearsSet > two-years-set.csv.
// Проверка постановочной площадки и всего хода откатного полотна.
#include "../Source/Posadka35/PosadkaTwoYearsSet.h"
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

struct Bounds
{
    Point Low,High;
    bool Outside(Point A,Point B,Point C) const
    {
        return std::min({A.X,B.X,C.X})>High.X || std::max({A.X,B.X,C.X})<Low.X ||
               std::min({A.Y,B.Y,C.Y})>High.Y || std::max({A.Y,B.Y,C.Y})<Low.Y ||
               std::min({A.Z,B.Z,C.Z})>High.Z || std::max({A.Z,B.Z,C.Z})<Low.Z;
    }
};

void Check(const Mesh& M,bool Slide)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    std::set<unsigned> Colours;
    std::set<std::pair<float,float>> Surfaces;
    double X0=1.e6,X1=-1.e6,Y0=X0,Y1=X1,Z0=X0,Z1=X1;
    std::vector<Point> Supports;
    if (!Slide)
    {
        for (int I=-10;I<=43;++I)
            for (double S:{-1.,1.}) Supports.push_back({I*10.,S*49.,0.});
        for (double X:{566.,714.}) for (double Y:{-193.,53.})
            Supports.push_back({X,Y,0.});
    }
    const auto Count=Supports.size();
    bool Left=false,Right=false;
    for (const auto& V:M.Vertices)
    {
        const auto P=Read(V.Position),N=Read(V.Normal);
        assert(std::isfinite(P.X) && std::isfinite(P.Y) && std::isfinite(P.Z));
        X0=std::min(X0,P.X);X1=std::max(X1,P.X);
        Y0=std::min(Y0,P.Y);Y1=std::max(Y1,P.Y);
        Z0=std::min(Z0,P.Z);Z1=std::max(Z1,P.Z);
        if (Slide && std::abs(P.Z)<.0001)
        {
            Left|=std::abs(P.Y+81.)<.01;
            Right|=std::abs(P.Y-81.)<.01;
        }
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        for (float U:V.UV) assert(U>=-13.f && U<=-12.f);
        assert(V.Color[3]==255);
        Colours.insert((V.Color[0]<<16)+(V.Color[1]<<8)+V.Color[2]);
        Surfaces.emplace(V.UV[0],V.UV[1]);
    }
    if (Slide)
    {
        assert(Left && Right && X0>=-4.81 && X1<=15.6 && Z0>=-.001 && Z1<=242.01);
        assert(Y0==-113. && Y1==113. && Y0+230.>110.);
    }
    else assert(X0<-6000. && X1>6000. && Y0<-6000. && Y1>6000. && Z1>=6600.);
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]);
        const auto& B=M.Vertices.at(M.Indices[I+1]);
        const auto& C=M.Vertices.at(M.Indices[I+2]);
        const auto P=Read(A.Position),Q=Read(B.Position),R=Read(C.Position);
        const auto N=Cross(Minus(Q,P),Minus(R,P));
        const auto D=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(C.Normal)));
        if (!(Dot(N,N)>1.e-15 && Dot(N,D)<0.))
        {
            std::fprintf(stderr,"triangle %zu (%.3f %.3f %.3f), area %.9g dot %.9g\n",
                I/3,P.X,P.Y,P.Z,Dot(N,N),Dot(N,D));
            assert(false);
        }
        if (Slide) continue;
        constexpr Bounds Entry{{-205.,-109.99,.2},{68.,109.99,219.}},
            Stage{{66.,-1300.,.2},{945.,1300.,237.}},
            // Узлы выступают в разные стороны. Вверху направляющая охватывает
            // только саму раму. Середина шире из-за приваренной скобы.
            Upper{{-5.,-114.,.2},{6.,344.,243.}},
            Handle{{5.9,-99.,80.},{16.,141.,122.}};
        for (const auto& Area:{Entry,Stage,Upper,Handle}) if (!Area.Outside(P,Q,R)) {std::fprintf(stderr,"box %g overlap %g %g %g\n",Area.Low.X,P.X,P.Y,P.Z);assert(false);}
        if (P.Z!=0. || Q.Z!=0. || R.Z!=0. || N.Z>=0.) continue;
        std::erase_if(Supports,[&](Point U)
        {
            return Cross(Minus(Q,P),Minus(U,P)).Z<=0. && Cross(Minus(R,Q),Minus(U,Q)).Z<=0. &&
                   Cross(Minus(P,R),Minus(U,R)).Z<=0.;
        });
    }
    assert(Supports.empty() && Colours.size()>(Slide ? 40u:140u) && Surfaces.size()>(Slide ? 6u:100u));
    std::printf("%s,%zu,%zu,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",Slide ? "slide":"yard",
        M.Vertices.size(),M.Indices.size()/3,Colours.size(),Surfaces.size(),Count,X0,X1,Y0,Y1,Z0,Z1);
}
}

int main()
{
    const auto Yard=PosadkaTwoYears::Set(),Slide=PosadkaTwoYears::Slide();
    std::puts("part,vertices,triangles,colours,finishes,supports,min_x,max_x,min_y,max_y,min_z,max_z");
    Check(Yard,false);
    Check(Slide,true);
    assert((Yard.Indices.size()+Slide.Indices.size())/3<204000);
}
