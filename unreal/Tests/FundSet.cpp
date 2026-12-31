// №59. Касания и показания калькулятора по треугольникам игрового реквизита.
#include "../Source/Posadka35/PosadkaFundStage.h"
#include "../Source/Posadka35/PosadkaFundSet.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace X=PosadkaFund;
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


void Contacts(const std::array<Mesh,X::Total>& Scene)
{
    X::Take V;
    for (int Item:{X::Cashbox,X::Ledger})
    {
        const auto P=Convert(X::Place(V,Item));
        const auto A=Bounds[Item],B=Bounds[X::Bench];
        Close(P.Z+A.Z0,92.);
        assert(P.X+A.X0>B.X0 && P.X+A.X1<B.X1 && P.Y+A.Y0>B.Y0 && P.Y+A.Y1<B.Y1);
        Close(First(Scene[X::Bench],Plus(P,{0.,0.,30.}),P),1.);
    }
    for (double DX:{-.5,0.,.5}) for (double DY:{-.5,0.,.5})
    {
        const auto Hit=[&](int Item,Point Spot)
        {
            const auto P=Minus(Plus(Spot,{DX,DY,0.}),Convert(X::Place(V,Item)));
            Close(First(Scene[Item],Plus(P,{0.,0.,15.}),P),1.);
        };
        Hit(X::Cashbox,{56.,-32.,106.});
        Hit(X::Bench,{49.,0.,96.5});
        Hit(X::Key,{54.,32.,94.});
        Hit(X::Ledger,{54.,32.,92.68});
    }
    V.Now=Phase::Answer;
    for (int I=1;I<=3;++I)
    {
        V.Pick=I;
        for (int J=0;J<=480;J+=5)
        {
            V.T=J/120.;
            const auto P=Convert(X::Place(V,X::Ledger)),K=Convert(X::Place(V,X::Key));
            Close(P.Y,K.Y);Close(P.X-K.X,10.5);Close(K.Z-P.Z,.68);
            const auto A=Bounds[X::Ledger];
            assert(P.Y+A.Y0>9.5 && P.Y+A.Y1<Bounds[X::Bench].Y1);
            assert(K.X+Bounds[X::Key].X0>P.X+A.X0 && K.X+Bounds[X::Key].X1<P.X+A.X1);
            for (int Side:{-1,1})
            {
                const Point Corner{P.X,P.Y+Side*10.,92.};
                Close(First(Scene[X::Bench],Plus(Corner,{0.,0.,6.}),Corner),1.);
            }
        }
    }
}

// Считываем уже нанесённые светлые сегменты с треугольников, в порядке
// АБВГДЕЖ часового индикатора. Это ловит неверный разряд и отражение осей.
int Read(const Mesh& M)
{
    constexpr std::string_view Patterns[]={"1111110","0110000","1101101","1111001","0110011",
                                           "1011011","1011111","1110000","1111111","1111011"};
    constexpr double U[]{0.,.67,.67,0.,-.67,-.67,0.},V[]{1.47,.73,-.73,-1.47,-.73,.73,0.};
    int Total=0;
    for (double Y:{-6.83,-4.08,-2.04,0.,2.60,4.64,6.68})
    {
        std::string Code;
        for (int I=0;I<7;++I)
        {
            unsigned RGB=0;
            const Point Target{V[I],Y+U[I],.024};
            Close(First(M,Plus(Target,{0.,0.,1.}),Target,&RGB),1.);
            assert(RGB==Set::Detail::Cold.RGB || RGB==Set::Detail::Ghost.RGB);
            Code+=RGB==Set::Detail::Cold.RGB ? '1':'0';
        }
        const auto It=std::find(std::begin(Patterns),std::end(Patterns),Code);
        assert(It!=std::end(Patterns));
        Total=10*Total+int(It-std::begin(Patterns));
    }
    return Total;
}

void Indicators(const std::array<Mesh,X::Total>& Scene)
{
    for (int Amount=1300000;Amount<=2100000;Amount+=50000)
        assert(Read(Set::Detail::Display(Amount,1))==Amount);
    for (int K=0;K<8;++K)
    {
        X::Take V;
        V.BusPaid=K&1;V.BagLost=K&2;V.LeftAnton=K&4;
        for (int Plan=1;Plan<=3;++Plan)
        {
            V.Pick=Plan;
            const auto M=Set::Piece(V,X::Save+Plan-1);
            assert(Read(M)==V.Amount());
            V.Now=Phase::Review;V.T=1.;
            const auto Eye=Convert(X::Camera(V).Eye);
            // Видны крайние цифры и центр. Ни крышка, ни смета их не заслоняют.
            for (double Y:{-7.5,0.,7.35})
            {
                const Point P{72.,Y,96.524};
                for (int J=X::Room;J<X::Save;++J)
                {
                    const auto Shift=Convert(X::Place(V,J));
                    assert(First(Scene[J],Minus(Eye,Shift),Minus(P,Shift))>1.);
                }
            }
        }
    }
}
}

int main()
{
    constexpr const char* Names[]={"garage","bench","box","key","estimate","save","club","share"};
    std::array<Mesh,X::Total> Scene;
    std::size_t Bytes=0;
    std::puts("part,vertices,triangles,bytes,x0,x1,y0,y1,z0,z1,max_roughness,max_metallic");
    for (int Item=0;Item<X::Total;++Item)
    {
        Scene[Item]=Set::Piece({},Item);
        Bytes+=Check(Scene[Item],Names[Item],Item);
    }
    Contacts(Scene);
    Indicators(Scene);
    assert(Bytes<=4*1024*1024);
}
