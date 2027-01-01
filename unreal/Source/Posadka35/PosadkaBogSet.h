// №93. После сдачи у башни. Пустой уголок записи БПАН в Харовске.
// Сантиметры UE. Камера смотрит вдоль +X на стол у кирпичной стены.
#pragma once
#include "PosadkaContractSet.h"

namespace PosadkaBog
{
using PosadkaStory::Handset::Mesh;
namespace Workshop
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
constexpr Finish Mortar{0x4a4035,.87f,.01f},Clay{0x78321e,.81f,.023f},
    Oil{0x163735,.52f,.016f},Floor{0x363b39,.61f,.013f},
    Petrol{0x123a42,.35f,.29f},Primer{0x0a1b20,.48f,.41f},
    BrassWear{0x83633a,.37f,.49f},Ply{0x814728,.58f,.012f},
    Hoops{0x49453b,.4f,.71f},Red{0xb71908,.49f,.08f},
    Midnight{0x101e3a,.96f,.001f},Cold{0x8fcafa,.27f,.025f},
    Tungsten{0xffcf79,.19f,.024f},Flake{0x88745a,.93f,.008f},
    PrintBlack{0x081319,.81f,.002f},Canvas{0xc7af81,.92f,.002f};


// Торцы кирпича остаются прямыми в шве. К лицу кромки сходятся,
// местами крошатся и дают узкую тень под ложком.
inline void Brick(Mesh& M,Noise& N,double X,double Y,double Z,Finish F)
{
    const auto K=Mesh::Index(M.Vertices.size());
    Stroke(M,{(65.6+X)*.5,Y,Z},65.6-X,24.12,7.79,F);
    // Заменяем переднюю грань коробки на фаску и неровное лицо.
    M.Indices.erase(M.Indices.end()-36,M.Indices.end()-30);
    for (int I=0;I<4;++I)
    {
        const double S=I<2 ? 1.:-1.,T=I==1 || I==2 ? -1.:1.;
        const double C=.22+.28*N.Next();
        auto& Edge=M.Vertices[K+I];
        const auto Axis=Unit({-1.,.57*S,.57*T});
        Edge.Normal[0]=float(Axis.X);
        Edge.Normal[1]=float(Axis.Y);
        Edge.Normal[2]=float(Axis.Z);
        M.Add({X-.18,Y+S*(12.06-C),Z+T*(3.895-C)},
            Unit({-1.,.12*(N.Next()-.5),.17*(N.Next()-.5)}),Shade(F,.81+.29*N.Next()+.067*T));
    }
    const auto Mid=Mesh::Index(M.Vertices.size());
    M.Add({X-.221,Y+N.Next()*6.-3.,Z+.8*N.Next()},{-1.,0.,0.},Shade(F,.88+.24*N.Next()));
    for (unsigned I=0;I<4;++I)
    {
        const auto A=K+I,B=K+(I+1)%4;
        M.Indices.insert(M.Indices.end(),{A,B+24,B,A,A+24,B+24,A+24,Mid,B+24});
    }
}

inline void Scuff(Mesh& M,Point P,double W,double H,Finish F)
{
    const auto K=Mesh::Index(M.Vertices.size());
    M.Add(P,{-1.,0.,0.},F);
    M.Add({P.X,P.Y+W*.34,P.Z-H*.17},{-1.,0.,0.},Shade(F,.87));
    M.Add({P.X,P.Y+W,P.Z+H*.26},{-1.,0.,0.},F);
    M.Add({P.X,P.Y+.51*W,P.Z+H},{-1.,0.,0.},Shade(F,.81));
    M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K,K+2,K+3});
}

