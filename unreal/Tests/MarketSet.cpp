// №38. Проверка рельефов, домофона, рамок и свободного подхода со стороны улицы.
// c++ -std=c++20 -O2 -Wall -Wextra -Werror -Wshadow -pedantic Tests/MarketSet.cpp -o Saved/MarketSet
#include "../Source/Posadka35/PosadkaMarketSet.h"
#include "../Source/Posadka35/PosadkaMarketStage.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;

Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}

double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

void Clear(Point A,Point B,Point C)
{
    if (std::max({A.Z,B.Z,C.Z})>0.) assert(std::min({A.X,B.X,C.X})>=150. ||
        std::max({A.Y,B.Y,C.Y})<=-875. || std::max({A.X,B.X,C.X})<=-900.);
}

void Check(const Mesh& M)
{
    constexpr auto Name="market";
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double X0=1.e4,X1=-1.e4,Y0=1.e4,Y1=-1.e4,Z0=1.e4,Z1=-1.e4;
    double Rough=0.,Metal=0.,GroundArea=0.;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1.)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        Rough=std::max(Rough,-12.-V.UV[0]);
        Metal=std::max(Metal,-12.-V.UV[1]);
        X0=std::min(X0,double(X));X1=std::max(X1,double(X));
        Y0=std::min(Y0,double(Y));Y1=std::max(Y1,double(Y));
        Z0=std::min(Z0,double(Z));Z1=std::max(Z1,double(Z));
    }
    int Invalid=0;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),B=At(M,I+1),C=At(M,I+2);
        const auto N=Cross(Minus(B,A),Minus(C,A));
        if (A.Z==0. && B.Z==0. && C.Z==0. && N.Z<0.) GroundArea-=.5*N.Z;
        Clear(A,B,C);
        double Total=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            Total+=Dot(N,{X,Y,Z});
        }
        if (Total>=0. || Dot(N,N)<1.e-15)
        {
            if (++Invalid<=9)
                std::fprintf(stderr,"%s at %.3f %.3f %.3f, triangle %zu, dot %.6g, area^2 %.9g\n",
                             Name,A.X,A.Y,A.Z,I/3,Total,Dot(N,N));
        }
    }
    if (Invalid) std::fprintf(stderr,"%s invalid triangles %d\n",Name,Invalid);
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                Name,M.Vertices.size(),M.Indices.size()/3,M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index),
                X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    std::fflush(stdout);
    assert(!Invalid && Metal>.78 && Rough>.54);
    assert(M.Indices.size()<=3*170000 && M.Vertices.size()<=110000 && X0<=-660. && X1>=230. && Y0<=-1300. && Y1>=1300. && Z0==0. && Z1>=550.);
    assert(std::abs(GroundArea-1170.*2600.)<.001);
}

double First(const Mesh& M,Point Eye,Point Target)
{
    const auto Ray=Minus(Target,Eye);
    double Best=1.e4;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),U=Minus(At(M,I+1),A),V=Minus(At(M,I+2),A);
        const auto To=Minus(Eye,A),P=Cross(Ray,V),Q=Cross(To,U);
        const double Det=Dot(U,P);
        if (std::abs(Det)<1.e-10) continue;
        const double S=Dot(To,P)/Det,T=Dot(Ray,Q)/Det,D=Dot(V,Q)/Det;
        if (S<-.00001 || T<-.00001 || S+T>1.00001 || D<0.) continue;
        Best=std::min(Best,D);
    }
    return Best;
}

void View(const Mesh& M)
{
    for (double Y:{-330.,0.,330.})
    {
        for (double Shift:{-70.,0.,70.})
        {
            // Дальний, фронтальный и косой план.
            for (Point Eye:{Point{-598.,Shift,161.},Point{48.,Y+Shift,161.}})
            {
                const auto D=First(M,Eye,{174.,Y,242.});
                assert(D>.98 && D<1.04);
                for (double V:{-34.,34.})
                {
                    const auto E=First(M,Eye,{177.,Y+V,242.});
                    assert(E>.97 && E<1.03);
                }
            }
        }
        assert(std::abs(First(M,{149.,Y,193.},{149.,Y,0.})-1.)<1.e-6);
    }
    for (Point Eye:{Point{-280.,-78.,148.},Point{119.,48.,158.},Point{147.,102.,170.},
                    Point{167.,115.,150.},Point{175.,102.,148.},Point{164.,110.,161.}})
    {
        const double T=First(M,Eye,{208.,74.,143.});
        if (std::abs(T-1.)>=1.e-4) std::fprintf(stderr,"blocked call %.1f %.1f %.1f -> %.9f\n",Eye.X,Eye.Y,Eye.Z,T);
        assert(std::abs(T-1.)<1.e-4);
    }
    // Главные ракурсы из MarketStage. Оба предмета должны быть видны.
    assert(std::abs(First(M,{138.,118.,123.},{172.67,103.,124.})-1.)<.0015);
    const auto Number=First(M,{127.,3.,179.},{210.89,0.,180.});
    assert(Number>.999 && Number<1.002);
    // Положение камеры берём из постановки. При движении проверяем и
    // начало, и конец проезда, для каждого по девять лучей кадра 2.4:1.
    using PosadkaMarket::Phase;
    for (int Cut:{125,126,134,135,139,142}) for (double Time:{0.,3.})
    {
        PosadkaMarket::Take Take;
        Take.Now=Cut<=126 ? Phase::Arrival:Cut<=135 ? Phase::Wrong:Cut==139 ? Phase::Request:Phase::Deal;
        Take.T=Cut<=126 ? std::max(1.21,Time):Time;
        Take.Partner=Cut==125 || Cut==135;
        const auto C=PosadkaMarket::Camera(Take);
        assert(C.Cut==Cut);
        const Point Eye{C.Eye.X,C.Eye.Y,C.Eye.Z},Target{C.Target.X,C.Target.Y,C.Target.Z};
        const bool Friend=Cut==125 || Cut==134 || Cut==139;
        const auto Mark=PosadkaMarket::Where(Friend);
        assert(First(M,Eye,{Mark.X,Mark.Y,157.})>1.);
        const auto F=Unit(Minus(Target,Eye)),R=Unit(Cross({0.,0.,1.},F)),U=Cross(F,R);
        const double W=std::tan(C.Fov*Pi/360.);
        for (double Offset:{-W,0.,W}) for (double H:{-W/2.4,0.,W/2.4})
        {
            const auto D=Plus(F,Plus(Scale(R,Offset),Scale(U,H)));
            const double Ray=First(M,Eye,Plus(Eye,Scale(D,2100.)));
            assert(Ray*2100.>8. && Ray<1.);
        }
    }
    // Фон продолжается и за крайними вывесками.
    for (double Y:{-1270.,-617.,640.,1239.})
        assert(First(M,{-601.,27.,161.},{390.,Y,291.})<1.);
}
}

int main()
{
    const auto S=PosadkaMarket::Set::Stage();
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    Check(S);
    View(S);
}
