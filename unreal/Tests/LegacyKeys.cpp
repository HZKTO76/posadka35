// №93. Проверяем весь ход обоих ключей, опору на шейки штифтов и
// ориентацию рельефного шрифта со стороны камеры, смотрящей вдоль +Y.
#include "../Source/Posadka35/PosadkaLegacyKeys.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace
{
using namespace PosadkaLegacy::Keys;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Vertex;
using PosadkaStory::FirstDeck::Detail::Cross;
using PosadkaStory::FirstDeck::Detail::Minus;
using PosadkaStory::FirstDeck::Detail::Plus;

Point Read(const float* P) {return {P[0],P[1],P[2]};}
double Dot(Point P,Point Q) {return P.X*Q.X+P.Y*Q.Y+P.Z*Q.Z;}
unsigned Colour(const Vertex& V)
{
    return (unsigned(V.Color[0])<<16)+(unsigned(V.Color[1])<<8)+V.Color[2];
}

void Geometry(const Mesh& M)
{
    assert(!M.Vertices.empty() && !M.Indices.empty() && M.Indices.size()%3==0);
    for (const auto& V:M.Vertices)
    {
        for (auto U:V.Position) assert(std::isfinite(U));
        const auto N=Read(V.Normal);
        assert(std::abs(Dot(N,N)-1.)<1.e-5);
        for (float U:V.UV) assert(U>=-13.f && U<=-12.f);
        assert(V.Color[3]==255);
    }
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        const auto& A=M.Vertices.at(M.Indices[I]);
        const auto& B=M.Vertices.at(M.Indices[I+1]);
        const auto& C=M.Vertices.at(M.Indices[I+2]);
        const auto N=Cross(Minus(Read(B.Position),Read(A.Position)),Minus(Read(C.Position),Read(A.Position)));
        const auto D=Plus(Read(A.Normal),Plus(Read(B.Normal),Read(C.Normal)));
        assert(Dot(N,N)>1.e-15 && Dot(N,D)<0.);
    }
}

// Слой краски поднимается над фоном. Все знаки, включая точки Ё,
// попадают на свои места при чтении в порядке убывания X.
void Letters(const Mesh& M,double X,double Z,double H,std::u32string_view Word,unsigned Paint,double Y)
{
    const double Step=.959*H;
    bool LeftDot=false,RightDot=false;
    for (std::size_t I=0;I<Word.size();++I)
    {
        const double U=X+(.5*(Word.size()-1)-double(I))*Step;
        int Hits=0;
        for (const auto& V:M.Vertices)
        {
            const auto P=Read(V.Position);
            if (std::abs(P.X-U)>.48*Step || std::abs(P.Z-Z)>.78*H || P.Y>Y-.10) continue;
            if (Colour(V)!=(Word[I]==U'/' ? Detail::Tangerine.RGB:Paint)) continue;
            assert(V.Normal[1]<-.99f && P.Y>=Y-.11);
            ++Hits;
            if (Word[I]==U'Ё' && P.Z>Z+.6*H)
            {
                LeftDot|=P.X>U+.1*H;
                RightDot|=P.X<U-.1*H;
            }
        }
        assert(Word[I]==U' ' ? Hits==0:Hits>=4);
    }
    if (Word==U"ЦАРЁВ") assert(LeftDot && RightDot);
}

void Rack(const Mesh& M)
{
    Geometry(M);
    int Wall=0;
    for (const auto& V:M.Vertices)
    {
        const auto P=Read(V.Position);
        assert(std::abs(P.X-520.)<=37. && std::abs(P.Z-151.)<=22.5);
        assert(P.Y>231. && P.Y<=239.);
        if (P.Y==239.) ++Wall;
    }
    assert(Wall>32);
    Letters(M,520.,165.36,3.21,U"ОБЩАК / ЧИТЫРКА",Detail::Stencil.RGB,234.54);
    for (bool Second:{false,true})
    {
        const auto A=Pivot(Second);
        Letters(M,A.X,157.23,3.38,Second ? U"УТЮГ":U"ЦАРЁВ",Detail::Name.RGB,234.60);
        int Neck=0;
        for (const auto& V:M.Vertices)
        {
            const auto P=Read(V.Position);
            const double R=std::hypot(P.X-A.X,P.Z-A.Z);
            if (std::abs(R-.32)<.0001 && std::abs(std::abs(P.Y-A.Y)-.28)<.0001) ++Neck;
            if (std::abs(P.X-A.X)>5. || P.Z<137.4 || P.Z>152.) continue;
            if (P.Y<233.) assert(R<.61); // Ничто, кроме самого штифта, не входит в ход кольца.
        }
        assert(Neck>=96);
    }
}

