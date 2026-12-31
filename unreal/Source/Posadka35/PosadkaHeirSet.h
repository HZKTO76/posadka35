// №65 «Наследник». Локальная площадка у подвесного моста.
// Привязка city_65, Tests/HeirRoad.py. © участники OpenStreetMap, ODbL 1.0.
#pragma once
#include "PosadkaHeirProps.h"
#include "PosadkaEightSet.h"
#include "PosadkaCourtesyHand.h"
#include "PosadkaDuetSet.h"
#include "PosadkaBronze.h"

namespace PosadkaHeir::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStarlet::Room::Craft::Yaw;
using PosadkaStory::FirstDeck::Detail::Stroke;
using PosadkaStory::Handset::Point;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaContract::Set::Detail::Type;
constexpr Finish Iron{0x142027,.54f,.55f},Paint{0x195254,.54f,.23f},Tin{0x788997,.36f,.77f},
    Rust{0x6c361e,.74f,.36f},Pinewood{0x67472d,.81f,.012f},Tar{0x0a0e10,.33f,.07f},
    Soil{0x393121,.89f,.005f},Reed{0x77793b,.89f,.009f},DarkLeaf{0x172b22,.84f,.005f},
    Bark{0x332a25,.95f,.002f},Limewash{0xc7bfb0,.91f,.001f},Bitumen{0x141f24,.64f,.016f},
    Slate{0x46525b,.71f,.12f},Cold{0x99daff,.27f,.04f},Hot{0xffb34d,.19f,.016f},
    GlassBlue{0x072532,.24f,.09f},Teal{0x54e5bd,.31f,.06f},Ruby{0xee2d15,.22f,.005f};

// Нулевая отметка у капсулы в heir-stops.csv, см UE. От -X к +X
// настил идёт к Ленинградской. Высоты взяты с MI76 и главного каната MI71.
constexpr double Edge=-67.92,PitchX=302.25,JointX=43.60;
constexpr double Top[]={22.16,23.61,25.48,27.78,30.49,33.61,37.13,41.04,45.32,49.96,
    54.94,60.25,65.87,71.77,77.94,84.35,90.98,97.82,104.82,111.97,119.24,126.61,134.04,141.51};
constexpr double Cable[]={164.31,166.06,170.17,176.63,185.44,196.58,210.06,225.86,243.97,264.39,
    287.09,312.06,339.28,368.75,400.42,434.30,470.35,508.55,548.89,591.32,635.84,682.41,731.01,781.61,834.18};
