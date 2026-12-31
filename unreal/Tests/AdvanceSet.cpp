// №52. Реальные сетки гаража, касания пальцев и ход квитанции.
#include "../Source/Posadka35/PosadkaAdvanceStage.h"
#include "../Source/Posadka35/PosadkaAdvanceSet.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace X=PosadkaAdvance;
namespace Set=X::Set;
using Phase=X::Phase;
struct Extent {double X0,X1,Y0,Y1,Z0,Z1;};
Extent Bounds[X::Total];

Point At(const Mesh& M,std::size_t I)
{
    const auto [X,Y,Z]=M.Vertices.at(M.Indices.at(I)).Position;
    return {X,Y,Z};
}

double Dot(Point U,Point V){return U.X*V.X+U.Y*V.Y+U.Z*V.Z;}

std::size_t Check(const Mesh& M,const char* Name,int Index)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    double X0=1.e4,X1=-1.e4,Y0=1.e4,Y1=-1.e4,Z0=1.e4,Z1=-1.e4;
    double Rough=0.,Metal=0.;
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
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto A=At(M,I),N=Cross(Minus(At(M,I+1),A),Minus(At(M,I+2),A));
        double D=0.;
        for (unsigned J=0;J<3;++J)
        {
            const auto [X,Y,Z]=M.Vertices[M.Indices[I+J]].Normal;
            D+=Dot(N,{X,Y,Z});
        }
        assert(D<0. && Dot(N,N)>1.e-15);
    }
    const auto Bytes=M.Vertices.size()*sizeof(M.Vertices[0])+M.Indices.size()*sizeof(Mesh::Index);
    Bounds[Index]={X0,X1,Y0,Y1,Z0,Z1};
    std::printf("%s,%zu,%zu,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        Name,M.Vertices.size(),M.Indices.size()/3,Bytes,X0,X1,Y0,Y1,Z0,Z1,Rough,Metal);
    return Bytes;
}

// Отношение дистанции первого пересечения к длине отрезка, с обеих сторон.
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


Point Convert(PosadkaFirst::Point P){return {P.X,P.Y,P.Z};}
void Close(double A,double B){assert(std::abs(A-B)<.0001);}


void Contacts(const Mesh& Bench,const Mesh& Woofer,const Mesh& Kit,const Mesh& Live)
{
    X::Take V;
    const auto Left=Convert(X::Place(V,X::Woofer)),Right=Convert(X::Place(V,X::Kit));
    for (int I:{X::Woofer,X::Kit})
    {
        const auto A=Bounds[I];
        const auto P=Convert(X::Place(V,I));
        const auto B=Bounds[X::Bench];
        Close(P.Z+A.Z0,92.);
        assert(P.X+A.X0>B.X0 && P.X+A.X1<B.X1 && P.Y+A.Y0>B.Y0 && P.Y+A.Y1<B.Y1);
        Close(First(Bench,Plus(P,{0.,0.,30.}),P),1.);
    }
    assert(Left.Y+Bounds[X::Woofer].Y1<-9. && Right.Y+Bounds[X::Kit].Y0>9.);
    for (double X:{-1.,0.,1.}) for (double Y:{-1.,0.,1.})
    {
        const Point Sub=Minus({56.+X,-32.+3.*Y,105.5},Left),Tool=Minus({53.+X,32.+3.*Y,99.},Right);
        assert(std::abs(First(Woofer,Plus(Sub,{0.,0.,20.}),Sub)-1.)<.001);
        Close(First(Kit,Plus(Tool,{0.,0.,20.}),Tool),1.);
        const Point Button{49.+1.7*X,1.7*Y,101.5};
        Close(First(Bench,Plus(Button,{0.,0.,16.}),Button),1.);
        assert(First(Live,Plus(Button,{0.,0.,16.}),Button)>1.);
    }
    assert(Bounds[X::Live].Z1<100.);
    // Лампу и включённые деления видно с рабочей стороны панели.
    for (double S:{-1.,1.})
    {
        const Point Eye{34.,5.*S,166.},Label{72.,5.*S,99.074};
        assert(First(Bench,Eye,Label)>1.);
        assert(First(Bench,Eye,{62.,-4.,99.09})>1.);
        assert(First(Live,Eye,Label)<1.003);
    }
}

