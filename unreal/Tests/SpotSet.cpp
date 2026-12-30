// №36. Автономный контроль геометрии ДК и подвижных флажков.
#include "../Source/Posadka35/PosadkaSpotSet.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace Set=PosadkaSpot::Set;

Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}

double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

void Check(const char* Name,const Mesh& M,bool Moving)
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
        if (!Moving)
        {
            if (A.Z==0. && B.Z==0. && C.Z==0. && N.Z<0.) GroundArea-=.5*N.Z;
            // Консервативные границы всех треугольников. Ни одного
            // декоративного элемента поверх поля движения машин и людей.
            assert(std::max({A.Z,B.Z,C.Z})<=0. || std::min({A.X,B.X,C.X})>250. ||
                   std::min({A.Y,B.Y,C.Y})>615. || std::max({A.Y,B.Y,C.Y})< -615.);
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
    assert(!Invalid && Metal>.78 && Rough>.54);
    if (Moving) assert(M.Indices.size()<=3*9000 && Y1-Y0>=120. && Z1-Z0>=78.);
    else
    {
        assert(M.Indices.size()<=3*110000 && X0<=-1100. && X1>=430. && Y0<=-940. && Y1>=940. && Z0==0. && Z1>580.);
        assert(std::abs(GroundArea-1550.*1920.)<.01);
    }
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

void Hoist(const Mesh& Ground,bool Guest)
{
    auto F=Set::Flag(Guest);
    Check(Guest ? "guest":"host",F,true);
    const auto Base=Set::Rest(Guest);
    for (const auto& V:F.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(std::hypot(X,Y)>2.49 && std::abs(Y+Base.Y)>615.);
        assert(Z+Base.Z>95. && Z+Base.Z+Set::Lift<322.);
    }
    Yaw(F,0,Base,0.);
    for (int Step=0;Step<=4;++Step)
    {
        const Point Target{Base.X,Base.Y+(Guest ? 63.:-63.),Base.Z+39.+Set::Lift*Step*.25};
        const Point Eye{-500.,0.,160.};
        const double Hit=First(F,Eye,Target);
        assert(Hit>.984 && Hit<1.016 && Hit<First(Ground,Eye,Target));
        if (Step<4) Yaw(F,0,{0.,0.,Set::Lift*.25},0.);
    }
}
}

int main()
{
    const auto S=Set::Stage();
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    Check("stage",S,false);
    for (double X:{-800.,-257.,0.,250.}) for (double Y:{-615.,0.,615.})
        assert(std::abs(First(S,{X,Y,201.},{X,Y,0.})-1.)<1.e-6);
    for (bool Guest:{false,true}) Hoist(S,Guest);
}