inline void Frame(Mesh& M,Noise& N)
{
    Stroke(M,{-182.5,0.,-6.1},495.,510.,12.,Floor);
    for (int I=0;I<6;++I) for (int J=-3;J<3;++J)
    {
        const double X=-430.+I*82.5,Y=J*85.;
        Drapery(M,8,9,[=](double U,double V){return Point{X+82.5*V,Y+85.*U,0.};},
            [&](double U,double V)
            {
                auto F=Floor;
                F.Rough=float(.46+.39*N.Next());
                const double Track=std::abs(std::abs(Y+U*85.)-77.);
                return Shade(F,(.82+.24*N.Next())*(Track<15. ? .63:1.)*
                    (U==0. || U==1. || V==0. || V==1. ? .56:1.));
            });
    }
    Stroke(M,{-182.5,0.,282.},495.,510.,12.,Mortar);
    Stroke(M,{-436.,0.,138.},12.,510.,276.,Primer);
    for (int I=-14;I<=14;++I)
        Stroke(M,{-429.,I*17.5,137.},4.,15.5,273.,Shade(Petrol,.62+.38*N.Next()));
    for (double S:{-1.,1.})
    {
        for (double Z:{12.,121.,258.}) Stroke(M,{-424.,S*126.,Z},7.,242.,6.,Hoops);
        Stroke(M,{-425.,S*4.,137.},9.,7.,274.,Hoops);
        Tube(M,Trim,1.7,12,5.,{{-424.,S*19.,88.},{-410.,S*19.,88.},
            {-410.,S*19.,124.},{-424.,S*19.,124.}});
        Stroke(M,{-182.5,261.*S,42.},495.,12.,84.,Oil);
        Stroke(M,{-182.5,261.*S,248.},495.,12.,56.,Mortar);
        Stroke(M,{-182.5,251.*S,8.},495.,8.,16.,Primer);
        Stroke(M,{-182.5,253.*S,80.},495.,4.,5.,Ply);
        for (double Z:{241.,247.})
            Tube(M,Trim,1.44,8,0.,{{-430.,S*248.,Z},{63.,S*248.,Z}});
    }
    Stroke(M,{-182.5,261.,152.},495.,12.,136.,Mortar);
    Stroke(M,{-305.,-261.,152.},250.,12.,136.,Mortar);
    Stroke(M,{30.5,-261.,152.},69.,12.,136.,Mortar);
    for (double X:{-376.,-253.,-130.,-7.})
    {
        Stroke(M,{X,0.,267.},5.,510.,18.,Steel);
        Stroke(M,{X,0.,258.},16.,510.,2.,Hoops);
    }
    // Шахматная кладка с неровной расшивкой и выкрашенной нижней третью.
    Stroke(M,{71.,0.,138.},12.,510.,276.,Mortar);
    for (int J=0;J<32;++J) for (int I=-10;I<=10;++I)
    {
        const double Y=25.*I+(J%2 ? -6.25:6.25),Z=4.31+8.62*J;
        const double E=.48+.82*N.Next();
        const auto F=Shade(J<11 ? Oil:Clay,.56+.56*N.Next());
        Brick(M,N,65.-E,Y,Z,F);
        for (int K=0;K<3;++K)
        {
            const auto Chip=J<11 && N.Next()<.16 ? Flake:Shade(F,.56+N.Next());
            Scuff(M,{64.75-E-.003*K,Y-10.+17.*N.Next(),Z-3.+5.*N.Next()},
                .53+3.21*N.Next(),.14+.53*N.Next(),Chip);
        }
    }
    Stroke(M,{63.3,0.,94.},1.1,510.,2.2,Shade(Oil,1.36));
    for (double Y:{-242.,242.})
        Stroke(M,{60.,Y,138.},10.,8.,276.,Primer);
}

inline void Window(Mesh& M)
{
    // Плоскости реальных переплётов разделяют улицу на шесть фрагментов.
    // Небо и дома удалены за стену, чтобы на проезде был параллакс.
    Stroke(M,{-92.,-905.,207.},4200.,14.,1420.,Midnight);
    Stroke(M,{-92.,-610.,-9.},4200.,590.,16.,Floor);
    for (int I=-4;I<=4;++I)
    {
        const double X=-43.+361.*I,H=205.+44.*std::sin(I*2.24);
        Stroke(M,{X,-709.,H*.5},358.,224.,H,Primer);
        Stroke(M,{X,-703.,H+6.},377.,256.,13.,Steel);
        Stroke(M,{X+78.,-690.,H+34.},32.,28.,44.,Trim);
        for (int J=-1;J<=1;++J)
        {
            Stroke(M,{X+J*86.,-596.,H-51.},67.,3.,36.,(I+J)%3 ? Petrol:Tungsten);
            Stroke(M,{X+J*86.,-593.,H-51.},5.,4.,37.,Trim);
        }
    }
    for (double X:{-181.,-4.,-92.})
        Stroke(M,{X,-257.,152.},7.,13.,145.,Shade(Porcelain,.54));
    for (double Z:{85.,141.,188.,220.})
        Stroke(M,{-92.,-256.,Z},182.,12.,5.,Shade(Porcelain,.58));
    Stroke(M,{-92.,-250.,83.},194.,26.,5.,Ply);
    for (int J=0;J<12;++J)
    {
        const double X=-177.+15.4*J;
        Tube(M,Wire,1.16,8,0.,{{X,-271.,81.},{X,-271.,222.}});
    }
    for (double Z:{113.,207.}) Stroke(M,{-92.,-272.,Z},190.,3.,3.,Trim);
    Stroke(M,{-92.,-235.,39.},149.,9.,42.,Trim);
    for (int I=-9;I<=9;++I)
    {
        const double X=-92.+7.6*I;
        Shell(M,{X,-236.,11.},Axis::Top,17.,6.6,56.,2.9,Shade(Porcelain,.46),2,.58);
    }
    for (double Z:{17.,61.})
        Tube(M,Steel,3.,10,0.,{{-253.,-236.,Z},{60.,-236.,Z}});
}

