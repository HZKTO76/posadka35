// №49. Статика, видимые строки в игровых камерах и контакт штампа с бумагой.
#include "../Source/Posadka35/PosadkaContractProps.h"
#include "../Source/Posadka35/PosadkaContractStage.h"
#include "../Source/Posadka35/PosadkaContractSet.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace X=PosadkaContract;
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

void Surface(const Mesh& Room,const Mesh& Table)
{
    for (double Y:{-56.,46.})
    {
        const Point Face{0.,Y,159.};
        Close(First(Room,Face,{0.,Y,0.}),1.);
        for (auto Eye:{Point{239.,-83.,171.},Point{205.,-46.,163.},Point{115.,11.,157.}})
            assert(First(Room,Eye,Face)>1. && First(Table,Eye,Face)>1.);
        for (auto Lamp:{Point{75.,0.,244.},Point{-132.,114.,220.},Point{-36.,-227.,165.},Point{-189.,-113.,217.}})
            assert(First(Room,Lamp,Face)>1.);
    }
    // У лака нормали должны смотреть вверх. Проверки обхода треугольников
    // мало, если вместе с порядком вершин поменялось направление нормали.
    double LitArea=0.;
    for (std::size_t I=0;I<Table.Indices.size();I+=3)
    {
        const auto A=At(Table,I),B=At(Table,I+1),C=At(Table,I+2);
        if (A.Z!=96. || B.Z!=96. || C.Z!=96.) continue;
        const auto N=Cross(Minus(B,A),Minus(C,A));
        if (Table.Vertices[Table.Indices[I]].Normal[2]<0.f) continue; // дно кружки
        assert(N.Z<0.);
        LitArea-=.5*N.Z;
    }
    assert(LitArea>86.*250.*.97);
    const auto T=Bounds[X::Desk];
    Close(T.X0,34.);Close(T.X1,120.);Close(T.Y0,-125.);Close(T.Y1,125.);
    X::Take V;
    for (int I=X::Form;I<=X::Phone;++I)
    {
        const auto P=Convert(X::Place(V,I));
        const auto A=Bounds[I];
        Close(A.Z0+P.Z,96.);
        Close(First(Table,Plus(P,{0.,0.,20.}),P),1.);
        assert(P.X+A.X0>T.X0 && P.X+A.X1<T.X1 && P.Y+A.Y0>T.Y0 && P.Y+A.Y1<T.Y1);
        for (int J=I+1;J<=X::Phone;++J)
        {
            const auto Q=Convert(X::Place(V,J));
            const auto B=Bounds[J];
            assert(P.Y+A.Y0>Q.Y+B.Y1 || P.Y+A.Y1<Q.Y+B.Y0);
        }
    }
    Close(Bounds[X::Press].Z1,8.);Close(Bounds[X::Pen].X1,14.);
    for (auto I:{X::Form,X::Slip})
    {
        const auto A=Bounds[I];
        Close(A.X1-A.X0,29.7);Close(A.Y1-A.Y0,21.);
    }
    for (auto I:{X::FirstSign,X::SecondSign})
    {
        const auto A=Bounds[I];
        const auto P=Minus(Convert(X::Place(V,I)),Convert(X::Place(V,X::Form)));
        Close(P.Z,.10);Close(P.X,-8.);Close(P.Y,I==X::FirstSign ? 4.5:-4.5);
        assert(A.X0>-1.2 && A.X1<1.2 && A.Y0>-3.6 && A.Y1<3.6);
        Close(A.Z0,0.);Close(A.Z1,0.);
    }
}