inline Mesh Bridge()
{
    Mesh M;
    Noise G{872u};
    for (int J=0;J<24;++J)
    {
        const double X=JointX+(J-20)*PitchX,H=Top[J],H0=J ? Top[J-1]:H;
        const bool Near=J>=17;
        if (Near)
        {
            for (int I=0;I<17;++I)
            {
                const double A=X+3.+(I+.5)*296.25/17.;
                const auto F=Shade(Pinewood,.54+.48*G.Next());
                Shell(M,{A,Edge-150.,H-10.},Axis::Top,300.,16.88,10.,1.11,F,3,.73);
                for (double S:{-1.,1.})
                {
                    const double Y=Edge-150.+S*127.;
                    M.Part({A,Y,H-.09},Axis::Top,0.,0.,3,{{0.,1.31,-57.,Rust},{.37,1.07,41.,Steel},{.46,.78,71.,Tin}});
                    for (int K=0;K<2;++K)
                        Stroke(M,{A-4.7+K*7.,Y+22.98*S,H-3.-G.Next()*4.},2.+G.Next()*3.,.077,.33,Grain);
                }
            }
        }
        else Stroke(M,{X+151.,Edge-150.,H-5.},296.25,300.,10.,Pinewood);
        Stroke(M,{X,Edge-150.,H-17.},13.,307.,14.,Iron);
        for (double Side:{0.,-300.})
        {
            const double Y=Edge+Side,In=Side==0. ? -1.:1.;
            const double A=H0+114.,B=H+114.;
            Stroke(M,{X+151.,Y+In*22.,H-19.},302.25,9.,18.,Iron);
            Stroke(M,{X+151.,Y+In*22.,H-11.},302.25,17.,2.,Rust);
            const int N=Near ? 18:10;
            Tube(M,Paint,3.12,N,0.,{{X,Y,H-22.},{X,Y,A}});
            Tube(M,Tin,3.63,N,0.,{{X,Y,Cable[J]-3.5},{X+PitchX,Y,Cable[J+1]-3.5}});
            Tube(M,Paint,2.74,N,0.,{{X,Y,A},{X+PitchX,Y,B}});
            Tube(M,Paint,1.62,N,0.,{{X,Y,A-54.},{X+PitchX,Y,B-54.}});
            const double Mid=.5*(Cable[J]+Cable[J+1]);
            Tube(M,Tin,1.78,N,0.,{{X+151.,Y,H-16.},{X+151.,Y,Mid-4.}});
            if (!Near) continue;
            for (double Z:{H-8.,H+34.,A-3.,Mid-12.})
            {
                M.Part({X+151.,Y,Z},Axis::Top,0.,0.,5,
                    {{0.,2.16,-52.,Iron},{1.3,2.76,-17.,Iron},{4.,2.76,0.,Paint},{4.63,2.13,52.,Tin}});
            }
            for (double Z:{H-14.,H+12.,H+49.,A-7.})
            {
                Stroke(M,{X,Y-3.*In,Z},12.,1.18,9.,Shade(Paint,.58+.58*G.Next()));
                for (double D:{-3.5,3.5})
                    Tube(M,Steel,1.26,8,0.,{{X+D,Y-3.2*In,Z},{X+D,Y-5.*In,Z}});
            }
        }
    }
    // Дальний пилон, уходящий по дуге второй пролёт и снижение подвесок.
    for (int I=0;I<15;++I)
    {
        const double X=JointX+(-21-I)*PitchX,H=22.+.41*I*I;
        Stroke(M,{X+151.,Edge-150.,H-6.},302.,300.,12.,Bark);
        for (double Y:{Edge,Edge-300.})
        {
            const double A=163.+1.61*I*I,B=163.+1.61*(I+1)*(I+1);
            Tube(M,Iron,3.2,8,0.,{{X+PitchX,Y,A},{X,Y,B}});
            Tube(M,Iron,1.72,8,0.,{{X,Y,B},{X,Y,H}});
            Tube(M,Paint,2.6,8,0.,{{X+PitchX,Y,H+109.},{X,Y,H+109.+.82*I}});
        }
    }
    for (double Y:{Edge-305.,Edge+5.})
    {
        Stroke(M,{-10535.,Y,83.},68.,57.,901.,Iron);
        Stroke(M,{-10535.,Y,-201.},198.,192.,193.,Slate);
    }
    Stroke(M,{-10535.,Edge-150.,484.},69.,376.,47.,Iron);
    return M;
}

// Берег в точке встречи. Прямая уровня MI167 пересекает склон MI78 в
// 20,823592 м от капсулы. В пределах площадки под актёрами не меняем Z.
inline double Ground(double X,double Y)
{
    const double U=std::max(0.,(-.97601549*X+.21770108*Y-330.)/(Bank-330.));
    return WaterZ*std::pow(U,1.35);
}
inline Mesh Shore()
{
    Noise G{351u};
    Mesh M;
    Drapery(M,75,56,[](double U,double V)
    {
        const double X=-3650.+5400.*V,Y=-3660.+7680.*U;
        return Point{X,Y,Ground(X,Y)};
    },[&](double U,double V)
    {
        return Shade(Soil,.61+.25*G.Next()+.092*std::sin(75.*V+16.*U));
    });
    // Узкий проход вытоптан. Отдельные побеги с изгибом, головки травы,
    // галька и вкрапления щебня с откоса.
    for (int I=0;I<789;++I)
    {
        const double X=-1143.+1700.*G.Next(),Y=-231.+1260.*G.Next();
        if (X> -418. && X<314. && Y> -46. && Y<252.) continue;
        const double Z=Ground(X,Y);
        if (I%7==0)
        {
            const double R=1.67+8.*G.Next();
            Shell(M,{X,Y,Z-2.3},Axis::Top,2.67*R,2.12*R,R*.97,R,Shade(Slate,.38+.62*G.Next()),3,.42*R);
        }
        else for (int J=0;J<6;++J)
        {
            const double A=G.Next()*Pi*2.,H=9.+G.Next()*24.,B=4.+G.Next()*14.;
            const double C=std::cos(A),S=std::sin(A);
            const auto F=Shade(J%3 ? Reed:DarkLeaf,.51+.52*G.Next());
            Drapery(M,1,2,[&](double U,double V)
            {
                const double W=(U-.5)*(1.12-V),R=B*V*V;
                return Point{X+C*R-S*W,Y+S*R+C*W,Z-2.+H*V};
            },[&](double,double V){return Shade(F,.32+.66*V);});
        }
    }
    return M;
}

