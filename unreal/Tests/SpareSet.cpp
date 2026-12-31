// №45. Порядок обхода, опоры реквизита, коридоры рук и камеры. Единицы UE.
#include "../Source/Posadka35/PosadkaSpareSet.h"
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
void Unobstructed(const Mesh& M)
{
    for (double Y:{-37.,37.})
    {
        const Point Eye{0.,Y,163.};
        assert(std::abs(First(M,Eye,{0.,Y,0.})-1.)<1.e-6);
        assert(First(M,{382.,115.,185.},Eye)>1.);
    }
    for (double Y:{-90.,-37.,0.,37.,90.})
    {
        assert(First(M,{26.,Y,100.},{75.,Y,100.})>1.);
        assert(First(M,{44.,Y,103.},{44.,Y,171.})>1.);
    }
    // Свободное место под Читырку, включая вылет бамперов и зеркал.
    for (double X:{-60.,45.,150.,255.,360.})
        for (double Y:{-335.,-233.,-131.})
            assert(std::abs(First(M,{X,Y,147.},{X,Y,0.})-1.)<1.e-6);
    for (double Y:{128.,234.}) assert(std::abs(First(M,{44.,Y,195.},{44.,Y,144.})-1.)<1.e-5);
}
void Support(const Mesh& M,Point Centre,double HalfX,double HalfY)
{
    for (double X:{-HalfX,0.,HalfX}) for (double Y:{-HalfY,0.,HalfY})
    {
        const Point P=Plus(Centre,{X,Y,0.});
        assert(std::abs(First(M,Plus(P,{0.,0.,8.}),P)-1.)<1.e-5);
    }
}
// У канта и номинала независимый рельеф, стол виден только за краем монеты.
void Relief(const Mesh& Coin)
{
    const auto Height=[&](double X,double Y)
    {
        return 1.-First(Coin,{X,Y,1.},{X,Y,0.});
    };
    assert(std::abs(Height(.784,-.25)-.174)<1.e-5);
    assert(std::abs(Height(0.,-.267)-.148)<1.e-5);
    for (int J=0;J<36;++J)
    {
        const double C=std::cos(J*Pi/18.),S=std::sin(J*Pi/18.);
        assert(std::abs(Height(1.21*C,1.21*S)-.182)<1.e-5);
        assert(Height(1.26*C,1.26*S)<0.);
    }
}
void Rest(const Mesh& M,const char* Label,Point Limit)
{
    Check(M,Label);
    double Low=1.e4;
    for (const auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(std::abs(X)<=Limit.X && std::abs(Y)<=Limit.Y && Z<=Limit.Z);
        Low=std::min(Low,double(Z));
    }
    assert(std::abs(Low)<.00001);
}
}
int main()
{
    namespace Set=PosadkaSpare::Set;
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    const auto Yard=Set::Yard(), Desk=Set::Desk(), Book=Set::Book(), Glove=Set::Glove();
    Check(Yard);
    Unobstructed(Yard);
    Check(Desk,"desk");
    Rest(Set::Ring(),"ring",{8.,8.66,1.1});
    Rest(Set::Spare(),"spare",{2.24,8.52,1.44});
    const auto Coin=Set::Coin();
    Rest(Coin,"coin",{1.26,1.26,.184});
    Relief(Coin);
    Rest(Book,"book",{15.,10.53,1.27});
    Rest(Set::Recorder(),"recorder",{7.,3.,3.11});
    Check(Glove,"glove");
    for (double Y:{-37.,0.,16.,37.})
        Support(Desk,{44.,Y,100.04},2.23,8.51);
    Support(Desk,{43.,-62.,100.04},6.9,2.97);
    Support(Desk,{44.,37.,100.04},7.44,8.66);
    Support(Desk,{55.,69.,100.04},14.82,10.4);
    Support(Book,{-4.,0.,1.2},2.23,8.51);
    Support(Glove,{0.,0.,0.},2.23,8.51);
    for (Point Lens:{Point{-53.,-8.,29.},Point{-25.,-4.,17.}})
        for (double Y:{-6.,0.,7.})
            assert(First(Glove,Lens,{0.,Y,.56})>1.);
}