// При повороте вокруг Y расстояние кольца до оси постоянно. Учитываем
// прямые хорды сетки между вершинами, в том числе у зазора в пружине.
void Support(const Mesh& M)
{
    double Gap=1.;
    bool Near=false,Far=false;
    for (std::size_t I=0;I<M.Indices.size();I+=3)
    {
        for (int J=0;J<3;++J)
        {
            const auto A=Read(M.Vertices[M.Indices[I+J]].Position);
            const auto B=Read(M.Vertices[M.Indices[I+(J+1)%3]].Position);
            if (A.Z< -1.5 && B.Z< -1.5) continue;
            assert(std::abs(A.Y)<.28 && std::abs(B.Y)<.28);
            const auto D=Minus(B,A);
            const double U=D.X*D.X+D.Z*D.Z;
            const double T=U>0. ? std::clamp(-(A.X*D.X+A.Z*D.Z)/U,0.,1.):0.;
            Gap=std::min(Gap,std::hypot(A.X+T*D.X,A.Z+T*D.Z)-.32);
            if (std::abs(A.X)<.001 && std::abs(A.Z-.322)<.001)
            {
                Near|=A.Y<-.10;
                Far|=A.Y>.10;
            }
        }
    }
    assert(Gap>=0. && Gap<.003 && Near && Far);
}

void Travel(const Mesh& M,bool Second)
{
    Geometry(M);
    Support(M);
    const auto A=Pivot(Second);
    double Tip=0.;
    bool ColourMatch=false;
    for (const auto& V:M.Vertices)
    {
        Tip=std::min(Tip,double(V.Position[2]));
        ColourMatch|=Colour(V)==(Second ? Detail::Azure:Detail::Tangerine).RGB;
    }
    assert(ColourMatch && Tip< -12.4 && Tip> -13.4);
    assert(Angle(-1.,Second)==0. && Angle(.18,Second)==0. && Angle(6.,Second)==0.);
    assert(Angle(std::numeric_limits<double>::quiet_NaN(),Second)==0.);
    double Excursion=0.;
    int Reversals=0;
    double PreviousPeak=100.;
    for (int I=0;I<=720;++I)
    {
        const double T=I/120.,D=Angle(T,Second),B=Angle(T-1./120.,Second),C=Angle(T+1./120.,Second);
        if (T<=.18) assert(D==0.);
        if ((D-B)*(C-D)<0.)
        {
            assert(std::abs(D)<PreviousPeak);
            if (!Reversals) assert(D>11.5 && D<13. && T>.29 && T<.33);
            PreviousPeak=std::abs(D);
            ++Reversals;
        }
        assert(std::abs(D-B)<1.6 && std::abs(D)<15.);
        const auto R=D*std::numbers::pi/180.;
        const double S=std::sin(R),Cos=std::cos(R);
        Excursion=std::max(Excursion,std::abs(Tip*S));
        // Поворот Pitch UE. Дно лотка и обе таблички вне объёма хода.
        for (const auto& V:M.Vertices)
        {
            const auto [X,Y,Z]=V.Position;
            const auto Height=A.Z+Cos*Z+S*X;
            assert(std::abs(Cos*X-S*Z)<5. && Height>137.4 && Height<152.);
            assert(A.Y+Y>231. && A.Y+Y<233.);
        }
    }
    assert(Reversals>=20 && Reversals<=24 && PreviousPeak<.1 && Excursion>2.6);
    std::printf("%s,%zu,%zu,%.3f,%.3f,%d\n",Second ? "utug":"tsarev",
        M.Vertices.size(),M.Indices.size()/3,A.Z+Tip,Excursion,Reversals);
}
}

int main()
{
    const auto M=Board();
    Rack(M);
    assert(Pivot(false).X>Pivot(true).X && Angle(.45,false)*Angle(.45,true)<0.);
    std::puts("mesh,vertices,triangles,tip_z_cm,tip_travel_cm,reversals");
    std::printf("board,%zu,%zu,,,\n",M.Vertices.size(),M.Indices.size()/3);
    for (bool Second:{false,true}) Travel(Key(Second),Second);
}