inline Mesh River()
{
    Mesh M;
    Noise G{803u};
    Drapery(M,152,96,[](double U,double V)
    {
        const double X=-11450.+10200.*V,Y=-8000.+17600.*U;
        const double H=2.61*std::sin(.016*X+.011*Y)+1.48*std::cos(.037*X-.013*Y)+.86*std::sin(.027*Y);
        return Point{X,Y,WaterZ+H};
    },[&](double U,double V)
    {
        const double S=std::sin(U*240.+V*35.);
        return Shade(GlassBlue,.73+.29*G.Next()+.22*S);
    });
    // Разорванный отражённый след солнечной дорожки и огней с берега.
    for (int I=0;I<408;++I)
    {
        const double X=-10300.+7700.*G.Next(),Y=(I%5 ? -.285:.21)*X+(G.Next()-.5)*(I%5 ? 910.:390.);
        const double D=29.+126.*G.Next();
        Tube(M,Shade(I%5 ? Hot:Cold,.46+.52*G.Next()),1.81+G.Next()*2.24,6,0.,
            {{X,Y,WaterZ+3.9},{X+G.Next()*6.,Y+D,WaterZ+3.9}});
    }
    return M;
}

inline Mesh DistanceView()
{
    Mesh M;
    Noise G{7193u};
    // Закатное небо и узкие полосы облаков над противоположным берегом.
    Drapery(M,115,46,[](double U,double V)
    {
        const double A=(.5-U)*3.88;
        return Point{-13800.*std::cos(A),13800.*std::sin(A),-620.+8530.*V};
    },[](double U,double V)
    {
        const double Glow=std::exp(-22.*std::abs(V-.091))*std::exp(-26.*(U-.427)*(U-.427));
        const double Cloud=std::sin(137.*V+4.*U+.29*std::sin(U*32.))*std::cos(74.*V+U*19.);
        const auto C=[](double K){return unsigned(std::clamp(K,0.,255.));};
        const double D=.93-.69*V+.116*Cloud;
        return Finish{(C(69.*D+181.*Glow)<<16)|(C(101.*D+67.*Glow)<<8)|C(154.*D-32.*Glow),.91f,.004f};
    });
    M.Part({-13030.,3670.,492.},Axis::Back,0.,0.,23,
        {{0.,235.,-20.,Ruby},{1.,231.,74.,Hot},{2.,202.,85.,Light}});
    Stroke(M,{-11540.,0.,-298.},1480.,18000.,561.,DarkLeaf);
    for (int I=0;I<25;++I)
    {
        const double Y=-8200.+I*661.,W=321.+231.*G.Next(),H=194.+395.*G.Next();
        Stroke(M,{-11150.,Y,H*.5-17.},450.,W,H,Shade(Slate,.32+.36*G.Next()));
        Stroke(M,{-11150.,Y,H-13.},477.,W+31.,15.,Iron);
        for (int J=-1;J<=1;++J) for (int L=0;L<int(H/207.);++L)
            Stroke(M,{-10922.,Y+114.*J,97.+L*194.},14.,71.,87.,G.Next()<.43 ? Hot:Tar);
        Stroke(M,{-11237.,Y+W*.29,H+41.},63.,62.,133.,Bitumen);
    }
    // На дальнем берегу три плана. Тёмное подлесие, группы елей в
    // просветах между домами и низкие кроны с тёплой кромкой от заката.
    // На силуэт работает и азимут ветви, и разный шаг мутовок.
    const auto Crown=[&](Point P,double R,double H,bool Fir,int Sides,int Rows)
    {
        const double Seed=G.Next()*7.,Lean=R*(G.Next()-.5)*.51;
        const double Layers=Fir ? 4.+2.*G.Next():2.+G.Next();
        const double Tone=.45+.49*G.Next();
        const auto Lobes=[&](double A,double V)
        {
            return .45*std::sin(5.*A+Seed+V*8.)+.31*std::cos(3.*A+V*12.+Seed)
                +.24*std::sin(8.*A-Seed-V*6.);
        };
        const auto First=M.Vertices.size();
        Drapery(M,Sides,Rows,[&](double U,double V)
        {
            const double A=-2.*Pi*U,L=Lobes(A,V),K=std::sin(2.*Pi*Layers*V+.64*L+Seed);
            const double Profile=Fir ? (.037+.94*(1.-V))*(.85+.21*K):
                (.51+.52*std::sin(V*Pi))*(1.-.83*std::pow(V,6.));
            const double D=R*Profile*(1.+.38*L);
            return Plus(P,{Lean*V+D*std::cos(A),D*std::sin(A),H*V});
        },[&](double U,double V)
        {
            const double L=Lobes(-U*2.*Pi,V);
            const double Catch=std::max(0.,(V-.44)*1.5+.62*L);
            return Shade(Fir ? Finish{0x10232a,.95f,.001f}:Finish{0x29372c,.92f,.001f},
                Tone*(.21+.63*V+.58*Catch));
        });
        // Листва рассеивает прямой свет. Не переносим в нормаль
        // освещения острые перегибы между соседними рядами веток.
        for (auto J=First;J<M.Vertices.size();++J)
        {
            auto* Normal=M.Vertices[J].Normal;
            const double A=-2.*Pi*((J-First)%(Sides+1))/Sides;
            const auto Axis=Unit({std::cos(A),std::sin(A),.056});
            Normal[0]=float(Axis.X);Normal[1]=float(Axis.Y);Normal[2]=float(Axis.Z);
        }
    };
    Noise Stand{1353u};
    for (int I=0;I<118;++I)
    {
        const double Y=-12300.+I*211.+154.*Stand.Next();
        const double Wave=.48+.28*std::sin(Y*.0031)+.23*std::cos(Y*.0021);
        const bool Fir=Stand.Next()<.62;
        const double H=249.+446.*Wave+318.*Stand.Next();
        const double R=(Fir ? 166.:250.)*(.68+Stand.Next()*.61);
        const Point Base{-10890.+577.*Stand.Next(),Y,-203.};
        Crown(Base,R,H,Fir,13,11);
        if (I%6) Crown(Plus(Base,{257.,109.,-33.}),R*.81,H*.43,false,9,6);
    }
    return M;
}