// В рабочей камере и на обеих границах наезда проверяем видимость
// контактных точек, шкалы и краёв печати с учётом объёма трёх секций.
void Focus(const Mesh& Bench,const Mesh& Woofer,const Mesh& Kit)
{
    X::Take V;
    const auto Visible=[&](Point P)
    {
        const auto Cam=X::Camera(V);
        const auto Eye=Convert(Cam.Eye),Dir=Unit(Minus(Convert(Cam.Target),Eye)),Ray=Minus(P,Eye);
        const auto Right=Unit(Cross({0.,0.,1.},Dir)),Up=Cross(Dir,Right);
        const auto Width=Dot(Dir,Ray)*std::tan(Cam.Fov*Pi/360.);
        assert(std::abs(Dot(Ray,Right))<Width && std::abs(Dot(Ray,Up))<Width*9./16.);
        const auto Sub=Convert(X::Place(V,X::Woofer)),Tool=Convert(X::Place(V,X::Kit));
        assert(First(Bench,Eye,P)>.999);
        assert(First(Woofer,Minus(Eye,Sub),Minus(P,Sub))>.999);
        assert(First(Kit,Minus(Eye,Tool),Minus(P,Tool))>.999);
    };
    for (double T:{0.,1.95})
    {
        V.Cut(Phase::Inspect);V.T=T;
        V.Item=1;Visible({56.,-32.,105.55});Visible({75.9,-32.,108.});
        V.Item=2;Visible({53.,32.,99.01});Visible({77.,19.,100.65});
        V.Cut(Phase::Trial);V.T=T;Visible({49.,0.,101.51});
        V.Cut(Phase::Live);V.T=T;
        for (double S:{-1.,1.}) Visible({72.,6.*S,99.09});
    }
    for (int Pick:{1,2})
    {
        V.Cut(Phase::Answer);V.Pick=Pick;V.T=5.93;
        for (double S:{-1.,1.}) for (double D:{-1.,1.})
            Visible(Plus(Convert(X::Place(V,X::Slip)),{5.9*S,10.4*D,.1}));
    }
}

void Receipt(const Mesh& Bench)
{
    const auto R=Bounds[X::Slip],D=Bounds[X::Bench];
    Close(R.X1-R.X0,13.);Close(R.Y1-R.Y0,22.);Close(R.Z0,0.);
    X::Take V;
    V.Cut(Phase::Answer);
    for (int Pick:{1,2}) for (int Hz:{30,60,120})
    {
        V.Pick=Pick;
        const double Side=Pick==1 ? -1.:1.;
        double Last=78.;
        for (int I=0;I<=Hz*6;++I)
        {
            V.T=double(I)/Hz;
            const auto P=Convert(X::Place(V,X::Slip));
            Close(P.Z,92.);
            assert(P.Y*Side<=Last && P.Y*Side>=32.);
            Last=P.Y*Side;
            assert(P.X+R.X0>D.X0 && P.Y+R.Y0>D.Y0 && P.Y+R.Y1<D.Y1);
            const int Item=Pick==1 ? X::Woofer:X::Kit;
            assert(P.X+R.X1<X::Place(V,Item).X+Bounds[Item].X0);
            if (I%Hz==0)
                for (double X:{R.X0,R.X1}) for (double Y:{R.Y0,R.Y1})
                {
                    const auto Spot=Plus(P,{X,Y,0.});
                    Close(First(Bench,Plus(Spot,{0.,0.,20.}),Spot),1.);
                }
        }
        Close(Last,32.);
    }
}
}

int main()
{
    const auto Room=Set::Room(),Bench=Set::Bench(),Woofer=Set::Woofer(),Kit=Set::Kit(),Live=Set::Live();
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    auto Bytes=Check(Room,"garage",X::Room);
    Bytes+=Check(Bench,"bench",X::Bench);
    Bytes+=Check(Woofer,"woofer",X::Woofer);
    Bytes+=Check(Kit,"kit",X::Kit);
    Bytes+=Check(Set::Slip(),"slip",X::Slip);
    Bytes+=Check(Live,"live",X::Live);
    assert(Bytes<=4*1024*1024);
    const auto B=Bounds[X::Bench];
    Close(B.X0,36.);Close(B.X1,122.);Close(B.Y0,-92.);Close(B.Y1,92.);Close(B.Z0,0.);
    for (double S:{-1.,1.})
    {
        const Point Head{0.,50.*S,158.};
        Close(First(Room,Head,{0.,50.*S,0.}),1.);
        for (Point Eye:{Point{65.,72.*S,266.},Point{220.,0.,150.},Point{84.,-32.*S,152.}})
            assert(First(Room,Eye,Head)>1. && First(Bench,Eye,Head)>1.);
    }
    Contacts(Bench,Woofer,Kit,Live);
    Receipt(Bench);
    Focus(Bench,Woofer,Kit);
}
