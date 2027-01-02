// №51. Геометрия радиорубки, ход обоих фейдеров и видимость предметов.
#include "../Source/Posadka35/PosadkaStudioProps.h"
#include "../Source/Posadka35/PosadkaStudioStage.h"
#include "../Source/Posadka35/PosadkaStudioPhones.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace X=PosadkaStudio;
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


void Visible(const Mesh& Room,const Mesh& Desk,const X::Take& V,int Cut,Point P,bool Sign=false)
{
    const auto Cam=X::Camera(V);
    const auto Eye=Convert(Cam.Eye),Dir=Unit(Minus(Convert(Cam.Target),Eye));
    const auto Right=Unit(Cross({0.,0.,1.},Dir)),Up=Cross(Dir,Right),Ray=Minus(P,Eye);
    const auto Half=Dot(Dir,Ray)*std::tan(Cam.Fov*Pi/360.);
    assert(Cut==Cam.Cut && std::abs(Dot(Ray,Right))<Half && std::abs(Dot(Ray,Up))<Half*9./16.);
    assert(First(Desk,Eye,P)>1.);
    // Линия зрения на рукоятки и подписи проходит мимо оголовья.
    static const auto Headset=Set::Headphones();
    const auto Offset=Convert(X::Place(V,X::Phones));
    assert(First(Headset,Minus(Eye,Offset),Minus(P,Offset))>1.);
    const auto D=First(Room,Eye,P);
    if (Sign) assert(std::abs(D-1.)<.001);
    else assert(D>1.);
}

void Surface(const Mesh& Room,const Mesh& Desk)
{
    const auto& T=Bounds[X::Desk];
    Close(T.X0,34.);Close(T.X1,112.);Close(T.Y0,-90.);Close(T.Y1,90.);
    Close(T.Z0,0.);assert(T.Z1<=120.);
    for (const auto& V:Desk.Vertices)
        if (V.Position[0]<66.f) assert(V.Position[2]<=104.f);
    for (double S:{-1.,1.})
    {
        const Point Head{0.,50.*S,158.};
        Close(First(Room,Head,{0.,50.*S,0.}),1.);
        assert(First(Room,{55.,S*74.,270.},Head)>1.);
        for (Point Eye:{Point{240.,-34.,144.},Point{119.,12.*S,158.},Point{70.,-61.*S,163.}})
            assert(First(Room,Eye,Head)>1. && First(Desk,Eye,Head)>1.);
    }
}

void Inserts(const Mesh& Room,const Mesh& Desk)
{
    X::Take V;
    for (int I:{X::Solo,X::Card})
    {
        const auto A=Bounds[I];
        const auto P=Convert(X::Place(V,I));
        Close(A.X1-A.X0,20.);Close(A.Y1-A.Y0,30.);
        Close(P.Z+A.Z0,100.);Close(P.X,56.);Close(P.Y,54.);
        for (double S:{-1.,1.}) for (double D:{-1.,1.})
        {
            const Point Corner=Plus(P,{9.95*S,14.95*D,0.});
            Close(First(Desk,Plus(Corner,{0.,0.,17.}),Corner),1.);
        }
    }
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
    {
        V.Cut(Phase::Choose);
        Visible(Room,Desk,V,297,{56.+10.*S,54.+15.*D,100.16});
        for (double T:{4.,5.98})
        {
            V.Cut(Phase::Answer);V.T=T;
            Visible(Room,Desk,V,300,{56.+10.*S,54.+15.*D,100.16});
            V.Cut(Phase::Mix);V.T=T;
            Visible(Room,Desk,V,296,{77.+1.4*S,4.4*D,101.61});
        }
        V.Cut(Phase::Review);
        for (double T:{3.,3.98})
        {
            V.T=T;
            Visible(Room,Desk,V,303,{-212.,36.*S,224.+10.*D},true);
        }
    }
}

void Travel(const Mesh& Room,const Mesh& Desk)
{
    const auto Shape=Bounds[X::Left];
    Close(Shape.X0,-1.8);Close(Shape.X1,1.8);Close(Shape.Y0,-2.5);Close(Shape.Y1,2.5);
    Close(Shape.Z0,0.);Close(Shape.Z1,2.8);
    X::Take V;
    for (bool Friend:{false,true}) for (auto PhaseNow:{Phase::Desk,Phase::Listen,Phase::Mix})
    {
        V.Friend=Friend;
        V.Cut(PhaseNow);
        for (int I:{X::Left,X::Right})
        {
            const bool Moves=PhaseNow==Phase::Mix || (PhaseNow==Phase::Listen && Friend==(I==X::Right));
            double Peak=47.,Last=47.;
            for (int Frame=0;Frame<=600;++Frame)
            {
                V.T=Frame/120.;
                const auto P=Convert(X::Place(V,I));
                assert(P.X>=47. && P.X<=61.);
                Close(P.Y,I==X::Right ? 18.:-18.);Close(P.Z,101.);
                Peak=std::max(Peak,P.X);
                if (V.T<2.) assert(P.X>=Last); else assert(P.X<=Last);
                Last=P.X;
                if (Frame<=120 && Frame%60==0 && (Moves || PhaseNow==Phase::Desk))
                {
                    Visible(Room,Desk,V,PhaseNow==Phase::Mix ? 295:PhaseNow==Phase::Listen ? 292:291,
                        Plus(P,{0.,0.,Shape.Z1}));
                    const auto Hit=First(Desk,Plus(P,{0.,0.,1.}),P);
                    assert(Hit>.93 && Hit<.95);
                }
            }
            Close(Last,47.);Close(Peak,Moves ? 61.:47.);
        }
    }
}
}

int main()
{
    const auto Room=Set::Room(),Desk=Set::Desk(),Slider=Set::Slider();
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    auto Bytes=Check(Room,"studio",X::Room);
    Bytes+=Check(Desk,"desk",X::Desk);
    Bytes+=Check(Slider,"left",X::Left);
    Bytes+=Check(Slider,"right",X::Right);
    Bytes+=Check(Set::Credits(true),"credits",X::Card);
    Bytes+=Check(Set::Credits(false),"solo",X::Solo);
    Bytes+=Check(Set::Headphones(),"phones",X::Phones);
    assert(Bytes<=4*1024*1024);
    // Кожаные кромки опираются на пульт при старте и после передачи.
    for (double Side:{-1.,1.})
    {
        const Point Rim{46.,6.04*Side,106.3+Bounds[X::Phones].Z0};
        Close(First(Desk,Plus(Rim,{0.,0.,5.}),Rim),1.);
    }
    Surface(Room,Desk);
    Travel(Room,Desk);
    Inserts(Room,Desk);
}
