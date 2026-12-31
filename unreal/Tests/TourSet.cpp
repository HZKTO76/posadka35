// №62. Контакт печати, реквизит и видимость улик с игровых камер.
#include "../Source/Posadka35/PosadkaTourStage.h"
#include "../Source/Posadka35/PosadkaTourSet.h"
#include <cassert>
#include <cstdio>

namespace
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
namespace X=PosadkaTour;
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

// Проверяем отпечатанные линии целиком по последовательности координат и красок.
// Смена даты, потеря имени, номера или ноля в ведомости должна ломать тест.
void Printed(const Mesh& M,Point P,std::u32string_view Line,double H,Finish Inked)
{
    Mesh Label;
    Set::Detail::Type(Label,P,Line,H,Inked);
    const auto Match=[](const auto& A,const auto& B)
    {
        for (int I=0;I<3;++I)
            if (A.Color[I]!=B.Color[I] || std::abs(A.Position[I]-B.Position[I])>1.e-5) return false;
        return true;
    };
    assert(!Label.Vertices.empty() && std::search(M.Vertices.begin(),M.Vertices.end(),
        Label.Vertices.begin(),Label.Vertices.end(),Match)!=M.Vertices.end());
}

void Texts(const Room& Scene)
{
    namespace D=Set::Detail;
    Printed(Scene[X::Poster],{5.97,0.,.089},U"ЦАРЁВ",3.92,D::Chalk);
    Printed(Scene[X::Poster],{.31,0.,.089},U"17 МАЯ",2.87,D::Mint);
    Printed(Scene[X::Poster],{-3.71,0.,.089},U"ДК  20 00",2.21,D::Chalk);
    for (double X0:{-4.23,-3.13}) Hit(Scene[X::Poster],{X0,4.24,.089});
    Printed(Scene[X::Ledger],{8.48,6.,.093},U"240",2.22,D::Carbon);
    for (int I=0;I<2;++I)
    {
        const double Row=3.23-I*4.42;
        Printed(Scene[X::Ledger],{Row,-5.37,.093},I ? U"СОКОЛОВ":U"ВОРОНОВ",1.61,D::Blue);
        Printed(Scene[X::Booking],{Row,-5.37,.189},I ? U"БРОНЬ 2":U"БРОНЬ 1",1.55,D::Carbon);
        Printed(Scene[X::Ledger],{Row,4.61,.093},U"120",1.92,D::Blue);
        Printed(Scene[X::StubA+I],{.08,4.8,.092},I ? U"02":U"01",1.22,D::Blue);
    }
    Printed(Scene[X::Ledger],{-6.58,-5.39,.093},U"ПРОШЛО",1.92,D::Carbon);
    Printed(Scene[X::Ledger],{-6.58,4.61,.093},U"0",3.14,D::PrintRed);
    Printed(Scene[X::Imprint],{0.,0.,.03},U"ВХОД",1.12,D::PrintRed);
    Printed(Scene[X::Cell],{2.21,0.,.912},U"НЕТ",1.31,D::Copper);
}

void Inserts(Room& Scene,std::size_t OtherBytes)
{
    X::Take V;
    // На всех листах оставлен свободный от печати участок для пальца.
    for (double Dx:{-.6,0.,.6}) for (double Dy:{-.6,0.,.6})
    {
        Hit(Scene[X::Poster],{-6.+Dx,6.+Dy,.08});
        for (int I=0;I<=18;++I)
            Hit(Scene[X::Ledger],{-7.+.5*I+Dx,8.+Dy,.08});
    }
    for (int I:{X::Poster,X::Ledger,X::Cell,X::StubA,X::StubB})
    {
        const auto AtItem=Convert(X::Place(V,I));
        Hit(Scene[X::Breakfast],AtItem);
        const auto B=Bounds[I];
        assert(AtItem.X+B.X0>38. && AtItem.X+B.X1<110. &&
               AtItem.Y+B.Y0>-85. && AtItem.Y+B.Y1<85.);
        Close(B.Z0,0.);
    }
    for (auto P:{Phase::Poster,Phase::Ledger}) for (double T:{0.,1.,2.39})
    {
        V.Now=P;V.T=T;
        const auto Item=P==Phase::Poster ? X::Poster:X::Ledger;
        const auto AtItem=Convert(X::Place(V,Item));
        for (double DX:{-10.,0.,10.}) for (double DY:{-9.,0.,9.})
            Clear(Scene,V,Plus(AtItem,{DX,DY,.2}),Item);
    }
    for (int Version=0;Version<3;++Version)
    {
        V.Now=Phase::Phone;V.Reel=Version>0;V.Yard=Version==2;
        auto& Phone=Scene[X::Cell];
        Phone=Set::Piece(V,X::Cell);
        if (V.Reel)
        {
            const auto CellBytes=Check(Phone,V.Yard ? "yard":"chrome",X::Cell);
            assert(OtherBytes+CellBytes<=4*1024*1024);
            const double Y=V.Yard ? 1.69:.91;
            Printed(Phone,{1.42,Y,.958},U"17",.95,Set::Detail::Copper);
            Printed(Phone,{.12,Y,.958},U"ДК",.86,Set::Detail::Mint);
        }
        Printed(Phone,{5.13,0.,.914},U"КАДР 3",.91,Set::Detail::Pale);
        for (double Dx:{-.6,0.,.6}) for (double Dy:{-.6,0.,.6})
            Hit(Phone,{-3.+Dx,2.+Dy,.9});
        for (double T:{0.,1.,2.39})
        {
            V.T=T;
            Clear(Scene,V,{49.,-6.,75.},X::Cell);
        }
    }
}

