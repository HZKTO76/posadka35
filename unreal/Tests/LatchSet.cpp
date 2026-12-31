// №44. Нормали, форма ключей и прохождение лотка сквозь створку.
#include "../Source/Posadka35/PosadkaLatchSet.h"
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
                Name ? Name:"wall",M.Vertices.size(),M.Indices.size()/3,Size,X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    std::fflush(stdout);
    assert(!Invalid && Size<4*1024*1024);
    if (Name) return;
    assert(Metal>.78 && Rough>.87);
    assert(X0<=-53. && X1>=527. && Y0<=-450. && Y1>=450. && Z0<=0. && Z1>=300.);
    assert(std::abs(GroundArea-580.*900.)<1.);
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
        for (Point Lens:{Point{58.,36.,165.},Point{152.,-77.,164.},Point{270.,-220.,125.}})
            assert(First(M,Lens,Eye)>1.);
    }
    // Зазоры при проходе через окно, закрытая задняя стенка.
    for (double Y:{69.5,78.,90.5}) for (double Z:{101.05,102.,103.91})
    {
        const double End=First(M,{33.,Y,Z},{94.,Y,Z})*61.+33.;
        assert(End>92. && End<94.);
    }

    for (double X:{41.,44.,47.}) for (double Y:{52.,55.,58.})
    {
        const double Hit=130.-30.*First(M,{X,Y,130.},{X,Y,100.});
        assert(std::abs(Hit-102.18)<1.e-4);
    }
    assert(First(M,{20.,50.,150.},{67.,50.,150.})<1.);
}

void Travel(const Mesh& Door,const Mesh& Tray)
{
    // Описывающий параллелепипед покрывает весь непрерывный ход 360 мм.
    // В нём допускаются только контакты дна с направляющими.
    for (const auto& V:Tray.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        assert(std::abs(X)<9.66 && std::abs(Y)<10.41 && Z>=0.f && Z<2.8f);
    }
    for (std::size_t I=0;I<Door.Indices.size();I+=3)
    {
        const auto A=At(Door,I),B=At(Door,I+1),C=At(Door,I+2);
        if (std::min({A.Z,B.Z,C.Z})>=103.8 || std::max({A.Z,B.Z,C.Z})<=101.) continue;
        if (std::min({A.Y,B.Y,C.Y})>=90.41 || std::max({A.Y,B.Y,C.Y})<=69.59) continue;
        assert(std::min({A.X,B.X,C.X})>=89.66 || std::max({A.X,B.X,C.X})<=34.34);
    }
    // Обе лыжи поддерживают лоток при выходе.
    for (double X:{35.,44.,56.,68.,80.,89.}) for (double Y:{71.3,88.7})
        assert(std::abs(First(Door,{X,Y,103.},{X,Y,101.})-1.)<1.e-5);
    // У буквы «О» измеряем по бумажному полю, а не по краю рамки.
    for (double Y:{3.99,5.86,7.73})
    {
        const Point Lens{30.,77.,128.},Paper{44.,80.+Y,102.061};
        assert(First(Door,Lens,Paper)>1.);
        const Point End{44.,80.,101.};
        assert(std::abs(First(Tray,Minus(Lens,End),Minus(Paper,End))-1.)<.0004);
    }
    // У всех трёх ключей есть отверстие под проволоку, а не рисунок.
    for (double A:{-14.,-93.,164.})
    {
        const Point Q{2.31*std::cos(A*Pi/180.)-.151*std::sin(A*Pi/180.),
                      2.31*std::sin(A*Pi/180.)+.151*std::cos(A*Pi/180.),0.};
        assert(std::abs(First(Tray,Plus(Q,{0.,0.,3.}),Plus(Q,{0.,0.,.51}))-1.)<1.e-5);
    }
}
}
int main()
{
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    const auto Room=PosadkaLatch::Set::Stage();
    Check(Room);
    const auto Counter=PosadkaLatch::Set::Counter();
    const auto Tray=PosadkaLatch::Set::Tray();
    Check(Counter,"counter");Check(Tray,"tray");View(Counter);Travel(Counter,Tray);
}
