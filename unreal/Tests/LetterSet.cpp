// №42. Границы двора, проём и ракурсы, нормали и порядок обхода треугольников.
#include "../Source/Posadka35/PosadkaLetterSet.h"
#include "../Source/Posadka35/PosadkaLetterProps.h"
#include <cassert>
#include <cstdio>
namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}
double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

void Check(const Mesh& M,const char* Name=nullptr)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double X0=1.e4,X1=-1.e4,Y0=1.e4,Y1=-1.e4,Z0=1.e4,Z1=-1.e4;
    double Rough=0.,Metal=0.,GroundArea=0.;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const auto [A,B,C]=V.Normal;
        assert(std::isfinite(X+Y+Z) && std::abs(A*A+B*B+C*C-1.)<1.e-4);
        for (float F:V.UV) assert(F>=-13.f && F<=-12.f);
        Rough=std::max(Rough,-12.-V.UV[0]); Metal=std::max(Metal,-12.-V.UV[1]);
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
        double Total=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            Total+=Dot(N,{X,Y,Z});
        }
        if (Total>=0. || Dot(N,N)<1.e-15)
        {
            if (++Invalid<=9)
                std::fprintf(stderr,"%.3f %.3f %.3f, triangle %zu, dot %.6g, area^2 %.9g\n",
                             A.X,A.Y,A.Z,I/3,Total,Dot(N,N));
        }
    }
    if (Invalid) std::fprintf(stderr,"invalid triangles %d\n",Invalid);
    const auto Size=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
                Name ? Name:"yard",M.Vertices.size(),M.Indices.size()/3,Size,X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    std::fflush(stdout);
    assert(!Invalid && Size<4*1024*1024);
    if (Name) return;
    assert(Metal>.78 && Rough>.87);
    assert(X0<=-220. && X1>=650. && Y0<=-500. && Y1>=500. && Z0<=0. && Z1>=300.);
    assert(std::abs(GroundArea-870.*1000.)<1.);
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
    for (double Y:{-69.,55.})
    {
        const Point Eye{0.,Y,165.};
        assert(std::abs(First(M,Eye,{0.,Y,0.})-1.)<1.e-6);
        for (Point Lens:{Point{75.,36.,165.},Point{410.,0.,151.},Point{410.,-220.,125.}})
            assert(First(M,Lens,Eye)>1.);
    }
    // Стол, рабочие места и коридор операторской камеры, без движущихся деталей.
    for (double Y:{-105.,-69.,-12.,10.})
    {
        const Point A{26.,Y,100.};
        assert(First(M,A,{75.,Y,100.})>1.);
        assert(First(M,A,{26.,Y,170.})>1.);
    }
    for (double Y:{-220.,0.,36.}) for (double Z:{125.,164.,194.})
        assert(First(M,{75.,Y,Z},{410.,Y,Z})>1.);
    for (double Y:{28.,134.}) assert(std::abs(First(M,{44.,Y,195.},{44.,Y,144.})-1.)<1.e-5);
    for (double Z:{1.,36.,80.,128.,143.})
    {
        assert(std::abs(First(M,{44.,81.,Z},{44.,32.5,Z})-1.)<1.e-6);
        assert(std::abs(First(M,{44.,81.,Z},{44.,129.5,Z})-1.)<1.e-6);
    }
    for (int I=0;I<36;++I)
    {
        const double A=I*Pi/18.;
        for (double H:{-510.,0.,225.})
            assert(First(M,{0.,0.,156.},{1600.*std::cos(A),1600.*std::sin(A),156.+H})<1.);
    }
    assert(First(M,{0.,0.,194.},{0.,0.,700.})>1.);
}
}
int main()
{
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    const auto Yard=PosadkaMothersYard::Set::Stage();
    Check(Yard);
    View(Yard);
    const auto Props=PosadkaMothersYard::Props::Objects();
    constexpr const char* Names[]={"table","leaf","pin","mail","key","postmark"};
    static_assert(Props.size()==std::size(Names));
    for (std::size_t I=0;I<Props.size();++I) Check(Props[I],Names[I]);
}