inline Mesh Birches()
{
    Mesh M;
    Noise G{6734u};
    for (auto Base:{Point{-373.,288.,0.},Point{-561.,660.,0.},Point{-834.,393.,0.},Point{-739.,-582.,0.}})
    {
        Base.Z=Ground(Base.X,Base.Y)-13.;
        const double D=G.Next()*19.-9.;
        for (int I=0;I<18;++I)
        {
            const double H=I*39.,R=13.-I*.5;
            const Point P=Plus(Base,{D*I*.38,4.*I,H});
            Tube(M,Shade(Limewash,.57+.41*G.Next()),R,14,0.,{P,Plus(P,{D*.38,4.,40.})});
            for (int J=0;J<4;++J)
            {
                const double Y=R*(G.Next()-.5);
                const auto A=Plus(P,{std::sqrt(R*R-Y*Y)-.27,Y,H>0. ? G.Next()*37.:17.});
                Stroke(M,A,1.86,4.+7.*G.Next(),.87+1.83*G.Next(),Bark);
            }
            if (I<6) continue;
            const double A=I*2.42,Dx=std::cos(A),Dy=std::sin(A);
            const auto B=Plus(P,{Dx*87.,Dy*74.,72.});
            const auto Q=Plus(B,{Dx*88.,Dy*104.,45.});
            Tube(M,Bark,2.64,7,31.,{P,B,Q});
            for (int J=0;J<6;++J)
            {
                const Point Leaf=Plus(Q,{G.Next()*84.-42.,G.Next()*76.-38.,G.Next()*119.-97.});
                Tube(M,Bark,.86,5,0.,{Q,Leaf});
                for (int K=0;K<6;++K)
                {
                    const auto Start=M.Vertices.size();
                    const auto F=Shade(G.Next()>.19 ? DarkLeaf:Reed,.52+.77*G.Next());
                    Drapery(M,2,3,[](double U,double V)
                    {
                        const double W=(U-.5)*16.*(.1+std::sin(Pi*V));
                        return Point{2.61*std::sin(Pi*U)+7.*V,W,-30.*V};
                    },[&](double,double V){return Shade(F,.76+.24*V);});
                    Yaw(M,Start,Plus(Leaf,{(Q.X-Leaf.X)*K/6.,(Q.Y-Leaf.Y)*K/6.,(Q.Z-Leaf.Z)*K/6.}),360.*G.Next());
                }
            }
        }
    }
    return M;
}