inline void Pendant(Mesh& M)
{
    // Штампованный колпак, закатанная кромка, керамический патрон.
    Tube(M,Wire,.56,10,0.,{{-12.,0.,258.},{-12.,0.,222.}});
    M.Part({-12.,0.,225.},Axis::Bottom,0.,0.,12,{
        {0.,3.,-64.,Primer},{1.,4.3,-16.,Primer},{7.,4.5,0.,Petrol},
        {9.,6.9,-34.,Petrol},{10.,8.,-19.,Petrol},{16.,25.,-70.,Petrol},
        {17.,26.,0.,Hoops},{18.,25.,83.,Hoops},{17.,24.,155.,Porcelain},
        {11.,8.,115.,Porcelain},{10.,3.,90.,Porcelain}});
    Tube(M,Bakelite,3.15,18,0.,{{-12.,0.,216.},{-12.,0.,207.}});
    M.Part({-12.,0.,208.},Axis::Bottom,0.,0.,10,{
        {0.,2.,-40.,Tungsten},{3.,3.77,-23.,Tungsten},{5.,3.9,0.,Light},
        {7.8,3.16,36.,Light},{9.,1.8,68.,Tungsten},{9.38,.47,89.,Tungsten}});
    for (int I=0;I<3;++I)
        Tube(M,Steel,3.29,16,0.,{{-12.,0.,209.+I*1.61},{-12.,0.,209.81+I*1.61}});
}

inline void Table(Mesh& M,Noise& N)
{
    // Восемь досок дубовой крышки на сварной раме. Неровности и следы
    // старого лака меняют шероховатость. Опорная плоскость везде Z=90.
    Stroke(M,{7.,0.,86.6},82.,216.,6.6,Elm);
    for (int I=0;I<8;++I)
    {
        const double X=-34.+10.25*I,K=N.Next()*27.,Seed=N.Next()*6.;
        const auto Skin=M.Vertices.size();
        Drapery(M,159,16,[=](double U,double V){return Point{X+10.25*V,(U-.5)*216.,90.};},
            [&](double U,double V)
            {
                const double Y=(U-.5)*216.,D=10.*V;
                const double R=std::hypot((Y-6.*(K-13.))*.38,D-4.);
                const double Knot=std::exp(-.22*R*R);
                const double Fibre=D*2.27+Seed+.76*std::sin(.09*Y+Seed)+Knot*4.
                    +.11*std::sin(.32*Y+D)+.13*std::sin(.16*Y-D);
                const double Stain=std::exp(-.008*(X*X+(Y-57.)*(Y-57.)));
                const double Seam=V==0. || V==1. ? .63:1.;
                auto F=Shade(Ply,Seam*(.71+.13*std::sin(Fibre)+.19*std::cos(D*.44+Seed)
                    +.25*N.Next()+.29*Knot*std::cos(R*7.)-.14*Stain));
                // След от когда-то стоявшей здесь кружки и вытянутые
                // вдоль волокон царапины в старом лаке.
                const double Ring=std::hypot(X+10.25*V+22.,Y+39.)-4.33;
                const double Tea=std::exp(-2.53*Ring*Ring);
                F.Rough=float(.35+.24*N.Next()+.14*Stain+.13*Tea);
                return Shade(F,1.-.42*Tea);
            });
        for (auto J=Skin;J<M.Vertices.size();++J)
        {
            auto& P=M.Vertices[J];
            const auto W=Unit({.052*std::cos(P.Position[0]*2.3+.007*P.Position[1])+.032*(N.Next()-.5),
                .022*(N.Next()-.5),1.});
            P.Normal[0]=float(W.X);P.Normal[1]=float(W.Y);P.Normal[2]=float(W.Z);
        }
    }
    Drapery(M,173,9,[](double U,double V){return Point{-34.012,215.8*(U-.5),83.43+6.57*V};},
        [&](double U,double V)
        {
            const double Grain=std::sin(V*22.+.72*std::cos(17.*U));
            return Shade(Ply,.45+.19*N.Next()+.11*Grain);
        });
    for (double S:{-1.,1.})
    {
        const double Y=S*99.;
        Stroke(M,{7.,Y,80.},81.,8.,7.,Petrol);
        for (double X:{-26.,40.})
        {
            Stroke(M,{X,Y,39.},6.,6.,78.,Petrol);
            Stroke(M,{X,Y,2.},9.,9.,4.,Primer);
            Stroke(M,{X,Y,73.},7.,7.,6.,Primer);
            Tube(M,Steel,1.2,8,0.,{{X,Y,89.8},{X,Y,90.4}});
        }
        Stroke(M,{7.,Y,18.},70.,4.,5.,Hoops);
        Tube(M,Steel,1.32,8,0.,{{-26.,Y,48.},{9.,Y,78.}});
        Stroke(M,{7.,107.35*S,86.6},82.3,1.6,6.67,Hoops);
        for (double Z:{84.4,88.6}) Disk(M,{-34.,Y,Z},.88,.43,BrassWear,3);
    }
    Stroke(M,{41.,0.,28.},5.,196.,6.,Primer);
    Stroke(M,{-24.,0.,79.},5.,196.,6.,Primer);
    Stroke(M,{-34.,0.,83.7},.64,215.,1.3,Hoops);
    for (int I=0;I<108;++I)
    {
        const double Y=(N.Next()-.5)*186.,Z=84.6+4.88*N.Next();
        Pen{M,{-34.029-.0005*I,Y,Z}}.Line(.017+.09*N.Next(),I%3 ? Elm:Flake,
            {{-9.*N.Next(),.1},{0.,0.},{4.+8.*N.Next(),.22}});
    }
}

