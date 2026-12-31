// №41. Зал ДК и фойе, геометрия и обзор из игровой зоны.
#include "../Source/Posadka35/PosadkaDuetSet.h"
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
    const auto X0=std::min({A.X,B.X,C.X}),X1=std::max({A.X,B.X,C.X});
    const auto Y0=std::min({A.Y,B.Y,C.Y}),Y1=std::max({A.Y,B.Y,C.Y});
    const auto Z0=std::min({A.Z,B.Z,C.Z}),Z1=std::max({A.Z,B.Z,C.Z});
    if (Z1>(X0>135. ? 90.:0.) && Z0<216. && X0<=540. && X1>=-115.) assert(Y1<-153. || Y0>153.);
}

void Check(const Mesh& M,bool Private)
{
    const auto Name=Private ? "lobby":"hall";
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
    assert(M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index)<=4*1024*1024);
    assert(X0<=-206. && X1>=690. && Y0<=-370. && Y1>=370. && Z0<=0. && Z1>=325.);
    const auto Area=Private ? (896.-21.*.22)*(740.-18.*.22):510.*1200.;
    assert(std::abs(GroundArea-Area)<1.);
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

void View(const Mesh& M,bool Private)
{
    for (double Y:{-66.,66.})
    {
        const Point Eye{0.,Y,165.};
        assert(std::abs(First(M,Eye,{0.,Y,0.})-1.)<1.e-6);
        for (Point Camera:{Point{100.,Y,148.},Point{520.,0.,130.},Point{520.,0.,230.}})
            assert(First(M,Camera,Eye)>1.);
    }
    if (!Private)
        for (double X:{134.9,139.})
            assert(std::abs(First(M,{X,0.,160.},{X,0.,X>135. ? -78.:0.})-1.)<1.e-6);
    for (double H:{130.,230.})
    {
        const Point Camera{520.,0.,H};
        if (Private)
        {
            assert(std::abs(First(M,Camera,{-181.,0.,158.})-1.)<.004);
            for (double Y:{-230.,230.}) assert(std::abs(First(M,Camera,{-193.,Y,154.})-1.)<.006);
        }
        else for (double Height:{218.,274.}) for (double Y:{-105.,0.,105.})
            assert(std::abs(First(M,Camera,{-213.,Y,Height})-1.)<.004);
    }
    for (int I=0;I<36;++I)
    {
        const double A=I*Pi/18.;
        for (double H:{-510.,0.,510.})
            assert(First(M,{0.,0.,156.},{1700.*std::cos(A),1700.*std::sin(A),156.+H})<1.);
    }
}
}

int main()
{
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    for (bool Private:{false,true})
    {
        const auto S=PosadkaDuet::Set::Stage(Private);
        Check(S,Private);
        View(S,Private);
    }
}
