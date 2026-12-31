// №60. Контакты с картами, столом, телефонами и номера комнат по треугольникам игрового реквизита.
#include "../Source/Posadka35/PosadkaSuiteStage.h"
#include "../Source/Posadka35/PosadkaSuiteSet.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace X=PosadkaSuite;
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
double First(const Mesh& M,Point Eye,Point Target,unsigned* RGB=nullptr)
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
        if (RGB && D<Best)
        {
            const auto& C=M.Vertices[M.Indices[I]].Color;
            *RGB=unsigned(C[0])*65536+unsigned(C[1])*256+unsigned(C[2]);
        }
        Best=std::min(Best,D);
    }
    return Best;
}


Point Convert(PosadkaFirst::Point P){return {P.X,P.Y,P.Z};}
void Close(double A,double B){assert(std::abs(A-B)<.0001);}

using Room=std::array<Mesh,X::Total>;

void Hit(const Mesh& M,Point P)
{
    Close(First(M,Plus(P,{0.,0.,12.}),P),1.);
}

void Clear(const Room& Scene,const X::Take& V,Point Target,int Skip)
{
    const auto Eye=Convert(X::Camera(V).Eye);
    for (int I=0;I<X::Total;++I)
        if (I!=Skip && X::Visible(V,I))
        {
            const auto Shift=Convert(X::Place(V,I));
            assert(First(Scene[I],Minus(Eye,Shift),Minus(Target,Shift))>1.);
        }
}

void Contacts(const Room& Scene)
{
    for (bool Friend:{false,true})
    {
        X::Take V;
        V.Now=Phase::Card;V.Utug=Friend;
        const int Pass=Friend ? X::SCard:X::VCard,Mobile=Friend ? X::SPhone:X::VPhone;
        const auto Phone=Convert(X::PhoneAt(Friend));
        Hit(Scene[X::Table],Convert(X::Place(V,Mobile)));
        Hit(Scene[X::Table],{7.,Friend ? 50.:-50.,44.});
        for (double DX:{-.5,0.,.5}) for (double DY:{-.5,0.,.5})
        {
            const Point D{DX,DY,0.};
            Hit(Scene[Pass],Plus(D,Minus(Convert(X::CardAt(V,Friend)),Convert(X::Place(V,Pass)))));
            Hit(Scene[Mobile],Plus(D,Minus(Phone,Convert(X::Place(V,Mobile)))));
            Hit(Scene[X::Table],Plus(D,{49.,42.,74.}));
        }
        for (int Hz:{30,60,120})
        {
            double Last=54.;
            for (int I=0;I<=2*Hz;++I)
            {
                V.T=double(I)/Hz;
                const auto Card=Convert(X::CardAt(V,Friend));
                Close(Card.Z,96.15);Close(Card.Y,Friend ? 46.:-46.);
                assert(Card.X<=Last && (Last-Card.X)*Hz<15.01);
                assert(Card.X+Bounds[Pass].X0>38. && Card.X+Bounds[Pass].X1<103.);
                Last=Card.X;
                if (I%(Hz/3)==0) Clear(Scene,V,Card,Pass);
            }
            Close(Last,44.);
        }
        V.Pick=2;V.Now=Friend ? Phase::Signal:Phase::Review;V.T=0.;
        Clear(Scene,V,Phone,Mobile);
    }
}

// Ноль в таблице соответствует верхней перекладине. Затем по часовой стрелке,
// последняя перекладина в середине. Считываем цвет в центре каждого штриха.
int Read(const Mesh& M,bool Friend)
{
    constexpr std::string_view Patterns[]={"1111110","0110000","1101101","1111001","0110011",
                                           "1011011","1011111","1110000","1111111","1111011"};
    constexpr double U[]={0.,1.17,1.17,0.,-1.17,-1.17,0.},V[]={2.41,1.22,-1.22,-2.41,-1.22,1.22,0.};
    int Total=0;
    for (double Y:{-3.32,0.,3.32})
    {
        std::string Code;
        for (int I=0;I<7;++I)
        {
            unsigned RGB=0;
            const Point Target{V[I]-.86,Y+U[I]+(Friend ? 7.:-7.),.017};
            Close(First(M,Plus(Target,{0.,0.,1.}),Target,&RGB),1.);
            assert(RGB==Set::Detail::Ice.RGB || RGB==Set::Detail::Tungsten.RGB || RGB==Set::Detail::Depth.RGB);
            Code+=RGB==Set::Detail::Depth.RGB ? '0':'1';
        }
        if (Code=="0000001") Total=-1;
        else
        {
            const auto It=std::find(std::begin(Patterns),std::end(Patterns),Code);
            assert(It!=std::end(Patterns) && Total>=0);
            Total=10*Total+int(It-std::begin(Patterns));
        }
    }
    return Total;
}

void Indicators(const Room& Scene)
{
    for (int Pick=0;Pick<3;++Pick)
    {
        X::Take V;
        V.Pick=Pick;V.Now=Pick ? Phase::Answer:Phase::Choose;
        V.T=Pick==1 ? 6.:3.6;
        const auto Item=X::Offer+Pick;
        assert(X::Visible(V,Item));
        if (Pick) assert(X::Camera(V).Cut==387);
        assert(Read(Scene[Item],false)==(Pick ? 403:-1));
        assert(Read(Scene[Item],true)==(Pick==2 ? 704:Pick ? 403:-1));
        for (double Y:{-11.5,-4.,4.,11.5})
            Clear(Scene,V,{78.,Y,101.017},Item);
    }
}
}

int main()
{
    constexpr const char* Names[]={"lobby","bedroom","desk","table","voronov","sokolov",
        "offer","403x2","403_704","tsarev","utug"};
    Room Scene;
    std::size_t Bytes=0;
    std::puts("part,vertices,triangles,bytes,x0,x1,y0,y1,z0,z1,max_roughness,max_metallic");
    for (int Item=0;Item<X::Total;++Item)
    {
        Scene[Item]=Set::Piece({},Item);
        Bytes+=Check(Scene[Item],Names[Item],Item);
    }
    Contacts(Scene);
    Indicators(Scene);
    assert(Bytes<=5*1024*1024);
}