inline void Stool(Mesh& M,double S)
{
    const auto Begin=M.Vertices.size();
    const auto F=S<0. ? Maroon:Petrol;
    Shell(M,{0.,0.,48.},Axis::Top,40.,39.,3.,5.,Primer,4,.65);
    Shell(M,{0.,0.,51.},Axis::Top,41.,40.,5.8,5.,F,5,1.64);
    Shell(M,{0.,0.,52.3},Axis::Top,41.45,40.45,.77,5.21,Shade(F,1.63),4,.27);
    for (double Side:{-1.,1.})
    {
        Tube(M,Trim,1.59,10,4.,{{-18.,Side*18.,.3},{-13.,Side*14.,48.},
            {13.,Side*14.,48.},{18.,Side*18.,.3}});
        Tube(M,Trim,1.42,10,0.,{{-16.,Side*16.,19.},{16.,Side*16.,19.}});
        for (double X:{-18.,18.})
            Tube(M,Rubber,2.05,9,0.,{{X,Side*18.,0.},{X,Side*18.,3.3}});
        Tube(M,Trim,1.48,12,4.,{{-11.,Side*14.,47.},{-19.,Side*14.,54.},{-22.,Side*14.,78.}});
    }
    Shell(M,{-18.,0.,74.},Axis::Face,39.,17.,5.,3.,F,4,1.12);
    for (double Y:{-14.,14.}) Disk(M,{-23.,Y,74.},.97,.49,Nickel,3);
    for (int I=-13;I<=13;++I)
        Stroke(M,{-23.06,I*1.18,80.43},.1,.68,.12,Flake);
    Tube(M,Trim,1.41,10,0.,{{-16.,-16.,19.},{-16.,16.,19.}});
    Yaw(M,Begin,{S<0. ? -40.:-59.,S*51.,0.},S<0. ? -7.:21.);
}

inline void Badge(Mesh& M)
{
    Shell(M,{62.8,0.,157.},Axis::Face,124.,61.,2.,2.7,Primer,4,.69);
    Shell(M,{60.81,0.,157.},Axis::Face,121.,58.,.56,1.88,Canvas);
    Shell(M,{60.26,0.,157.},Axis::Face,118.,55.,.43,1.55,PrintBlack);
    Type(M,{59.75,-13.,161.},U"БПАН",18.,Canvas,false);
    Type(M,{59.74,38.,161.},U"35",16.,Red,false);
    Type(M,{59.75,1.,139.},U"ХАРОВСК",5.,Canvas,false);
    Noise N{931703};
    for (int J=0;J<105;++J)
    {
        const double Y=-56.+110.*N.Next(),Z=157.+(J%2 ? 1.:-1.)*(23.8+3.4*N.Next());
        Scuff(M,{59.77-.0005*J,Y,Z},.22+2.08*N.Next(),.12+.74*N.Next(),
            J%3 ? Hoops:Flake);
    }
    for (double S:{-1.,1.})
    {
        Stroke(M,{59.72,38.*S,139.},.17,29.,1.68,Red);
        for (double Z:{132.,182.}) Disk(M,{59.82,S*55.,Z},1.1,.62,Steel,3);
    }
}