inline Mesh Lamp()
{
    Mesh M;
    // Литой патрон, латунный козырёк, защитная решётка и гибкий ввод.
    for (double X:{-403.,-1612.,-2821.,-4030.,-5239.})
    {
        const double Y=Edge+7.,Z=258.+(X+403.)*.023;
        Tube(M,Iron,3.89,13,37.,{{X,Y,Z-179.},{X,Y,Z+37.},{X,Y+52.,Z+37.},{X,Y+52.,Z+15.}});
        M.Part({X,Y+52.,Z+22.},Axis::Bottom,0.,0.,14,
            {{0.,4.,-61.,Iron},{3.,4.92,-23.,Rust},{5.,6.1,-24.,Iron},{11.,19.1,-61.,Paint},
            {12.,19.56,-18.,Tin},{13.4,19.2,14.,Iron},{13.41,10.3,86.,Light},
            {25.,9.48,4.,Hot},{28.,8.5,16.,Light},{30.,5.57,65.,Light},{31.,3.2,74.,Hot}});
        for (int I=0;I<7;++I)
        {
            const double A=2.*Pi*I/7.;
            Tube(M,Steel,.41,6,4.,{{X+11.*std::sin(A),Y+52.+11.*std::cos(A),Z+9.},
                {X+11.*std::sin(A),Y+52.+11.*std::cos(A),Z-11.},{X,Y+52.,Z-11.}});
        }
    }
    return M;
}

// Рома держит старый стереодиктофон из номера №24. Ось X направлена
// от дисплея к задней крышке, пальцы смыкаются под кистью.
inline Mesh Deck()
{
    auto M=PosadkaStarlet::Find::Recorder();
    using PosadkaCourtesy::Hand::Detail::Loft;
    constexpr Finish Skin{0xa35d42,.61f,.011f},Drape{0x29241d,.86f,.043f},Welt{0x493523,.67f,.008f};
    Loft(M,Skin,{{-11.,-5.8,-.28,2.8,2.69},{-9.3,-5.37,.44,2.81,3.29},
        {-6.5,-5.08,1.56,2.74,3.67},{-3.15,-4.89,2.38,2.49,4.14},
        {-.34,-4.41,2.92,2.34,3.86},{1.17,-4.16,2.93,2.07,3.66},{2.45,-3.53,3.,1.26,3.1}},.018,42);
    for (int J=0;J<4;++J)
    {
        const auto Begin=M.Vertices.size();
        const double R=J==0 ? .79:.909,H=(J-.5)*1.9+1.95,L=J==0 ? 1.26:J==2 ? 2.91:2.35;
        Loft(M,Skin,{{-4.23,-1.68,H,1.06,R},{-3.16,-1.92,H,1.11,R+.1},
            {-2.09,-2.13,H,1.,R},{-1.22,-2.11,H,1.01,R},{.25,-2.06,H,1.01,R-.08},
            {L-.67,-1.97,H,.87,.85*R},{L-.24,-1.89,H,.67,.64*R},{L,-1.89,H,.27,.36*R}},.01,28);
        Yaw(M,Begin,{},90.);
    }
    Loft(M,Drape,{{-58.,-15.,-11.,7.2,6.7},{-36.,-9.,-8.,6.92,6.69},
        {-27.,-7.5,-5.41,6.39,6.51},{-23.,-7.17,-3.12,6.71,6.93},
        {-20.,-7.,-2.76,6.13,6.19},{-16.,-6.66,-2.,6.95,6.71},
        {-14.,-6.12,-1.,5.16,5.65},{-12.,-5.81,-.72,5.8,5.31},
        {-10.51,-5.54,.05,4.68,4.67},{-8.75,-5.54,.38,4.36,4.62}},.047,48);
    for (double A:{-10.6,-9.4}) Loft(M,Welt,{{A,-5.54,.16,4.76,4.73},{A+.18,-5.54,.16,4.73,4.74}},.024,48);
    // Прозрачная насечка и характерные пики вдоха и смеха.
    Plaque(M,{-.971,0.,7.21},3.11,.69,.026,.087,GlassBlue,5);
    for (int I=0;I<39;++I)
    {
        const double H=(I<7 ? .23:I<10 ? .071:I<23 ? .43:.101)*(.61+.38*std::cos(I*1.78));
        Stroke(M,{-1.,(I-19)*.075,7.21},.014,.041,.083+H,I<7 ? Cold:Teal);
    }
    for (int I=0;I<14;++I)
        Stroke(M,{-1.,(I-6.5)*.206,6.958},.011,.018,.064,I%3 ? Tin:Hot);
    return M;
}