void Contact(const Mesh& Slip,int Hz,bool Success,double Pull)
{
    X::Take V;
    V.Now=Phase::Stamp;V.Marked=Success;V.Pull=Pull;
    const auto SheetBounds=Bounds[X::Slip],SealBounds=Bounds[X::Ink];
    int Hits=0;
    for (int I=0;I<=4*Hz;++I)
    {
        V.T=double(I)/Hz;
        const auto P=Convert(X::Place(V,X::Slip)),Q=Convert(X::Place(V,X::Press)),R=Convert(X::Place(V,X::Ink));
        Close(R.X-P.X,-7.);Close(R.Y-P.Y,4.);
        assert(P.X+SheetBounds.X1<120. && Q.Z+.00001>=(Success ? 96.08:96.));
        assert(X::Show(V,X::Ink)==(Success && I*2>=5*Hz));
        if (V.T<2.5 || V.T>2.64) continue;
        ++Hits;
        if (Success)
        {
            Close(Q.X,R.X);Close(Q.Y,R.Y);Close(R.Z-Q.Z,.02);
            const auto Local=Minus(Q,P);
            Close(First(Slip,Plus(Local,{0.,0.,1.}),Local),1.);
            assert(SealBounds.X0>-2.15 && SealBounds.X1<2.15 && SealBounds.Y0>-2.15 && SealBounds.Y1<2.15);
        }
        else assert(Q.X+Bounds[X::Press].X0>P.X+SheetBounds.X1);
    }
    assert(Hits>0);Close(X::Slide(V),0.);
}

// В кадрах 16:9 обязаны помещаться заголовки и сумма, условие о штрафе,
// печать, оба варианта росчерков и экран с ответом из зала.
void Insert(const Mesh& Room,const Mesh& Table,Phase Part,double T,int Cut,Point Target,double DX,double DY)
{
    X::Take V;
    V.Now=Part;V.T=T;V.Pick=3;V.Public=true;
    const auto Camera=X::Camera(V);
    assert(Camera.Cut==Cut);
    const auto Eye=Convert(Camera.Eye),Forward=Unit(Minus(Convert(Camera.Target),Eye));
    const auto Right=Unit(Cross({0.,0.,1.},Forward)),Up=Cross(Forward,Right);
    for (double U:{-DX,DX}) for (double W:{-DY,DY})
    {
        const auto P=Plus(Target,{U,W,0.});
        const auto Ray=Minus(P,Eye);
        const double Half=Dot(Forward,Ray)*std::tan(Camera.Fov*Pi/360.);
        assert(std::abs(Dot(Ray,Right))<Half && std::abs(Dot(Ray,Up))<Half*9./16.);
        assert(First(Room,Eye,P)>1. && First(Table,Eye,P)>1.);
    }
}
}

int main()
{
    const auto Room=Set::Room(),Desk=Set::Table(),Rider=Set::Rider();
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    auto Bytes=Check(Room,"office",X::Office);
    Bytes+=Check(Desk,"table",X::Desk);
    Bytes+=Check(Set::Contract(),"contract",X::Form);
    Bytes+=Check(Rider,"rider",X::Slip);
    Bytes+=Check(Set::Pen(),"pen",X::Pen);
    Bytes+=Check(Set::Stamp(),"stamp",X::Press);
    Bytes+=Check(Set::Case(),"disc",X::Disc);
    Bytes+=Check(Set::Phone(),"phone",X::Phone);
    Bytes+=Check(Set::Seal(),"seal",X::Ink);
    Bytes+=Check(Set::Sign(true),"utyug",X::FirstSign);
    Bytes+=Check(Set::Sign(false),"tsarev",X::SecondSign);
    assert(Bytes<=4*1024*1024);
    Surface(Room,Desk);
    for (int Hz:{30,60,120})
    {
        Contact(Rider,Hz,false,0.);
        Contact(Rider,Hz,true,X::Take::Start);
        Contact(Rider,Hz,true,X::Take::End-1./Hz);
    }
    for (double T:{0.,1.,1.99})
    {
        Insert(Room,Desk,Phase::Read,T,259,{57.5,8.,96.09},8.5,9.);
        Insert(Room,Desk,Phase::Read,2.+T,260,{58.5,-19.,96.09},4.,9.);
        Insert(Room,Desk,Phase::Case,T,261,{53.,-51.,97.11},6.3,7.15);
        Insert(Room,Desk,Phase::Tape,T,262,{53.,-35.,96.85},7.5,3.65);
        Insert(Room,Desk,Phase::Seal,T,265,{47.,-15.,96.10},2.15,2.15);
    }
    Insert(Room,Desk,Phase::Answer,5.,269,{46.,12.5,96.10},1.2,3.6);
    Insert(Room,Desk,Phase::Answer,7.,270,{46.,8.,96.10},1.2,8.1);
}