// Скруглённое кольцо в плоскости стены. Используется и для накидных
// головок, и для намотки шнура, и для проточек колёсного диска.
inline void Hoop(Mesh& M,Point P,double R,double D,Finish F,int Count=24)
{
    Drapery(M,Count,7,[=](double U,double V)
    {
        const double A=-U*Pi*2.,B=V*Pi*2.,W=R+D*std::cos(B);
        return Point{P.X+D*std::sin(B),P.Y+W*std::cos(A),P.Z+W*std::sin(A)};
    },[=](double,double){return F;});
}

inline void Hooks(Mesh& M)
{
    Shell(M,{64.4,-129.,163.},Axis::Face,113.,104.,4.,1.8,Hoops);
    Plaque(M,{60.4,-129.,163.},109.,100.,1.,1.4,Primer);
    for (int I=-8;I<=8;++I) for (int J=-7;J<=7;++J)
    {
        const double Y=-129.+6.13*I,Z=163.+6.14*J;
        const auto C=Mesh::Index(M.Vertices.size());
        for (int K=0;K<8;++K)
        {
            const double A=K*Pi*.25;
            M.Add({59.34,Y+.61*std::cos(A),Z+.61*std::sin(A)},{-1.,0.,0.},Felt);
            if (K>1) M.Indices.insert(M.Indices.end(),{C,C+K-1,C+K});
        }
    }
    for (double Y:{-180.,-78.}) for (double Z:{117.,209.})
    {
        Disk(M,{59.4,Y,Z},1.25,.39,Hoops,3);
        Stroke(M,{58.96,Y,Z},.24,1.63,.24,Ink);
    }
    // Ряд комбинированных ключей на отдельных крючках.
    for (int I=0;I<6;++I)
    {
        const double Y=-171.91+I*12.26,R=2.76-.231*I,Z=199.84-R,L=38.-I*2.76;
        Tube(M,Steel,.51,7,1.,{{60.,Y,Z+R},{54.,Y,Z+R},{54.,Y,Z+R+2.}});
        const auto F=I%2 ? Nickel:Hoops;
        Hoop(M,{56.1,Y,Z},R,.91,F,22);
        Shell(M,{56.79,Y,Z-L*.5-R+.47},Axis::Face,2.1+.34*R,L,1.44,.71,F,3,.24);
        Stroke(M,{55.32,Y,Z-L*.5-R},.18,1.13,L*.64,Trim);
        const double H=Z-L-R;
        Tube(M,F,1.13,8,1.5,{{56.,Y-R,H-3.2},{56.,Y-R-.46,H-.15},
            {56.,Y,H+1.36},{56.,Y+R+.46,H-.15},{56.,Y+R,H-3.2}});
        for (double S:{-1.,1.}) Stroke(M,{56.,Y+S*R,H-3.4},1.69,1.86,3.5,F);
    }
    // Молоток, две отвёртки и стальная планка под торцевые головки.
    Shell(M,{57.,-85.,174.},Axis::Face,3.77,47.,4.21,1.6,Ply,4,.52);
    Shell(M,{58.,-85.,194.},Axis::Face,18.,7.,7.,.78,Trim,3,.41);
    Stroke(M,{54.,-93.,194.},7.21,3.,7.46,Steel);
    for (double Y:{-105.,-98.})
    {
        Tube(M,Nickel,.72,10,0.,{{55.,Y,159.},{55.,Y,182.}});
        Stroke(M,{55.,Y,158.},.57,1.84,3.74,Trim);
        M.Part({55.,Y,179.},Axis::Top,0.,0.,4,{
            {0.,1.41,-43.,Steel},{1.61,1.71,0.,Steel},{2.79,2.62,-34.,Ink},
            {9.,2.29,0.,Petrol},{15.,2.33,19.,Red},{16.,1.55,56.,Ink}});
    }
    Stroke(M,{55.,-101.5,179.},10.,15.,2.2,Steel);
    Stroke(M,{54.,-132.,124.},12.,84.,3.,Hoops);
    Stroke(M,{47.75,-132.,125.},.84,84.,4.,Steel);
    for (int J=0;J<13;++J)
    {
        const double Y=-167.+J*5.91,R=2.43-J*.094,H=9.-.32*J;
        M.Part({53.,Y,125.4},Axis::Top,0.,0.,5,{
            {0.,R-.31,-73.,Hoops},{.4,R,0.,Steel},{2.,R,0.,Steel},{2.32,R-.18,58.,Trim},
            {2.62,R,-24.,Trim},{H-.22,R,9.,Nickel},{H,R-.21,75.,Nickel}});
        Tube(M,Ink,R*.67,6,0.,{{53.,Y,125.38+H},{53.,Y,125.47+H}});
    }
}

