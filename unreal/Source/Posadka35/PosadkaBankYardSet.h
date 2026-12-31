// №53 «Низко пошёл». Сантиметры UE, X вдоль проезда, Y вправо.
// Грунт уже участвует в физике колёс. Рифлёный настил и разметка только видимы.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaBankYard::Set
{
using PosadkaStory::Handset::Mesh;
struct Location {double X,Y;};
inline constexpr Location Posts[]={{-400.,-325.},{-400.,325.},{-17.,-326.},{24.,329.},
                                   {400.,-325.},{400.,325.},{-640.,345.}};
inline constexpr int Sign=6;
static_assert(std::size(Posts)==Sign+1);

// Высоты отдельных оснований нужны на обоих скатах двора.
// Диапазон сетки заплаты 2,4 × 4,4 м. Ошибка по P35M проверяется через каждые 5 см.
struct Ground
{
    double Grid[7][9]{};
    struct Foot {double Z,DX,DY;};
    Foot Feet[Sign+1]{};

    double Level(double X,double Y) const
    {
        const double U=std::clamp(X/40.+3.,0.,6.),V=std::clamp(Y/55.+4.,0.,8.);
        const auto I=std::min(5,int(U)),J=std::min(7,int(V));
        const auto Row=[&](int K){return std::lerp(Grid[K][J],Grid[K][J+1],V-J);};
        return std::lerp(Row(I),Row(I+1),U-I);
    }

    template<class Sample> bool Survey(const Sample& Height)
    {
        const auto Read=[&](double X,double Y,double& Z)
        {
            return Height(X,Y,Z) && std::isfinite(Z);
        };
        for (int I=0;I<=6;++I) for (int J=0;J<=8;++J)
        {
            double& Z=Grid[I][J];
            if (!Read((I-3)*40.,(J-4)*55.,Z) || (I && std::abs(Z-Grid[I-1][J])>6.) ||
                (J && std::abs(Z-Grid[I][J-1])>8.)) return false;
        }
        for (int I=0;I<=Sign;++I)
        {
            const auto [X,Y]=Posts[I];
            double A,B,C,D;
            if (!Read(X-20.,Y-20.,A) || !Read(X-20.,Y+20.,B) ||
                !Read(X+20.,Y-20.,C) || !Read(X+20.,Y+20.,D)) return false;
            const Foot F{.25*(A+B+C+D),(C+D-A-B)/80.,(D+B-A-C)/80.};
            if (std::hypot(F.DX,F.DY)>.14 || std::abs(A+D-B-C)>1.8 ||
                std::abs(F.Z-Level(X,Y))>12.+.14*std::hypot(X,Y)) return false;
            Feet[I]=F;
        }
        return true;
    }
};

namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
inline constexpr Finish Rust{0x3c1909,.77f,.27f},Belt{0xcbccc1,.35f,.16f},Safety{0xe92c02,.46f,.005f},
    Zinc{0x72736c,.44f,.68f},Plate{0x302c29,.53f,.55f},Soot{0x040505,.54f,.01f};

// Обжимные полосы, полая шейка, толстый башмак из вторичной резины.
inline void Cone(Mesh& M,bool Faded)
{
    Shell(M,{},Axis::Top,35.,35.,4.5,3.6,Rubber,5,.64);
    const auto Dye=Faded ? Finish{0xb22d08,.57f,.01f}:Safety;
    M.Part({},Axis::Top,0.,0.,12,{{4.1,14.1,-90.,Rubber},{4.8,14.24,0.,Rubber},
        {5.3,13.86,52.,Wire},{5.31,13.,90.,Wire},{6.2,12.4,23.,Dye},
        {16.,10.44,11.,Dye},{23.,9.04,11.,Belt},{31.,7.44,11.,Dye},{38.,6.04,11.,Belt},
        {49.,3.84,11.,Dye},{49.6,3.68,33.,Dye},{50.,3.2,78.,Dye},{50.,2.38,90.,Dye},
        {49.6,2.1,161.,Rust},{43.,2.1,180.,Rubber},{42.99,2.,90.,Rubber}});
    for (double S:{-1.,1.}) for (double T:{-1.,1.})
        Shell(M,{13.75*S,13.75*T,4.31},Axis::Top,2.2,2.2,.42,1.1,Wire,3);
}

inline void Limit(Mesh& M)
{
    Shell(M,{},Axis::Top,37.,48.,8.4,4.5,Rubber,6,1.);
    Shell(M,{0.,0.,8.1},Axis::Top,17.,24.,1.4,1.7,Zinc,4,.19);
    for (double S:{-1.,1.}) for (double T:{-1.,1.})
        Shell(M,{8.8*S,6.1*T,9.4},Axis::Top,2.7,2.7,1.5,1.35,Trim,2);
    Shell(M,{0.,0.,9.4},Axis::Top,7.3,7.3,16.,3.65,Trim,9,.21);
    Shell(M,{0.,0.,25.2},Axis::Top,5.6,5.6,115.,2.8,Zinc,9,.23);
    for (double Z:{102.,134.})
    {
        Shell(M,{-2.3,0.,Z},Axis::Face,39.,4.3,1.9,.42,Trim,3,.21);
        for (double S:{-1.,1.}) Shell(M,{-2.3,S*13.,Z},Axis::Back,2.6,2.6,1.8,1.3,Steel,2,.22);
    }
    // Краска на общем торце щита, без трёх соприкасающихся дисков.
    M.Part({-4.,0.,118.},Axis::Face,0.,0.,24,{{0.,29.36,-90.,Zinc},{.1,29.92,-40.,Zinc},
        {.35,30.,0.,Trim},{1.2,30.,0.,Trim},{1.46,29.66,76.,Zinc},{1.49,29.1,90.,Zinc},
        {1.5,24.4,90.,{0xc60502,.36f,.04f}},{1.51,23.91,90.,{0xffc80d,.4f,.01f}}});
    Pen{M,{-5.64,0.,118.}}.Text(U"15",22.,Soot,0.,.18);
}

// Края настила утоплены в отсыпку. Две половины раздельно прижаты по углам.
// Протёртые вершины рифления светлеют в следах колёс Читырки.
inline void Deck(Mesh& M,const Ground& G)
{
    const auto Dirt=[&](double X,double Y)
    {
        const double End=std::min(106.-std::abs(X)+6.*std::sin(.069*Y+.006*X)+4.*std::cos(.011*Y*X),
                                  211.-std::abs(Y)+5.*std::sin(.28*X)+3.*std::sin(Y-.61*X));
        const double Ruts=std::exp(-.0029*std::pow(std::abs(Y-2.*std::sin(X*.026))-70.,2.));
        const double Chips=.115*std::sin(4.83*X*Y+.04*Y)*std::cos(7.19*Y-.42*X);
        return G.Level(X,Y)-.29+1.03*std::clamp(End/17.,0.,1.)+Chips-.21*Ruts;
    };
    const auto Surface=[&](double X,double Y)
    {
        return G.Level(X,Y)+1.22-1.12*std::clamp((std::abs(X)-53.)/3.,0.,1.)
            -.78*std::clamp((std::abs(Y)-190.)/3.,0.,1.);
    };
    Noise Stone{5358};
    const auto Grid=[&](int W,int H,double DX,double DY,double Y0,const auto& Level,bool SheetMetal)
    {
        for (int J=0;J<=H;++J) for (int I=0;I<=W;++I)
        {
            const double X=(I-.5*W)*DX,Y=Y0+J*DY;
            const auto N=Unit({Level(X-.5,Y)-Level(X+.5,Y),Level(X,Y-.5)-Level(X,Y+.5),1.});
            const double Wear=std::exp(-.0017*std::pow(std::abs(Y)-70.,2.));
            const double Gravel=2.*Stone.Next()-1.;
            const auto C=unsigned(32.+14.*Gravel+2.*std::sin(X*.08-.029*Y)-9.*Wear);
            const auto K=Mesh::Index(M.Vertices.size()),Span=Mesh::Index(W+1);
            const Finish Soil{C*65536u+(C-3)*256u+C-6,float(.91-.2*Wear-.05*Gravel),.002f};
            const Finish SteelTop{0x171410u+unsigned(11+8*Gravel+17*Wear)*0x010101u,float(.69-.24*Wear),.59f};
            M.Add({X,Y,Level(X,Y)},N,SheetMetal ? SteelTop:Soil);
            if (I && J) M.Indices.insert(M.Indices.end(),{K-Span-1,K-1,K,K-Span-1,K,K-Span});
        }
    };
    Grid(48,88,5.,5.,-220.,Dirt,false);
    for (double Side:{-1.,1.})
    {
        Grid(56,48,2.,4.,Side<0. ? -193.:1.,Surface,true);
        for (double X:{-47.,47.}) for (double D:{8.,94.,184.})
        {
            const Point P{X,Side*D,Surface(X,Side*D)-.17};
            Shell(M,P,Axis::Top,5.4,5.4,.46,2.7,Rust,4);
            Shell(M,Plus(P,{0.,0.,.38}),Axis::Top,3.5,3.5,.72,1.75,Trim,2);
        }
        for (int I=-4;I<=4;++I) for (int J=1;J<=18;++J)
        {
            const double X=I*10.,Y=Side*J*10.,S=(I+J)%2 ? 1.:-1.;
            const auto K=Mesh::Index(M.Vertices.size());
            const auto Tint=std::abs(J-7)<=1 ? Zinc:Plate;
            const Point U{2.7,S*2.7,0.},V{-.54*S,.54,0.};
            for (auto P:{U,V,Scale(U,-1.),Scale(V,-1.)})
                M.Add({X+P.X,Y+P.Y,Surface(X+P.X,Y+P.Y)-.035},Unit({P.X,P.Y,2.}),Trim);
            M.Add({X,Y,Surface(X,Y)+.36},{0.,0.,1.},Tint);
            for (unsigned N=0;N<4;++N) M.Indices.insert(M.Indices.end(),{K+(N+1)%4,K+N,K+4});
        }
    }
}
}

inline Mesh Build(const Ground& G)
{
    Mesh M;
    Detail::Deck(M,G);
    for (int I=0;I<=Sign;++I)
    {
        const auto Begin=M.Vertices.size();
        if (I==Sign) Detail::Limit(M);
        else Detail::Cone(M,I==2 || I==5);
        const auto [X,Y]=Posts[I];
        const auto [Z,DX,DY]=G.Feet[I];
        // Подошва повторяет уклон, ось стойки остаётся отвесной.
        for (auto J=Begin;J<M.Vertices.size();++J)
        {
            auto& V=M.Vertices[J].Position;
            const double Bend=std::clamp(1.-V[2]/24.,0.,1.);
            V[2]+=float(Z-.21+Bend*(V[0]*DX+V[1]*DY));
            V[0]+=float(X); V[1]+=float(Y);
        }
    }
    return M;
}
}
