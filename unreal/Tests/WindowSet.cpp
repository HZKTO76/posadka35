// №50. Реальные сетки, надписи, камеры и выделение строк в кафе.
#include "../Source/Posadka35/PosadkaWindowProps.h"
#include "../Source/Posadka35/PosadkaWindowStage.h"
#include "../Source/Posadka35/PosadkaWindowSet.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace X=PosadkaWindow;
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
    double Face=0.;
    for (std::size_t I=0;I<Table.Indices.size();I+=3)
    {
        const auto A=At(Table,I),B=At(Table,I+1),C=At(Table,I+2);
        if (A.Z==100. && B.Z==100. && C.Z==100.)
        {
            const auto N=Cross(Minus(B,A),Minus(C,A));
            if (N.Z<0.) Face-=N.Z*.5;
        }
    }
    assert(Face>78.*180.*.97);
    const auto& T=Bounds[X::Table];
    Close(T.X0,34.); Close(T.X1,112.); Close(T.Y0,-90.); Close(T.Y1,90.);
    X::Take V;
    for (int I:{X::Ledger,X::Torn,X::Phone,X::Cup})
    {
        const auto A=Bounds[I];
        const auto P=Convert(X::Place(V,I));
        Close(P.Z+A.Z0,100.);
        Close(First(Table,Plus(P,{0.,0.,17.}),P),1.);
        assert(P.X+A.X0>T.X0 && P.X+A.X1<T.X1 && P.Y+A.Y0>T.Y0 && P.Y+A.Y1<T.Y1);
        for (int J=I+1;J<=X::Cup;++J)
        {
            if (J==X::Slider) continue;
            const auto B=Bounds[J];
            const auto Q=Convert(X::Place(V,J));
            assert(P.Y+A.Y0>Q.Y+B.Y1 || P.Y+A.Y1<Q.Y+B.Y0);
        }
    }
    for (double Y:{-50.,50.})
    {
        const Point Head{0.,Y,158.};
        Close(First(Room,Head,{0.,Y,0.}),1.);
        for (Point Lamp:{Point{70.,Y<0. ? -66.:66.,236.},Point{-155.,0.,191.}})
            assert(First(Room,Lamp,Head)>1.);
        for (Point Eye:{Point{226.,-32.,150.},Point{187.,-7.,152.},Point{114.,0.,160.}})
            assert(First(Room,Eye,Head)>1. && First(Table,Eye,Head)>1.);
    }
}

void Visible(const Mesh& Room,const Mesh& Table,const X::Take& V,int Cut,Point P)
{
    const auto Cam=X::Camera(V);
    const auto Eye=Convert(Cam.Eye),Dir=Unit(Minus(Convert(Cam.Target),Eye));
    const auto Right=Unit(Cross({0.,0.,1.},Dir)),Up=Cross(Dir,Right),Ray=Minus(P,Eye);
    const auto Half=Dot(Dir,Ray)*std::tan(Cam.Fov*Pi/360.);
    assert(Cut==Cam.Cut && std::abs(Dot(Ray,Right))<Half && std::abs(Dot(Ray,Up))<Half*9./16.);
    assert(First(Table,Eye,P)>1.);
    const auto D=First(Room,Eye,P);
    if (Cut==287) assert(std::abs(D-1.)<.009);
    else assert(D>1.);
}

void Inserts(const Mesh& Room,const Mesh& Table)
{
    X::Take V;
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
    {
        V.Cut(Phase::Entry);
        Visible(Room,Table,V,273,{60.+6.*S,28.+3.*D,100.85});
        V.Cut(Phase::Ticket);
        for (double T:{0.,3.4})
        {
            V.T=T;
            Visible(Room,Table,V,276,{60.+7.43*S,-28.+7.18*D,100.095});
        }
        V.Cut(Phase::Scan);
        Visible(Room,Table,V,277,{62.+11.6*S,16.9*D,100.155});
        V.Cut(Phase::Review);
        for (double T:{2.98,3.51,4.})
        {
            V.T=T;
            Visible(Room,Table,V,287,{-390.,89.*D,225.+19.*S});
        }
    }
}