inline void Leads(Mesh& M)
{
    for (int I=0;I<3;++I)
    {
        const double Y=66.+I*2.17,X=61.1-I*.84,Z=227.+I*3.28;
        const auto F=I==1 ? Rubber:Trim;
        Tube(M,F,.74,9,7.,{{X,-252.,Z},{X,Y,Z},{X,Y,85.},{X,Y,23.}});
        for (int J=-3;J<=0;++J) Stroke(M,{62.,J*71.+15.,Z},4.,2.12,2.11,Hoops);
    }
    for (double Z:{99.,169.,201.}) Stroke(M,{60.,68.,Z},5.,11.,2.,Hoops);
    for (double Y:{-58.,51.})
    {
        Shell(M,{63.,Y,109.},Axis::Face,18.,9.3,6.,1.87,Porcelain,3,.42);
        for (double D:{-4.,4.})
        {
            Disk(M,{57.,Y+D,109.},3.44,.23,Bakelite,4);
            Disk(M,{56.78,Y+D,109.},3.04,.31,Shade(Porcelain,.61),4);
            for (double S:{-1.,1.}) Disk(M,{56.49,Y+D+S*1.22,109.},.53,.14,Felt,2);
        }
        Disk(M,{56.51,Y+4.,109.},2.77,4.48,Bakelite,5);
        Tube(M,Wire,.52,8,5.,{{52.,Y+4.,109.},{50.,Y+4.,109.},{50.,Y+4.,36.},
            {50.,Y*.5,21.},{43.,Y*.5,28.}});
    }
    // Витки подвешенного удлинителя и свисающая вилка.
    Tube(M,Steel,1.07,8,2.,{{64.,-210.,181.},{46.,-210.,181.},{46.,-210.,187.}});
    for (int I=0;I<7;++I)
    {
        const double R=16.2+1.8*std::sin(3.42*I);
        Hoop(M,{59.-1.74*I,-210.+1.3*std::sin(1.82*I),181.-R},R,.81,I%3 ? Rubber:Wire,46);
    }
    Tube(M,Rubber,.81,9,8.,{{49.,-227.,164.},{49.,-232.,143.},{49.,-217.,112.},{49.,-219.,91.}});
    Tube(M,Primer,2.88,12,0.,{{49.,-219.,91.},{49.,-219.,81.}});
    for (double Y:{-217.8,-220.2}) Tube(M,Steel,.35,6,0.,{{49.,Y,81.},{49.,Y,78.}});
}

inline void Poster(Mesh& M)
{
    // Старая двухцветная афиша. Профиль заниженного кузова рисуется
    // прямо на бумаге вместе с дисками, отблесками и просевшей аркой.
    Stroke(M,{62.5,104.,164.},1.,60.,88.,Canvas);
    Stroke(M,{61.96,104.,164.},.15,56.,84.,Red);
    Type(M,{61.77,104.,194.},U"БПАН",8.,Canvas,false);
    Type(M,{61.77,104.,134.},U"ВОЛОГДА",4.62,Canvas,false);
    for (int J=0;J<9;++J)
        Stroke(M,{61.76,104.,143.+J*1.3},.24,53.,.52,PrintBlack);
    const auto Draw=Pen{M,{61.58,104.,158.}};
    Draw.Line(1.47,PrintBlack,{{-25.,-1.},{-23.5,6.},{-19.,7.},{-11.,12.3},
        {6.,12.3},{14.,6.3},{23.,4.6},{25.,-.6},{21.,-1.}});
    Draw.Line(6.48,PrintBlack,{{-23.,2.},{1.,2.},{24.,2.}});
    Draw.Line(1.22,PrintBlack,{{-15.4,6.1},{11.7,6.1}});
    Draw.Line(1.07,PrintBlack,{{-5.,6.},{-5.,12.}});
    for (double S:{-1.,1.})
    {
        const double Y=104.+15.*S;
        Disk(M,{61.54,Y,157.7},4.66,.09,PrintBlack,7);
        Disk(M,{61.44,Y,157.7},3.27,.09,Canvas,6);
        Disk(M,{61.33,Y,157.7},1.81,.09,PrintBlack,5);
        for (double Z:{123.,205.})
            Stroke(M,{61.74,104.+S*26.,Z},.35,4.6,11.,Shade(Canvas,.79));
    }
}

