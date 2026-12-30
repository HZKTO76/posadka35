// №18. Каталка приёмного покоя. См UE, изголовье со стороны −Y.
// Общая сетка статической секции и внешнего экспорта P35M.
#pragma once
#include "PosadkaFirstDeck.h"

namespace PosadkaBeat
{
namespace Trolley
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
using PosadkaStory::Handset::Point;

constexpr Finish Powder{0x647679,.44f,.16f},Enamel{0xb3c1b8,.31f,.05f},
    Nylon{0x142933,.51f,.03f},Teal{0x073c41,.41f,.045f},
    Brake{0x990e05,.46f,.01f},Tread{0x1b1e20,.71f,.015f},
    Canvas{0x17454f,.55f,.015f},Linen{0xa6aba2,.91f,0.f},
    Blanket{0x111b34,.95f,0.f},Binding{0x6c83a4,.79f,.01f};

inline void Caster(Mesh& M,double X,double Y)
{
    const double S=Y>0. ? 1.:-1.,Axle=Y+3.5*S;
    M.Part({X,Axle,7.5},Axis::Back,0.,0.,9,{
        {-1.48,2.4,-90.,Steel},{-1.07,3.1,-61.,Nylon},{-1.14,5.37,-87.,Powder},
        {-1.48,5.83,-60.,Tread},{-1.63,6.54,-82.,Tread},{-1.41,7.24,-46.,Tread},
        {-.87,7.5,0.,Tread},{.87,7.5,0.,Tread},{1.41,7.24,46.,Tread},
        {1.63,6.54,82.,Tread},{1.48,5.83,60.,Tread},{1.14,5.37,87.,Powder},
        {1.07,3.1,61.,Nylon},{1.48,2.4,90.,Steel}});
    for (double Side:{-1.,1.})
    {
        const double D=X+Side*2.65;
        Tube(M,Steel,.83,9,1.3,{{D,Axle,7.5},{D,Y,14.7},{D,Y,17.6}});
        const Axis Dir=Side>0. ? Axis::Back:Axis::Face;
        Shell(M,{X+Side*1.85,Axle,7.5},Dir,4.4,4.4,1.48,2.2,Trim,4,.19);
        Shell(M,{X+Side*3.21,Axle,7.5},Dir,2.52,2.52,.86,1.26,Nickel,2,.12);
    }
    Shell(M,{X,Y,16.34},Axis::Top,7.45,7.45,4.6,3.725,Steel,6,.53);
    Shell(M,{X,Y,18.56},Axis::Top,7.8,7.8,.78,3.9,Nylon,6,.21);
    // Фиксатор поворота, лапка тормоза с рифлением за колесом.
    Tube(M,Trim,.75,8,1.2,{{X,Y,17.42},{X,Axle+6.*S,16.21},{X,Axle+8.4*S,13.65}});
    Shell(M,{X,Axle+9.7*S,12.7},Axis::Top,6.2,4.9,1.45,.7,Y>0. ? Brake:Teal,3,.26);
    for (int J=-2;J<=2;++J) Stroke(M,{X+J*.77,Axle+9.7*S,14.16},.23,3.6,.18,Tread);
}

inline void Scissor(Mesh& M,double X,double Side)
{
    // Нижний шарнир на подрамнике. Верхняя пара роликов в направляющей.
    const auto K=M.Vertices.size();
    constexpr double H=40.,W=119.;
    const double L=std::hypot(H,W),C=W/L,S=H*Side/L;
    Shell(M,{X,0.,45.5},Axis::Top,L+5.,4.4,6.,1.16,Powder,3,.54);
    for (auto I=K;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        for (auto P:{V.Position,V.Normal})
        {
            const double Offset=P==V.Position ? 48.5:0.,U=P[1],Z=P[2]-Offset;
            P[1]=float(C*U-S*Z); P[2]=float(Offset+S*U+C*Z);
        }
    }
    for (double F:{-1.,1.})
    {
        const Point At{X-3.22,59.5*F,48.5+20.*Side*F};
        Shell(M,At,Axis::Back,6.53,6.53,6.44,3.265,Trim,5,.25);
        Shell(M,Minus(At,{.4,0.,0.}),Axis::Back,3.9,3.9,7.24,1.95,Nickel,2,.24);
    }
}

inline void Guide(Mesh& M,double D)
{
    const Axis Dir=D>0. ? Axis::Back:Axis::Face;
    // Крепление шарнира к лонжерону и направляющая каретки.
    for (double H:{28.5,68.5})
    {
        for (double Y:{49.,71.})
            Shell(M,{D*29.55,Y,H},Dir,3.9,5.6,3.13,1.03,Powder,3,.17);
        Shell(M,{D*32.5,60.,H},Dir,31.,7.7,1.6,3.5,Steel,5,.35);
        Shell(M,{D*34.,60.,H},Dir,26.,4.9,.29,2.4,Nylon,4,.12);
        Shell(M,{D*34.1,59.5,H},Dir,4.48,4.48,1.37,2.24,Nickel,5,.24);
        Shell(M,{D*35.36,59.5,H},Dir,2.5,2.5,.84,1.25,Trim,2,.12);
        for (double Y:{49.,71.})
            Shell(M,{D*34.17,Y,H},Dir,1.56,1.56,.37,.78,Steel,2,.13);
        Shell(M,{D*29.92,-59.5,H},Dir,6.25,6.25,4.04,3.125,Nylon,5,.26);
        Shell(M,{D*33.82,-59.5,H},Dir,3.5,3.5,.99,1.75,Nickel,2,.23);
    }
}

inline void Frame(Mesh& M)
{
    for (double D:{-1.,1.})
    {
        for (double Side:{-1.,1.}) Caster(M,30.*Side,76.*D);
        Shell(M,{0.,76.*D,20.75},Axis::Top,9.,70.,6.,3.82,Powder,5,.89);
        Shell(M,{D*27.,0.,22.4},Axis::Top,157.,6.1,5.9,2.11,Powder,4,.62);
        Shell(M,{D*27.,0.,66.6},Axis::Top,184.,9.3,5.8,2.03,Trim,4,.74);
        for (double S:{-1.,1.}) Scissor(M,D*(26.+3.82*S),S);
        Shell(M,{D*32.8,0.,48.5},D>0. ? Axis::Back:Axis::Face,7.8,7.8,1.63,3.9,Nylon,6,.32);
        Shell(M,{D*34.25,0.,48.5},D>0. ? Axis::Back:Axis::Face,4.,4.,.88,2.,Nickel,2,.21);
        Guide(M,D);
        Tube(M,Steel,2.4,12,0.,{{-31.,D*59.5,28.5},{31.,D*59.5,28.5}});
    }
    Tube(M,Nickel,2.76,16,0.,{{-33.,0.,48.5},{33.,0.,48.5}});
    // Цилиндр подъёма и шток. Ножная педаль с тёмной накладкой.
    Tube(M,Teal,4.25,18,0.,{{0.,-59.5,28.5},{0.,-20.,41.778}});
    Tube(M,Nickel,2.14,16,0.,{{0.,-20.3,41.676},{0.,0.,48.5}});
    Tube(M,Trim,4.57,18,0.,{{0.,-24.,40.43},{0.,-20.,41.778}});
    Tube(M,Trim,4.57,18,0.,{{0.,-54.,30.35},{0.,-50.,31.69}});
    // Гибкая магистраль обходит подвижные ножницы с внутренней стороны.
    Tube(M,Tread,.62,9,3.8,{{0.,-52.,31.},{9.,-52.,33.},{10.,-39.,30.},
        {11.,-32.,35.},{9.,-23.,40.},{0.,-23.,40.8}});
    Tube(M,Steel,1.29,10,2.21,{{0.,-54.,28.5},{22.,-54.,20.},{40.,-47.,15.}});
    Shell(M,{39.,-47.,14.4},Axis::Top,17.,9.,2.4,1.4,Nylon,3,.44);
    for (int I=-4;I<=4;++I) Stroke(M,{39.,-47.+I*1.6,16.81},7.6,.34,.42,Tread);
}

inline void Rails(Mesh& M)
{
    Shell(M,{0.,0.,70.1},Axis::Top,207.,78.,4.2,6.7,Enamel,6,.93);
    Shell(M,{0.,0.,71.45},Axis::Top,207.8,78.8,1.59,7.,Teal,6,.57);
    for (double D:{-1.,1.})
    {
        const double X=41.*D;
        Tube(M,Nickel,1.45,14,6.5,{{X,-67.,71.},{X,-67.,105.},{X,63.,105.},{X,63.,71.}});
        for (double Y:{-67.,63.})
        {
            Shell(M,{37.46*D,Y,70.44},D>0. ? Axis::Back:Axis::Face,8.34,9.64,6.56,2.51,Nylon,4,.56);
            Shell(M,{43.89*D,Y,70.44},D>0. ? Axis::Back:Axis::Face,4.,4.,1.1,2.,Steel,5,.23);
        }
        for (double Y:{-34.,-2.,30.})
            Tube(M,Powder,.94,10,0.,{{X,Y,75.9},{X,Y,104.65}});
        Tube(M,Steel,1.04,11,0.,{{X,-67.,76.},{X,63.,76.}});
        Tube(M,Nickel,1.01,11,0.,{{X,-67.,90.},{X,63.,90.}});
        for (double Y:{-56.,51.})
        {
            Tube(M,Nylon,1.68,14,0.,{{X,Y-1.,105.},{X,Y+1.,105.}});
            Tube(M,Teal,.84,10,2.3,{{X,Y-4.,75.},{X,Y-4.,80.8},{X,Y+4.,80.8},{X,Y+4.,75.}});
        }
        Tube(M,Teal,1.82,16,0.,{{X,-53.,105.},{X,48.,105.}});
        for (double End:{-1.,1.})
        {
            Shell(M,{X,End*102.,68.2},Axis::Top,11.9,11.9,6.9,5.95,Tread,8,.97);
            Shell(M,{X,End*102.,70.78},Axis::Top,12.,12.,1.34,6.,Nylon,8,.23);
            Shell(M,{X,End*102.,74.9},Axis::Top,5.1,5.1,.77,2.55,Nickel,5,.21);
            Shell(M,{X,End*102.,75.48},Axis::Top,2.45,2.45,.59,1.225,Trim,2,.15);
            Tube(M,Steel,1.96,10,0.,{{X,End*102.,71.},{D*31.,End*98.,71.}});
        }
        Tube(M,Nickel,1.81,14,6.,{{-32.,D*101.,72.},{-32.,D*109.,97.},{32.,D*109.,97.},{32.,D*101.,72.}});
        Tube(M,Nylon,2.37,16,0.,{{-20.,D*109.,97.},{20.,D*109.,97.}});
    }
}

// Ткань с отдельной окантовкой и мягким рельефом. Обратная сторона
// закрыта, чтобы скруглённый край был виден и с уровня порога машины.
inline void Fabric(Mesh& M,Point Centre,double W,double H,double Rise,bool Pillow)
{
    constexpr int NX=30,NY=24;
    const auto At=[&](double U,double V)
    {
        const double A=std::pow(U,6),B=std::pow(V,6);
        const double X=W*U*(1.-B*.066),Y=H*V*(1.-A*.103);
        const double F=std::sin(19.*V+1.5*U)+.52*std::cos(U*28.-V*5.);
        const double Edge=(1.-A)*(1.-B);
        const double Fold=std::cos(16.*U+2.*V+.54*F);
        const double Loft=Pillow ? .18+.75*(1.-U*U*U*U)*(1.-V*V*V*V):.68+.18*Edge;
        const double Z=Rise*Loft+.18*F+.41*Fold*(.44+.52*B);
        return Plus(Centre,{X+Y*.031,Y-X*.031,Z});
    };
    constexpr auto Step=NX+1;
    const auto Origin=Mesh::Index(M.Vertices.size());
    const auto IndexOf=[&](int I,int J){return Origin+J*Step+I;};
    for (int J=0;J<=NY;++J) for (int I=0;I<=NX;++I)
    {
        const double U=I*2./NX-1.,V=J*2./NY-1.;
        const auto DX=Minus(At(U+.001,V),At(U-.001,V));
        const auto DY=Minus(At(U,V+.001),At(U,V-.001));
        const bool Border=I==0 || J==0 || I==NX || J==NY;
        M.Add(At(U,V),Unit(Cross(DX,DY)),Pillow ? Linen:Border ? Binding:Blanket);
        const auto K=IndexOf(I,J);
        if (I && J) M.Indices.insert(M.Indices.end(),{K-Step-1,K-1,K,K-Step-1,K,K-Step});
    }
    std::vector<Mesh::Index> Loop;
    for (int I=0;I<NX;++I) Loop.push_back(IndexOf(I,0));
    for (int J=0;J<NY;++J) Loop.push_back(IndexOf(NX,J));
    for (int I=NX;I>0;--I) Loop.push_back(IndexOf(I,NY));
    for (int J=NY;J>0;--J) Loop.push_back(IndexOf(0,J));
    const auto Base=Mesh::Index(M.Vertices.size());
    M.Add(Centre,{0.,0.,-1.},Pillow ? Linen:Binding);
    const auto Get=[&](std::size_t I)
    {
        const auto [X,Y,Z]=M.Vertices[Loop[I%Loop.size()]].Position;
        return Point{X,Y,Z};
    };
    for (std::size_t I=0;I<=Loop.size();++I)
    {
        const auto P=Get(I);
        const auto Out=Unit(Cross(Minus(Get(I+1),Get(I+Loop.size()-1)),{0.,0.,1.}));
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(P,Unit(Plus(Out,{0.,0.,.8})),Pillow ? Linen:Blanket);
        M.Add(Plus({P.X,P.Y,(P.Z+Centre.Z)*.5},Scale(Out,.42)),Out,Pillow ? Enamel:Binding);
        M.Add({P.X,P.Y,Centre.Z},Out,Pillow ? Linen:Blanket);
        M.Add({P.X,P.Y,Centre.Z},{0.,0.,-1.},Pillow ? Linen:Blanket);
        if (I) M.Indices.insert(M.Indices.end(),{K-4,K,K-3,K,K+1,K-3,K-3,K+1,K-2,K+1,K+2,K-2,Base,K-1,K+3});
    }
}
}

inline PosadkaStory::Handset::Mesh Gurney(bool Cover=true)
{
    using namespace Trolley;
    Mesh M;
    Frame(M);
    Rails(M);
    Shell(M,{0.,0.,74.15},Axis::Top,198.,73.,8.85,6.8,Canvas,7,2.3);
    Shell(M,{0.,0.,78.13},Axis::Top,198.7,73.7,.81,7.1,Nylon,7,.32);
    if (!Cover)
    {
        Fabric(M,{0.,-79.,82.95},28.5,16.5,15.7,true);
        return M;
    }
    Fabric(M,{1.,-73.,82.95},31.,19.,12.3,true);
    Fabric(M,{-1.,64.,82.98},31.7,24.,3.87,false);
    Fabric(M,{-.55,63.,85.46},30.8,23.65,3.47,false);
    return M;
}
}