void Rows(const Mesh& Room,const Mesh& Table,const Mesh& Slider,const Mesh& Ledger)
{
    const auto Paper=Bounds[X::Ledger],Frame=Bounds[X::Slider];
    Close(Paper.X1-Paper.X0,28.); Close(Paper.Y1-Paper.Y0,34.);
    assert(Frame.Y1<Paper.Y1 && Frame.Y0>Paper.Y0 && Frame.Z0+.18>Paper.Z1);
    X::Take V;
    for (int Row=0;Row<4;++Row)
    {
        V.Row=Row;
        V.Cut(Phase::Proof);
        const auto P=Convert(X::Place(V,X::Slider));
        Close(P.X,67.-4.*Row);Close(P.Y,0.);Close(P.Z,100.18);
        int Digits=0;
        for (double T:{0.,1.98})
        {
            V.T=T;
            for (double S:{-1.,1.}) for (double D:{-1.,1.})
                Visible(Room,Table,V,279,{P.X+1.32*S,14.15*D,100.155});
            // Проецируем каждую вершину краски выбранной строки через
            // внутренний просвет рамки, в том числе на ближней кромке.
            for (const auto& Vertex:Ledger.Vertices)
            {
                const auto [A,B,C]=Vertex.Position;
                if (C<.154f || std::abs(A+61.-P.X)>1.52 || Vertex.Color[0]!=3) continue;
                const auto Mark=Minus(Plus({A,B,C},Convert(X::Place(V,X::Ledger))),P);
                for (auto PhaseNow:{Phase::Proof,Phase::Scan})
                {
                    auto View=V;View.Now=PhaseNow;
                    const auto Eye=Minus(Convert(X::Camera(View).Eye),P);
                    assert(First(Slider,Eye,Mark)>1.);
                }
                ++Digits;
            }
        }
        assert(Digits>128);
        for (int From=0;From<4;++From) for (int Hz:{30,60,120})
        {
            V.Cut(Phase::Scan);V.From=From;
            double Last=67.-4.*From;
            for (int I=0;I<=Hz/4;++I)
            {
                V.T=double(I)/Hz;
                const auto Current=X::Place(V,X::Slider);
                assert((Current.X-Last)*(P.X-Last)>=-1.e-8);
                assert(Current.X+Frame.X1<61.+Paper.X1 && Current.X+Frame.X0>61.+Paper.X0);
                Close(Current.Z,P.Z);Last=Current.X;
            }
            Close(Last,P.X);
        }
    }
}
}

int main()
{
    const auto Room=Set::Room(),Table=Set::Table(),Ledger=Set::Ledger(),Slider=Set::Slider();
    std::puts("part,vertices,triangles,bytes,min_x,max_x,min_y,max_y,min_z,max_z,max_roughness,max_metal");
    auto Bytes=Check(Room,"cafe",X::Room);
    Bytes+=Check(Table,"table",X::Table);
    Bytes+=Check(Ledger,"ledger",X::Ledger);
    Bytes+=Check(Slider,"slider",X::Slider);
    Bytes+=Check(Set::Phone(),"phone",X::Phone);
    Bytes+=Check(Set::Cup(),"cup",X::Cup);
    X::Take V;
    for (int Deal:{1,2,3})
    {
        V.Deal=Deal;
        assert(V.TicketNo()==(Deal==1 ? 14:Deal==2 ? 35:71));
        const auto Tag=Deal==1 ? "ticket14":Deal==2 ? "ticket35":"ticket71";
        assert(Bytes+Check(Set::Ticket(V.TicketNo()),Tag,X::Torn)<=4*1024*1024);
        const auto A=Bounds[X::Torn];
        Close(A.X1-A.X0,18.);Close(A.Y1-A.Y0,16.);
    }
    assert(Set::Ticket(48).Vertices.empty());
    Surface(Room,Table);
    Inserts(Room,Table);
    Rows(Room,Table,Slider,Ledger);
}