// Стальное колесо на полке. Обод и ступица разделены утопленной
// чашкой, по окружности идут вентиляционные окна и четыре крепления.
inline void Wheel(Mesh& M,double Y,double Z)
{
    const Point At{27.,Y,Z};
    M.Part(At,Axis::Face,0.,0.,12,{
        {-10.,24.4,-51.,Rubber},{-8.,28.1,-27.,Rubber},{-6.,28.45,0.,Bakelite},
        {6.,28.45,0.,Bakelite},{8.,27.91,24.,Rubber},{10.,25.7,57.,Rubber},
        {10.21,24.8,85.,Panel},{9.81,19.39,101.,Rubber},{9.29,17.92,133.,Rubber},
        {9.23,17.47,82.,Steel},{9.77,17.26,29.,Nickel},{10.19,16.74,83.,Steel},
        {9.34,15.6,144.,Steel},{4.89,15.,167.,Trim},{4.,14.,122.,Hoops},
        {4.76,12.,63.,Steel},{7.52,7.88,49.,Steel},{8.1,6.88,79.,Steel},
        {8.13,2.,90.,Hoops}});
    Hoop(M,{17.,Y,Z},21.44,.24,Trim,46);
    Hoop(M,{16.97,Y,Z},24.95,.18,Wire,46);
    for (int J=0;J<12;++J)
    {
        const double A=J*Pi/6.;
        Disk(M,{21.23,Y+11.72*std::cos(A),Z+11.72*std::sin(A)},2.07,.48,Ebony,3);
    }
    for (int J=0;J<4;++J)
    {
        const double A=(J+.5)*Pi*.5;
        const Point P{18.91,Y+4.98*std::cos(A),Z+4.98*std::sin(A)};
        Disk(M,P,1.28,.39,Trim,3);
        Disk(M,{P.X-.36,P.Y,P.Z},.91,.16,Ebony,3);
    }
    Disk(M,{18.89,Y,Z},2.84,1.17,BrassWear,4);
}

inline void Rack(Mesh& M,Noise& N)
{
    // Сварной стеллаж в правом углу. На нижних полках остались
    // два колеса и ящик с расходниками. Над ними подвешен глушитель.
    for (double X:{4.,54.}) for (double Y:{143.,237.})
    {
        Stroke(M,{X,Y,115.},4.,4.,230.,Primer);
        Stroke(M,{X,Y,2.},7.,7.,4.,Hoops);
        for (int J=0;J<16;++J)
            Stroke(M,{X-2.12,Y,16.+J*13.},.34,1.2,2.3,Ink);
    }
    for (double Z:{9.,74.,139.,181.,222.})
    {
        Stroke(M,{29.,190.,Z-2.},54.,94.,4.,Shade(Elm,1.32));
        Stroke(M,{2.,190.,Z-2.},2.1,98.,4.5,Petrol);
        for (double Y:{143.,237.}) Disk(M,{1.,Y,Z-2.},1.14,.44,Nickel,2);
    }
    for (double Z:{37.45,102.45}) Wheel(M,175.,Z);
    for (int I=0;I<8;++I)
    {
        const double Y=153.+I*10.31,H=17.+12.*N.Next();
        const auto F=I%3 ? (I%2 ? Petrol:Hoops):Red;
        M.Part({14.,Y,139.},Axis::Top,0.,0.,5,{
            {0.,4.,-72.,Trim},{.41,4.35,0.,Steel},{.7,4.16,31.,F},
            {H-5.,4.16,0.,F},{H-3.,2.86,48.,Hoops},{H-2.,2.59,12.,Wire},
            {H,2.56,43.,Wire}});
        Tube(M,Canvas,4.21,20,0.,{{14.,Y,145.},{14.,Y,150.}});
        for (int J=0;J<3;++J) Stroke(M,{9.73,Y,146.+1.03*J},.21,2.+N.Next()*2.,.49,Ink);
    }
    for (int I=0;I<3;++I)
    {
        const double Y=162.+I*28.;
        Stroke(M,{26.,Y,195.},37.,26.7,28.,Shade(Paper,.53+.23*N.Next()));
        Stroke(M,{7.43,Y,195.},.2,5.,28.2,Ink);
        Stroke(M,{26.,Y,209.06},37.,5.,.28,Ink);
        Stroke(M,{7.13,Y,198.},.51,11.,6.8,Canvas);
        Type(M,{6.81,Y,198.},I==0 ? U"10":I==1 ? U"12":U"14",3.6,Ink,false);
    }
    // Прогар на обрезе трубы, тонкий завальцованный шов и два хомута.
    Tube(M,Trim,3.3,14,7.,{{32.,143.,243.},{32.,155.,243.},{32.,160.,237.},
        {32.,171.,237.},{32.,207.,237.},{26.,227.,237.},{11.,233.,237.}});
    Tube(M,Steel,8.83,18,0.,{{32.,169.,237.},{32.,211.,237.}});
    for (double Y:{169.,211.}) Tube(M,Hoops,9.31,20,0.,{{32.,Y,237.},{32.,Y+1.,237.}});
    for (double Y:{177.,203.})
    {
        Tube(M,Trim,9.16,20,0.,{{32.,Y,237.},{32.,Y+2.1,237.}});
        Tube(M,Hoops,.63,7,0.,{{32.,Y+1.,245.},{32.,Y+1.,276.}});
    }
    Disk(M,{11.,233.,237.},3.43,1.1,Steel,4);
    Disk(M,{9.91,233.,237.},2.89,.19,Felt,4);
}