inline Mesh Finger()
{
    Mesh M;
    constexpr Finish Skin{0xab6145,.63f,.006f},Nail{0xb98165,.37f,.008f};
    const auto Surface=[](double U,double V)
    {
        const double A=2.*Pi*U,R=1.24-.349*V+.087*std::exp(-630.*(V-.55)*(V-.55));
        const double K=R*std::sqrt(1.-.995*std::pow(V,13.));
        return Point{-1.9-4.2*std::pow(std::max(0.,1.-V),2.41)+K*std::cos(A),-5.4+5.13*V,3.97+K*std::sin(A)-.71*(1.-V)};
    };
    Drapery(M,44,48,Surface,[&](double,double V)
    {
        return Shade(Skin,.84+.16*V-.27*std::exp(-3200.*(V-.58)*(V-.58)));
    });
    Drapery(M,18,16,[&](double U,double V)
    {
        const double T=2.*U-1.;
        auto P=Surface(.5+.13*T,.684+.265*V+.043*T*T*(1.-2.*V));
        P.X-=.021+.052*std::sin(V*Pi)*(1.-T*T);
        return P;
    },[&](double,double V){return Shade(Nail,V>.89 ? 1.42:V<.21 ? 1.13:1.);});
    return M;
}

inline Mesh PhoneFace()
{
    Mesh M;
    Type(M,{-.423,0.,.86},U"АНТОН",1.02,Cold,false);
    Type(M,{-.425,0.,-.74},U"БОКС",.62,Hot,false);
    for (int I=0;I<4;++I)
        Stroke(M,{-.421,3.41+I*.26,2.16+.071*I},.013,.143,.21+.14*I,Teal);
    Plaque(M,{-.413,0.,-2.1},2.17,.94,.016,.461,Ruby,6);
    Pen{M,{-.436,0.,-2.1}}.Line(.136,Light,{{-.54,-.12},{-.43,.14},{0.,.22},{.43,.14},{.54,-.12}});
    return M;
}
}

inline Mesh Piece(const Take&,int Item)
{
    using namespace Detail;
    Mesh M;
    switch (Item)
    {
    case Land:return Shore();
    case Walkway:return Bridge();
    case Current:return River();
    case Horizon:return DistanceView();
    case Trees:return Birches();
    case Post:return Lamp();
    case Recorder:return Deck();
    case Thumb:return Finger();
    case Phone:return PosadkaStory::Handset::Build();
    case Incoming:return PhoneFace();
    case Cursor:
        Detail::Stroke(M,{-1.029,0.,7.21},.026,.048,.621,Light);
        Detail::Stroke(M,{-1.026,0.,7.52},.031,.097,.061,Hot);
        break;
    case Rewind:case SoundOnly:case Keep:case Match:
        Plaque(M,{-.973,0.,8.11},3.06,1.04,.051,.137,GlassBlue,6);
        if (Item==Rewind)
        {
            for (double Y:{-.35,.35})
                Pen{M,{-1.029,Y,8.11}}.Line(.107,Hot,{{.21,.29},{-.21,0.},{.21,-.29}});
        }
        else Type(M,{-1.028,0.,8.11},Item==Keep ? U"СЕБЕ":Item==SoundOnly ? U"ЗВУК":U"КОПИЯ",.48,Teal,false);
        break;
    }
    return M;
}
}