// В накладке нет отверстий над именами, в том числе под углом к камере.
void HiddenNames(const Room& Scene)
{
    X::Take V;
    V.Now=Phase::Ledger;
    const auto Shift=Convert(X::Place(V,X::Booking));
    const auto C=Minus(Convert(X::Place(V,X::Ledger)),Shift);
    Close(Dot(C,C),0.);
    for (double T:{0.,1.,2.39})
    {
        V.T=T;
        const auto Eye=Minus(Convert(X::Camera(V).Eye),Shift);
        for (const auto& Vertex:Scene[X::Ledger].Vertices)
        {
            const auto [X,Y,Z]=Vertex.Position;
            if (Y<0. && X>-3. && X<5. && Z>.0925) assert(First(Scene[X::Booking],Eye,{X,Y,Z})<1.);
        }
    }
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3})
    {
        V={};
        V.Now=Phase::Decide;V.Seen=7;V.Found=true;V.Reel=true;
        assert(X::Visible(V,X::Booking));
        V.Advance(1./Hz,Pick,false);
        for (int K=0;K<8*Hz;++K)
        {
            assert(X::Visible(V,X::Booking)==(Pick!=3 || K<Hz*48/10));
            V.Advance(1./Hz,0,false);
        }
        for (int K=0;K<12*Hz && !V.Ready();++K) V.Advance(1./Hz,0,false);
        assert(V.Ready());
        assert(X::Visible(V,X::Booking)==(Pick!=3));
        V.Advance(1./Hz,0,false,true);
        assert(X::Visible(V,X::Booking));
    }
}

void StrokeTest(const Room& Scene)
{
    for (int Hz:{30,60,120}) for (int Millis:{0,500,900,1200})
    {
        X::Take V;
        V.Now=Phase::Stamp;
        double Prev=87.;
        int Flat=0;
        for (int K=0;K<14*Hz/10;++K)
        {
            assert(V.Now==Phase::Stamp && !X::Visible(V,X::Imprint) && !X::Visible(V,X::Smudge));
            const auto Head=Convert(X::Head(V)),Base=Convert(X::Place(V,X::Stamp));
            Close(Head.Z-Base.Z,9.92);
            assert(std::abs(Head.Z-Prev)*Hz<15.001 && Head.Z>=84. && Head.Z<=87.);
            if (V.OnBeat()) {Close(Head.Z,84.);++Flat;}
            else assert(Head.Z>84.);
            Prev=Head.Z;
            if (K==0 || K==9*Hz/10 || K==14*Hz/10-1)
            {
                Clear(Scene,V,Head,X::Stamp);
                for (double Dx:{-1.,0.,1.}) for (double Dy:{-1.,0.,1.})
                    Hit(Scene[X::Stamp],Plus(Minus(Head,Base),{Dx,Dy,0.}));
            }
            V.Advance(1./Hz,0,Millis>0 && (K+1)*1000==Hz*Millis);
        }
        assert(Flat>=int(Hz*.36));
        const bool Success=Millis==900;
        assert(V.Now==(Success ? Phase::Torn:Phase::Lost));
        assert(X::Visible(V,X::Imprint)==Success && X::Visible(V,X::Smudge)!=Success);
        Close(X::Head(V).Z,87.);
        for (double T:{0.,1.,2.39})
        {
            V.T=T;
            Clear(Scene,V,{50.,66.8,74.14},X::StubA);
        }
    }
}

}
int main()
{
    constexpr const char* Names[]={"hall","service","poster","cell","ledger","first","second",
        "stamp","seal","smear","booking"};
    Room Scene;
    std::size_t Bytes=0,CellBytes=0;
    std::puts("part,vertices,triangles,bytes,x0,x1,y0,y1,z0,z1,max_roughness,max_metallic");
    for (int Item=0;Item<X::Total;++Item)
    {
        Scene[Item]=Set::Piece({},Item);
        const auto PieceBytes=Check(Scene[Item],Names[Item],Item);
        if (Item==X::Cell) CellBytes=PieceBytes;
        Bytes+=PieceBytes;
    }
    Texts(Scene);Inserts(Scene,Bytes-CellBytes);HiddenNames(Scene);StrokeTest(Scene);
    assert(Bytes<=4*1024*1024);
}