inline void Drawer(Mesh& M)
{
    // Тумба с отогнутыми кромками ящиков и белыми ярлыками.
    Shell(M,{55.,-175.,48.},Axis::Face,98.,95.,52.,3.,Petrol,3,1.);
    Stroke(M,{28.,-175.,97.},57.,103.,3.,Elm);
    for (int I=0;I<5;++I)
    {
        const double Z=14.+17.7*I,X=I==3 ? -3.:3.;
        if (I==3) Stroke(M,{0.,-175.,Z},7.,82.,14.,Ink);
        Shell(M,{X,-175.,Z},Axis::Face,89.,16.7,2.2,1.2,Shade(Petrol,.94+I*.12),3,.55);
        Stroke(M,{X-2.6,-175.,Z+6.22},1.83,88.,1.3,Steel);
        Shell(M,{X-2.2,-202.,Z},Axis::Face,19.,7.,.52,.63,Hoops,2);
        Stroke(M,{X-2.79,-202.,Z},.25,17.,5.23,Canvas);
        Type(M,{X-2.99,-202.,Z},I%2 ? U"М 8":U"М 6",2.27,Ink,false);
        Tube(M,Steel,1.21,10,2.5,{{X-2.,-187.,Z},{X-7.,-187.,Z},
            {X-7.,-163.,Z},{X-2.,-163.,Z}});
    }
    for (int I=0;I<4;++I)
    {
        const double Y=-197.+I*11.;
        Shell(M,{17.,Y,98.48},Axis::Top,9.3,17.,15.,1.11,I%3 ? Hoops:Red,3,.54);
        Tube(M,Primer,2.4,10,0.,{{12.,Y,113.3},{12.,Y,116.}});
        Stroke(M,{8.43,Y,106.},.2,8.,7.,Paper);
        Type(M,{8.25,Y,106.},U"35",3.24,Ink,false);
    }
}

inline void Edges(Mesh& M,Noise& N)
{
    // У левого края остались лоток, гайки и торцевая головка.
    Shell(M,{16.,-90.,90.},Axis::Top,19.,31.,1.71,1.8,Hoops,4,.46);
    Plaque(M,{16.,-90.,91.68},16.4,28.3,.19,1.4,Primer,3,Axis::Top);
    for (int I=0;I<3;++I) for (int J=0;J<2;++J)
    {
        const double X=7.+8.1*I+1.8*N.Next(),Y=-95.+8.1*J+1.6*N.Next();
        const double R=1.64+.79*N.Next();
        Tube(M,Steel,R,6,0.,{{X,Y,91.86},{X,Y,93.3}});
        Tube(M,Ink,R*.45,10,0.,{{X,Y,93.29},{X,Y,93.36}});
    }
    // Несколько складок сухой ветоши, рваная кромка свисает сбоку.
    for (int I=0;I<3;++I)
    {
        Drapery(M,19,21,[=](double U,double V)
        {
            const double Vary=std::sin(19.*U+2.*V)+.63*std::cos(22.*V+7.*U+I);
            const double Y=82.+U*26.+.5*I;
            return Point{6.+32.*V+.5*I,Y,91.2+.53*Vary+2.1*I+U*(1.-U)};
        },[&](double U,double V)
        {
            return Shade(I==1 ? Maroon:Sheet,.41+.3*N.Next()+.12*std::sin(21.*U+4.*V));
        });
    }
    Drapery(M,22,15,[](double U,double V)
    {
        const double X=7.+32.*U,Y=109.+.64*std::sin(21.*U+V);
        return Point{X,Y,95.6-(16.+3.*std::sin(U*8.))*V};
    },[&](double U,double V){return Shade(Sheet,.35+.13*N.Next()+.17*std::cos(U*21.+V));});
}
}

inline Mesh Room()
{
    Mesh M;
    Workshop::Noise N{931838};
    Workshop::Frame(M,N);
    Workshop::Window(M);
    Workshop::Pendant(M);
    Workshop::Table(M,N);
    Workshop::Stool(M,-1.);
    Workshop::Stool(M,1.);
    Workshop::Badge(M);
    Workshop::Hooks(M);
    Workshop::Leads(M);
    Workshop::Poster(M);
    Workshop::Rack(M,N);
    Workshop::Drawer(M);
    Workshop::Edges(M,N);
    return M;
}
}
