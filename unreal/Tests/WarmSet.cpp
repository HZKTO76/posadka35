// №37. Автономные проверки столешницы, кассового окна и расчистки площадки.
// c++ -std=c++20 -O2 -Wall -Wextra -Werror -Wshadow -pedantic Tests/WarmSet.cpp -o Saved/WarmSet
#include "../Source/Posadka35/PosadkaWarmSet.h"
#include "../Source/Posadka35/PosadkaWarmProps.h"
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
    const double X0=std::min({A.X,B.X,C.X}),X1=std::max({A.X,B.X,C.X});
    const double Y0=std::min({A.Y,B.Y,C.Y}),Y1=std::max({A.Y,B.Y,C.Y});
    const double Z0=std::min({A.Z,B.Z,C.Z}),Z1=std::max({A.Z,B.Z,C.Z});
    if (Z1<=0.) return;
    // Убираем весь стол из зоны голов, оставляем рабочую полосу до ±58.
    if (X0<=23. && X1>=-23. && Y0<=58. && Y1>=-58.) assert(Z1<=103.);
    if (Z0>208.) return;
    for (const Point P:{Point{0.,-117.,38.},Point{0.,146.,65.},Point{94.,-54.,49.}})
        assert(X0>P.X+P.Z || X1<P.X-P.Z || Y0>P.Y+P.Z || Y1<P.Y-P.Z);
}

void Check(const Mesh& M,const char* Name,int Part)
{
    namespace W=PosadkaWarm;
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
        if (Part==W::Kiosk) Clear(A,B,C);
        // Два свободных канала до задней стенки. Узкая часть идёт между
        // направляющими, широкая лицевая накладка всегда перед ними.
        // Сдвиг корзины на 0…12 см в сторону −X эти границы сохраняет.
        if (Part==W::Basket)
        {
            const double Limit=std::max({A.X,B.X,C.X})<=-12. ? 11.9:11.5;
            for (const auto P:{A,B,C})
                assert(P.X<=11.25 && std::abs(P.Y)<Limit && P.Z>=3.12 && P.Z<14.21);
        }
        if (Part==W::Fryer && std::min({A.X,B.X,C.X})<=11.25 &&
            std::min({A.Z,B.Z,C.Z})<=14.21 && std::max({A.Z,B.Z,C.Z})>=3.12)
        {
            const double Limit=std::min({A.X,B.X,C.X})<=-12. ? 11.9:11.5;
            assert(std::min({A.Y,B.Y,C.Y})>Limit || std::max({A.Y,B.Y,C.Y})<-Limit);
        }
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
    assert(!Invalid);
    if (Part!=W::Kiosk)
    {
        if (Part==W::Interior) return;
        if (Part==W::Blade)
        {
            // Z относительно центра отверстия в головке, над столом на 4,6 мм.
            assert(Z0>=-W::KeyMotion::Pivot.Z && Z1<.6 && X0>-8. && X1<1. && Metal>.5);
            return;
        }
        if (Part==W::Fob) assert(X0>-5. && X1<3. && Y0>-2. && Y1<2. && Z1<1.5);
        assert(Z0>=0. && M.Indices.size()<=3*22000);
        if (Part!=W::Basket) assert(Z0<.01);
        if (Part==W::Fryer) assert(X0+2.>=-22. && X1+2.<=22. && Y0-3.>=-23. && Y1-3.<=18.);
        if (Part==W::Mobile) assert(X0-6.>=-22. && X1-6.<=22. && Y0-30.>=-34. && Y1-30.<=-26.);
        if (Part==W::Flowers) assert(X0>=-22. && X1<=22. && Y0-47.>=-58. && Y1-47.<=-37.);
        return;
    }
    assert(Metal>.78 && Rough>.54);
    assert(M.Indices.size()<=3*110000 && X0<=-640. && X1>=220. && Y0<=-1300. && Y1>=1300. && Z0==0. && Z1>=300.);
    assert(std::abs(GroundArea-1000.*2600.)<.001);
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
    // Высота и отсутствие помех в пределах рабочего прямоугольника.
    for (double X:{-21.8,-14.,-1.,2.,8.,21.8}) for (double Y:{-58.,-31.,0.,37.,58.})
    {
        const auto A=First(M,{X,Y,200.},{X,Y,103.});
        assert(std::abs(A-1.)<1.e-6);
    }
    for (Point P:{Point{0.,-117.,0.},Point{0.,146.,0.},Point{94.,-54.,0.}})
        assert(std::abs(First(M,{P.X,P.Y,195.},P)-1.)<1.e-6);
    // Лучи со стороны камеры к вертелу, хлебу, кипятильнику и вывеске.
    const Point Eye{-321.,0.,166.};
    for (Point P:{Point{203.,85.,157.},Point{199.,-77.,116.},Point{222.,-121.,140.},Point{136.,0.,268.}})
    {
        const double D=First(M,Eye,P);
        if (D<.98 || D>1.02) std::fprintf(stderr,"target %.2f %.2f %.2f reached at %.6f\n",P.X,P.Y,P.Z,D);
        assert(D>.98 && D<1.02);
    }
    // Обе обочины общего плана и края двух крупных планов Каспера.
    for (double S:{-1.,1.})
    {
        assert(First(M,Eye,{435.,S*470.,140.})<1.);
        assert(First(M,{-115.,70.,153.},{435.,S*810.,251.})<1.);
        assert(First(M,{-97.,73.,159.},{435.,S*1010.,302.})<1.);
    }
    const auto Stack=First(M,{0.,67.61,111.},{3.9,67.61,111.});
    assert(Stack>.98 && Stack<1.02);
    for (Point P:{Point{8.4,-66.4,112.2},Point{-5.,67.,111.8}})
    {
        const double D=First(M,{P.X,P.Y,139.},P);
        if (!(D>.91 && D<1.05)) std::fprintf(stderr,"table %.2f %.2f %.2f reached at %.6f\n",P.X,P.Y,P.Z,D);
        assert(D>.91 && D<1.05);
    }
}
}

int main()
{
    const auto S=PosadkaWarm::Set::Stage();
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    Check(S,"kiosk",PosadkaWarm::Kiosk);
    View(S);
    const auto Objects=PosadkaWarm::Props::Objects();
    constexpr const char* Names[]{"fryer","basket","phone","flowers","interior","fob","blade"};
    static_assert(std::size(Names)==PosadkaWarm::Total-PosadkaWarm::Fryer);
    for (int I=0;I<int(std::size(Names));++I)
        Check(Objects[PosadkaWarm::Fryer-1+I],Names[I],PosadkaWarm::Fryer+I);
}
