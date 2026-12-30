// Детали «Старлета», см UE. Сетка статична, латунь, эмаль, дерево и ткань
// используют параметры вершин MI_1. Знаки нарисованы специально для мотеля.
#pragma once
#include "PosadkaGurney.h"
#include <string_view>

namespace PosadkaStarlet::Room
{
using PosadkaStory::Handset::Mesh;
namespace Craft
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
using PosadkaStory::Handset::Point;
constexpr Finish Brass{0x916139,.28f,.78f},Gilt{0xdfa956,.26f,.62f},Dull{0x75401f,.56f,.46f},
    Elm{0x3b170c,.45f,.025f},Ash{0x562a15,.36f,.02f},Grain{0x30160b,.53f,.01f},Scratch{0x845239,.79f,.01f},
    Lacquer{0x290d09,.33f,.034f},Maroon{0x390909,.61f,.012f},Vermilion{0x760906,.32f,.025f},
    Bottle{0x03251c,.29f,.055f},Pine{0x102521,.67f,.02f},Jade{0x245350,.26f,.01f},
    Porcelain{0xccc19d,.29f,.02f},Light{0xffe7a0,.44f,.01f},Paper{0xaf996c,.89f,0.f},
    Plaster{0x705740,.89f,0.f},Silk{0x866542,.76f,.01f},Lace{0xb9a673,.97f,.005f},
    Sheet{0x899689,.91f,.003f},Seam{0x697666,.97f,.006f},Ink{0x101416,.85f,.004f};

inline void Yaw(Mesh& M,std::size_t Begin,Point At,double Degrees)
{
    const double C=std::cos(Pi*Degrees/180.),S=std::sin(Pi*Degrees/180.);
    for (auto K=Begin;K<M.Vertices.size();++K)
    {
        auto& V=M.Vertices[K];
        for (auto* P:{V.Position,V.Normal})
        {
            const double X=P[0],Y=P[1];
            P[0]=float(C*X-S*Y); P[1]=float(S*X+C*Y);
        }
        V.Position[0]+=float(At.X);
        V.Position[1]+=float(At.Y);
        V.Position[2]+=float(At.Z);
    }
}

// Один короткий скруглённый торец для фурнитуры с невидимой обратной стороной.
inline void Plaque(Mesh& M,Point P,double W,double H,double D,double R,Finish F,int N=3,Axis A=Axis::Face)
{
    const double B=std::min(.4*D,.53*R);
    M.Part(P,A,W*.5-R,H*.5-R,N,{{0.,R,-47.,F},{D-B,R,0.,F},{D,R-B,78.,F}});
}

struct Pen
{
    Mesh& M;
    Point Centre;
    bool Flat=false;
    void Dot(double U,double V,Finish F) const
    {
        if (Flat) M.Add(Plus(Centre,{V,U,0.}),{0.,0.,1.},F);
        else M.Add(Plus(Centre,{0.,U,V}),{-1.,0.,0.},F);
    }
    void Line(double W,Finish F,std::initializer_list<std::array<double,2>> P) const
    {
        const auto Dir=[](const auto& A,const auto& B)
        {
            const double X=B[0]-A[0],Y=B[1]-A[1],L=std::hypot(X,Y);
            return Point{X/L,Y/L,0.};
        };
        for (auto Q=P.begin();Q!=P.end();++Q)
        {
            const auto A=Q==P.begin() ? Dir(*Q,Q[1]):Dir(Q[-1],*Q);
            const auto B=Q+1==P.end() ? A:Dir(*Q,Q[1]);
            const double R=W*.5/(1.+A.X*B.X+A.Y*B.Y);
            const auto K=Mesh::Index(M.Vertices.size());
            for (double S:{-1.,1.}) Dot((*Q)[0]-S*R*(A.Y+B.Y),(*Q)[1]+S*R*(A.X+B.X),F);
            if (Q!=P.begin()) M.Indices.insert(M.Indices.end(),{K-2,K,K-1,K-1,K,K+1});
        }
    }
    void Star(double W,Finish F) const
    {
        const auto K=Mesh::Index(M.Vertices.size());
        Dot(0.,0.,F);
        for (int I=0;I<10;++I)
        {
            const double A=Pi*(.5+I*.2),R=I%2 ? W*.455:W;
            Dot(R*std::cos(A),R*std::sin(A),F);
        }
        for (unsigned I=0;I<10;++I) M.Indices.insert(M.Indices.end(),{K,K+I+1,K+(I+1)%10+1});
    }
    void Text(std::u32string_view S,double H,Finish F,double Lean=0.,double Weight=.13) const
    {
        const double K=H*.1;
        for (std::size_t I=0;I<S.size();++I)
        {
            const auto Begin=M.Vertices.size();
            const auto L=[&](std::initializer_list<std::array<double,2>> Points){Line(10.*Weight,F,Points);};
            switch (S[I])
            {
            case U'А': L({{-.45,0},{3.,10.18}}); L({{3.,10.18},{6.45,0}}); L({{2.4,9.51},{3.61,9.51}}); L({{.61,3.31},{5.52,3.31}}); break;
            case U'В': L({{0,0},{0,10},{4.1,10},{5.4,9.2},{5.8,8},{5.65,6.54},{4.5,5.22},{0,5.22}}); L({{4.28,5.22},{5.7,4.3},{6,2.5},{5.7,1},{4.47,0},{-.66,0}}); break;
            case U'Е': L({{6,10},{0,10},{0,0},{6,0}}); L({{0,5},{5.26,5}}); break;
            case U'К': L({{0,10.6},{0,-.6}}); L({{6.29,10.4},{1.66,5},{6.29,-.38}}); L({{0,5},{2.43,5}});break;
            case U'Л': L({{-.57,0},{.29,.18},{1.06,2.11},{1.45,10},{6,10},{6,-.63}}); break;
            case U'М': L({{-.1,-.6},{-.1,10},{3,3.2},{6.1,10},{6.1,-.6}}); break;
            case U'О':case U'0': L({{3.1,0},{1.5,0},{.34,1},{0,2.88},{0,7.1},{.34,9},{1.5,10},{4.5,10},{5.66,9},{6,7.1},{6,2.88},{5.66,1},{4.5,0},{2.9,0}}); break;
            case U'Р': L({{0,-.6},{0,10},{4.6,10},{5.72,9.05},{6,7.6},{5.8,5.65},{4.51,4.74},{0,4.74}}); break;
            case U'С': L({{6,7.1},{5.74,8.87},{4.51,10},{1.57,10},{.3,8.8},{0,7},{0,3},{.3,1.2},{1.57,0},{4.51,0},{5.74,1.13},{6,2.9}}); break;
            case U'Т': L({{-.61,10},{6.61,10}}); L({{3,10},{3,-.61}}); break;
            case U'Х': L({{-.33,10.41},{6.33,-.41}}); L({{6.33,10.41},{-.33,-.41}}); break;
            case U'Ь': L({{0,10.6},{0,0},{4.4,0},{5.68,1.2},{6,2.7},{5.68,4.2},{4.4,5.4},{0,5.4}}); break;
            case U'1': L({{.6,7.9},{3.46,10},{3.46,0}}); L({{.5,0},{6,0}}); break;
            case U'2': L({{0,7.49},{.57,9},{2,10},{4.41,10},{5.6,9},{6,7.29},{5.41,5.78},{.18,.35}}); L({{-.19,0},{6.31,0}}); break;
            case U'3': L({{.1,8.7},{1.53,10},{4.57,10},{5.78,8.88},{5.78,6.4},{4.4,5.18},{2.43,5.18}}); L({{4.4,5.18},{6,3.88},{6,1.63},{4.49,0},{1.69,0},{0,1.37}}); break;
            case U'4': L({{4.6,10},{-.1,3.2},{6.63,3.2}}); L({{4.61,10.5},{4.61,-.6}}); break;
            case U'5': L({{6,10},{.37,10},{.14,5.35},{4.39,5.35},{5.84,4.14},{6,2.45},{5.52,1.03},{4.18,0},{1.76,0},{.16,1.22}});break;
            case U'6': L({{5.8,8.8},{4.3,10},{1.79,10},{.35,8.84},{0,6},{0,2.14},{1.6,0},{4.53,0},{6,1.49},{6,3.89},{4.63,5.45},{1.96,5.45},{0,4.49}});break;
            case U'7': L({{-.53,10},{6.06,10},{1.49,-.45}}); L({{1.23,4.73},{5.93,4.73}}); break;
            case U'8': L({{3,5.1},{1,5.5},{.31,6.45},{.31,8.49},{1.85,10},{4.15,10},{5.69,8.49},{5.69,6.45},{5,5.5},{3,5.1},{.93,4.58},{0,3.27},{0,1.66},{1.64,0},{4.36,0},{6,1.66},{6,3.27},{5.07,4.58},{3,5.1}});break;
            default: break;
            }
            for (auto J=Begin;J<M.Vertices.size();++J)
            {
                auto* P=M.Vertices[J].Position;
                const auto AxisV=Flat ? 0:2;
                const double V=P[AxisV]-(Flat ? Centre.X:Centre.Z)-5.;
                P[1]=float(Centre.Y+K*(P[1]-Centre.Y+(double(I)-.5*(S.size()-1))*9.7-3.+Lean*V));
                P[AxisV]=float((Flat ? Centre.X:Centre.Z)+K*V);
            }
        }
    }
};

struct Noise
{
    unsigned Seed;
    double Next()
    {
        Seed=Seed*1664525u+1013904223u;
        return double(Seed>>8)/16777216.;
    }
};

// Длинные разрывы волокон и выщерблины по краю столешницы.
// Декор не участвует в контакте с предметами, центр остаётся чистым.
inline void Veneer(Mesh& M,Point At,double W,double H,unsigned Seed)
{
    Noise Phase{Seed};
    const Pen Draw{M,At,true};
    for (int I=0;I<116;++I)
    {
        const double U=(Phase.Next()-.5)*(W-30.),V=(Phase.Next()-.5)*(H-3.1);
        if (std::abs(U)<27. && std::abs(V)<22.) continue;
        const double R=.06+.25*Phase.Next(),L=1.+13.*Phase.Next();
        Draw.Line(.042+.072*Phase.Next(),I%4 ? Grain:Scratch,{{U-L,V},{U-.3*L,V+R},{U+.35*L,V+.7*R},{U+L,V}});
    }
    // Вода из стакана проникает под повреждённый лак не по всей окружности.
    const double CentreY=Seed==2187u ? 19.6:51.8;
    const double CentreX=Seed==2187u ? -15.3:-27.3;
    for (int I=0;I<83;++I)
    {
        const double A=I*Pi*2./83.,R=3.81+.19*Phase.Next();
        if (std::cos(3.*A-.22)+.6*std::sin(9.*A)<-.36) continue;
        const double L=.036+.054*Phase.Next();
        const double U=CentreY+R*std::cos(A),V=CentreX+R*std::sin(A);
        const double End=CentreY+R*std::cos(A+L),T=CentreX+R*std::sin(A+L);
        Draw.Line(.071+.23*Phase.Next(),I%4 ? Elm:Grain,{{U,V},{End,T}});
    }
    for (int I=0;I<15;++I)
    {
        const double Y=(Phase.Next()-.5)*(W-43.);
        const double X=(I%2 ? -1.:1.)*(H*.5-2.6-4.39*Phase.Next());
        const double R=.61+1.53*Phase.Next(),L=3.1*R;
        Draw.Line(.063,Elm,{{Y-L,X},{Y-1.,X+.34*R},{Y+.41,X+.42*R},
                            {Y+L*.73,X+.06*R},{Y+L,X}});
        Draw.Line(.117,Elm,{{Y-L*.38,X-.11},{Y,X-.12*R},{Y+L*.34,X-.04}});
    }
    for (int I=0;I<55;++I)
    {
        const double U=(Phase.Next()-.5)*(W-14.),V=-H*.5+.66+.91*Phase.Next();
        Draw.Line(.054+.15*Phase.Next(),Scratch,{{U,V},{U+.63+2.*Phase.Next(),V+.12}});
    }
}
}
}
