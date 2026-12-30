// №37. Круглосуточное окно у вокзала Харовска. Статичные декорации,
// сантиметры UE. Ось +X смотрит от столика к кухне, +Y к Касперу.
#pragma once
#include "PosadkaDawnParcel.h"

namespace PosadkaWarm::Set
{
using PosadkaStory::Handset::Mesh;

namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaDawn::Parcel::Bench::Print;
constexpr Finish Lake{0x073234,.53f,.045f},Rail{0x0c5256,.42f,.052f},
    Cream{0xc9b98f,.61f,.012f},Buff{0x8d744f,.72f,.024f},Faded{0x806246,.78f,.01f},
    Garnet{0x690e07,.48f,.026f},Enamel{0x8a1410,.33f,.03f},Sodium{0xff9c36,.17f,.01f},
    Frost{0xe6fcff,.22f,.055f},Oxide{0x56291a,.73f,.21f},Tarnish{0x6b5536,.41f,.73f},
    Shadow{0x071312,.74f,.018f},Iron{0x1c2325,.39f,.52f},Alloy{0x596469,.26f,.86f},
    Cobalt{0x091b36,.46f,.02f},Smoke{0x10191e,.21f,.13f},Toast{0x9f5423,.81f,.01f},Crumb{0xd7a55e,.77f,0.f},
    Salt{0xd4d1c4,.93f,0.f},Juice{0x612308,.39f,0.f},BlackTea{0x2e0d02,.108f,.01f};

inline Finish Tone(Finish F,double K)
{
    const auto Part=[&](int N)
    {
        return unsigned(std::clamp(((F.RGB>>N)&255u)*K,0.,255.))<<N;
    };
    return {Part(16)|Part(8)|Part(0),F.Rough,F.Metal};
}

inline void Quad(Mesh& M,Point A,Point B,Point C,Point D,Finish F,bool Double=false)
{
    auto K=Mesh::Index(M.Vertices.size());
    const auto N=Unit(Cross(Minus(C,A),Minus(D,B)));
    for (auto P:{A,B,C,D}) M.Add(P,N,F);
    M.Indices.insert(M.Indices.end(),{K,K+2,K+1,K,K+3,K+2});
    if (Double)
    {
        K+=4;
        for (auto P:{A,B,C,D}) M.Add(P,Scale(N,-1.),F);
        M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K,K+2,K+3});
    }
}

inline void ShopName(Mesh& M,Point At,double H,Finish F)
{
    Print(M,{At.X,At.Y+.4795*H,At.Z},U"АУРМА",H,F,false);
    const Pen P{M,{At.X,At.Y-2.398*H,At.Z}};
    P.Line(.136*H,F,{{-.33*H,.562*H},{-.33*H,-.49*H},{.33*H,-.49*H},{.33*H,.562*H}});
    P.Line(.136*H,F,{{0.,.562*H},{0.,-.49*H}});
}

inline void Bolt(Mesh& M,Point P,double R)
{
    M.Part(P,Axis::Face,0.,0.,3,{{0.,R,-18.,Trim},{.27*R,.92*R,36.,Steel},{.41*R,.61*R,74.,Nickel}});
    Stroke(M,{P.X-.39*R,P.Y,P.Z},.09*R,1.11*R,.19*R,Wire);
    Stroke(M,{P.X-.391*R,P.Y,P.Z},.094*R,.19*R,1.11*R,Wire);
}

inline void Ground(Mesh& M)
{
    // Осадки под навесом высыхают от тёплого окна. Колея темнее,
    // вода блестит в двух понижениях у края стоянки. Сетка ровно Z=0.
    Noise G{78219u};
    constexpr int NX=56,NY=70;
    const auto First=Mesh::Index(M.Vertices.size());
    for (int I=0;I<=NX;++I) for (int J=0;J<=NY;++J)
    {
        const double X=-640.+I*860./NX+(I && I<NX ? (G.Next()-.5)*7.:0.);
        const double Y=-490.+J*14.+(J && J<NY ? (G.Next()-.5)*7.:0.);
        const double Rut=std::abs(X+313.+61.*std::sin(.005*Y));
        const double A=std::exp(-.00091*Rut*Rut),Slow=std::sin(.019*X-.031*Y)*std::cos(.017*Y);
        const double B=std::clamp(.41+.41*Slow+.33*G.Next()-std::max(0.,.005*(X-10.)),0.,1.);
        const double Wet=std::clamp(.49*A+.81*B,0.,1.);
        const auto Base=Finish{0x13161a,float(.89-.64*Wet),.017f};
        const double U=G.Next()-.5,V=G.Next()-.5;
        M.Add({X,Y,0.},Unit({.075*U,.071*V,1.}),Tone(Base,(1.-.55*Wet)*(.98+.43*U+.29*V)));
        if (!I || !J) continue;
        const auto K=First+I*(NY+1)+J,L=K-NY-1;
        M.Indices.insert(M.Indices.end(),{L-1,K,K-1,L-1,L,K});
    }
    // Холодный свет платформы и защитные столбики по краям прохода.
    for (double S:{-1.,1.}) for (int J=0;J<4;++J)
    {
        const double X=133.-182.*J,Y=S*442.;
        M.Part({X,Y,0.},Axis::Top,0.,0.,5,{
            {0.,7.6,-73.,Iron},{3.,7.26,36.,Iron},{4.,4.13,75.,Iron},{54.,4.13,0.,Lake},
            {63.,4.13,0.,Cream},{73.,4.13,0.,Lake},{74.,4.39,10.,Trim},{75.,3.12,62.,Trim}});
        if (J) Tube(M,Alloy,2.1,10,0.,{{X,Y,55.},{X+182.,Y,55.}});
    }
    M.Part({-125.,-401.,0.},Axis::Top,0.,0.,7,{
        {0.,17.,-72.,Iron},{5.,16.,26.,Iron},{8.,8.6,62.,Trim},{56.,8.6,0.,Iron},
        {59.,6.,60.,Trim},{131.,5.,0.,Lake},{136.,5.,0.,Cream},{295.,3.68,0.,Lake}});
    Tube(M,Lake,3.53,14,22.,{{-125.,-401.,294.},{-125.,-401.,324.},{-125.,-359.,324.},{-125.,-359.,309.}});
    Shell(M,{-125.,-357.,316.},Axis::Bottom,49.,26.,6.2,7.,Trim,5,1.82);
    Shell(M,{-125.,-357.,310.},Axis::Bottom,42.,19.,3.,6.,Frost,6,1.83);
    for (int J=-3;J<=3;++J)
        Tube(M,Wire,.44,6,0.,{{-135.,-357.+6.*J,306.8},{-115.,-357.+6.*J,306.8}});
    Shell(M,{-130.,-401.,187.},Axis::Face,114.,30.,3.,2.,Cream,3,.85);
    Plaque(M,{-133.,-401.,187.},111.,27.,.49,1.6,Cobalt);
    Print(M,{-133.58,-401.,187.},U"ХАРОВСК",13.71,Salt,false);
}

// Три доски в завальцованном канте. Весь рабочий верх совпадает с Z=103,
// древесные волокна и рваные пятна старого лака окрашены в самой сетке.
inline void Counter(Mesh& M)
{
    Noise G{0x735u};
    Shell(M,{0.,0.,97.9},Axis::Top,156.,46.,4.92,2.4,Iron,5,.69);
    for (int J=0;J<3;++J)
    {
        constexpr int Across=38,Along=55;
        const double Centre=-14.72+14.72*J;
        const auto Start=Mesh::Index(M.Vertices.size());
        for (int I=0;I<=Across;++I) for (int K=0;K<=Along;++K)
        {
            const double X=Centre+(I-.5*Across)*14.72/Across;
            const double Y=(K-.5*Along)*154./Along;
            const double Dist=std::hypot(X-6.,.29*(Y+42.));
            const double Flow=X+.094*std::sin(.071*Y+J)+.39*std::exp(-.13*Dist*Dist);
            const double Fibre=.079*std::sin(Flow*5.6)+.049*std::cos(Flow*8.27-.052*Y);
            const double GrainLine=.18*std::cos(1.4*X-.017*Y)*std::sin(.9*Flow+.01*Y);
            const double Rim=I==0 || I==Across ? .42:K==0 || K==Along ? .69:1.;
            const double Wear=std::clamp(.58+.55*std::sin(.17*Y-.04*X)-.63*std::cos(.216*X),0.,1.);
            const double Knot=1.-.65*std::exp(-Dist*Dist*1.2);
            const Finish Oak{J==1 ? 0x86441bu:0x733915u,float(.44+.33*Wear),.015f};
            const double K1=(.87+Fibre+GrainLine+.12*Wear+.09*G.Next())*Knot*Rim;
            M.Add({X,Y,103.},Unit({.035*Fibre,.019*GrainLine,1.}),Tone(Oak,K1));
            if (!I || !K) continue;
            const auto A=Start+I*(Along+1)+K,B=A-Along-1;
            M.Indices.insert(M.Indices.end(),{B-1,A,A-1,B-1,B,A});
        }
    }
    for (double S:{-1.,1.})
    {
        Stroke(M,{S*22.51,0.,102.65},.91,152.,.7,Alloy);
        Stroke(M,{0.,S*77.48,102.65},44.,1.,.7,Alloy);
        const double Y=S*59.;
        for (double D:{-1.,1.})
        {
            const double X=D*15.;
            Shell(M,{X,Y,2.7},Axis::Top,4.41,4.41,93.17,.59,Lake,2,.23);
            Shell(M,{X,Y,0.},Axis::Top,5.41,5.41,4.19,.69,Rubber,2,.31);
            Tube(M,Iron,1.53,10,0.,{{X,Y,66.},{X,S*33.,95.3}});
            Stroke(M,{X,Y,96.89},5.,18.,2.4,Iron);
        }
        Stroke(M,{0.,Y,21.},30.,3.5,3.5,Lake);
        Stroke(M,{0.,Y,95.18},38.,4.87,3.7,Lake);
        Stroke(M,{S*21.,0.,95.58},2.41,151.,5.1,Lake);
        for (double X:{73.,59.,24.}) Bolt(M,{-22.1,X*S,95.7},.87);
    }
    Tube(M,Alloy,1.73,12,0.,{{-15.,-59.,21.},{-15.,59.,21.}});
    Stroke(M,{15.,0.,34.},3.5,118.,3.5,Lake);
    // Потёртый номер и наклейка с показа на переднем торце.
    Shell(M,{-22.,-16.,94.91},Axis::Face,28.,8.,.8,.46,Iron,3,.24);
    Print(M,{-22.88,-16.,94.91},U"БПАН 35",3.53,Cream,false);
    Pen{M,{-23.01,-16.,92.11}}.Line(.48,Enamel,{{-12.84,0.},{12.84,0.}});
    for (int I=0;I<103;++I)
    {
        const double U=G.Next()*142.-71.,Z=G.Next()*1.65+100.42;
        const double W=.13+1.24*G.Next();
        Pen{M,{-23.018,U,Z}}.Line(.04+.106*G.Next(),I%3 ? Trim:Oxide,{{0.,0.},{W,.08}});
    }
}

// В подстаканнике вокзальный чай, у самого бортика срез лимона.
// Ручка обращена от рабочего поля, ложка прислонена к кромке.
inline void Tea(Mesh& M)
{
    const auto Begin=M.Vertices.size();
    M.Part({},Axis::Top,0.,0.,12,{{0.,4.37,-90.,Tarnish},{.16,4.46,17.,Gilt},{.39,4.4,47.,Tarnish},
        {.82,3.77,41.,Alloy},{1.11,3.96,6.,Nickel},{1.47,3.95,13.,Alloy},
        {1.57,3.66,73.,Trim},{5.6,3.76,-6.,Steel},{5.69,3.94,-39.,Nickel},
        {6.01,3.96,11.,Nickel},{6.14,3.69,72.,Tarnish},{6.07,3.45,106.,Wire}});
    for (int I=0;I<24;++I)
    {
        const double A=2.*Pi*I/24.;
        Tube(M,I%2 ? Alloy:Nickel,.117,6,0.,{{3.65*std::cos(A),3.65*std::sin(A),1.48},
            {3.83*std::cos(A+.21),3.83*std::sin(A+.21),5.67}});
    }
    Plaque(M,{-3.59,0.,3.71},4.12,3.45,.52,1.13,Tarnish,5);
    Pen{M,{-4.14,0.,3.71}}.Star(1.48,Gilt);
    Tube(M,Nickel,.351,10,1.21,{{0.,-3.65,1.09},{0.,-5.87,1.4},{0.,-6.5,5.21},
        {0.,-5.3,6.09},{0.,-3.69,5.92}});
    M.Part({},Axis::Top,0.,0.,11,{{6.05,3.45,-55.,BlackTea},{8.96,3.56,0.,Juice},
        {9.71,3.56,0.,Bottle},{9.8,3.61,-9.,Glass},{9.94,3.61,18.,Nickel},
        {10.,3.46,78.,Nickel},{9.91,3.35,144.,Trim},{9.,3.34,166.,Ink},
        {9.05,3.26,91.,Juice},{9.02,2.89,89.,BlackTea}});
    Tube(M,Steel,.124,10,0.,{{.1,.11,9.02},{1.37,3.98,15.84}});
    Tube(M,Nickel,.225,10,0.,{{.91,2.64,13.4},{1.37,4.01,15.94}});
    M.Part({-.2,-1.27,9.01},Axis::Top,0.,0.,8,{{0.,1.68,-15.,Amber},{.17,1.68,12.,Amber},
        {.19,1.46,78.,Light},{.19,1.32,90.,Amber}});
    for (int J=0;J<9;++J)
        Pen{M,{-.2,-1.27,9.215},true}.Line(.058,Light,{{0.,0.},{1.39*std::cos(.698*J),1.39*std::sin(.698*J)}});
    Yaw(M,Begin,{8.4,-66.4,103.},-12.);
    // След кружки в зоне самообслуживания, затёртый салфеткой с одной стороны.
    for (int I=0;I<44;++I)
    {
        const double A=.134*I,R=4.28+.083*std::sin(3.*A);
        if (std::sin(7.*A)<-.418 || I<4) continue;
        Pen{M,{-5.,-66.5,103.026},true}.Line(.19+.094*std::cos(A),Juice,{{R*std::cos(A),R*std::sin(A)},
            {R*std::cos(A+.14),R*std::sin(A+.14)}});
    }
}

inline void Napkins(Mesh& M)
{
    const auto Begin=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Top,14.,7.41,.96,.85,Lake,4,.25);
    for (double D:{-1.,1.})
        Shell(M,{2.71*D,0.,.8},Axis::Top,13.31,.77,8.35,.365,Alloy,3,.19);
    // Тонкие бумажные веера с загнутыми углами.
    for (int I=0;I<13;++I)
    {
        const double X=.35*I-2.1,Y=.33*std::sin(1.719*I),Z=13.07+.49*std::cos(1.17*I);
        const Point A{X,Y-5.83,1.},B{X,Y+5.83,1.};
        const Point C{1.13*X,Y+5.76,9.24},D{1.13*X,Y-5.76,9.24};
        const Point E{X*1.55,Y+5.46,Z-.47},F{X*1.55,Y-5.79,Z+.59};
        Quad(M,A,D,C,B,I%2 ? Salt:Cream,true);
        Quad(M,D,F,E,C,I%3 ? Salt:Cream,true);
    }
    Print(M,{-3.16,0.,5.02},U"ХАРОВСК",1.55,Cobalt,false);
    Yaw(M,Begin,{7.,67.61,103.},8.);
    // Соль в гранёной стеклянной баночке. Стальная крышка с отверстиями.
    const Point P{-5.,67.,103.};
    M.Part(P,Axis::Top,0.,0.,4,{{0.,2.43,-79.,Steel},{.26,2.61,-44.,Trim},
        {5.77,2.64,1.,Cream},{6.89,1.86,28.,Steel},{7.36,1.86,0.,Alloy},
        {7.46,2.08,-52.,Nickel},{8.4,2.08,15.,Alloy},{8.78,1.45,65.,Nickel}});
    for (int I=0;I<7;++I)
    {
        const double A=I*Pi/3.,R=I ? .94:0.;
        Stroke(M,{P.X+R*std::cos(A),P.Y+R*std::sin(A),P.Z+8.8},.19,.19,.071,Felt);
    }
}

// Вертел. У слоёв отдельный рваный край, тёмная прожарка в углублениях,
// более светлая полоса свежего среза и блеск на освещённой стороне.
inline void Grill(Mesh& M)
{
    constexpr double Y=85.;
    Stroke(M,{241.,Y,159.},6.,58.,87.,Iron);
    for (int I=0;I<4;++I)
    {
        const double H=129.+20.*I;
        Shell(M,{238.2,Y,H},Axis::Face,53.,18.,1.88,1.19,Tarnish,2,.39);
        Stroke(M,{236.16,Y,H},.5,48.,14.8,Enamel);
        for (int K=0;K<8;++K)
            Tube(M,K%2 ? Sodium:Amber,.44,7,0.,{{235.37,Y-23.,H+1.81*(K-3.5)},{235.37,Y+23.,H+1.81*(K-3.5)}});
    }
    for (int K=-6;K<=6;++K)
        Tube(M,Wire,.32,6,0.,{{234.5,Y+4.*K,119.},{234.5,Y+4.*K,199.}});
    for (double D:{-1.,1.})
    {
        Stroke(M,{230.,Y+D*28.1,159.},26.,1.,87.,Alloy);
        Stroke(M,{217.,Y+D*28.1,159.},1.16,2.74,87.,Steel);
    }
    constexpr double X=216.;
    M.Part({X,Y,110.},Axis::Top,0.,0.,9,{{0.,17.,-58.,Trim},{1.28,20.,-54.,Steel},{4.3,21.,-7.,Nickel},
        {4.7,20.46,45.,Nickel},{1.78,19.42,152.,Trim},{1.57,16.72,98.,Tarnish}});
    Tube(M,Steel,.94,16,0.,{{X,Y,111.5},{X,Y,201.}});
    Shell(M,{220.,Y,200.},Axis::Top,32.,36.,5.,2.3,Alloy,3,.53);
    Shell(M,{X,Y,195.},Axis::Top,10.,12.,5.,1.74,Wire,3,.41);
    M.Part({X,Y,115.},Axis::Top,0.,0.,7,{{0.,9.6,-63.,Trim},{1.,9.6,12.,Nickel},{1.44,9.,53.,Steel}});
    Noise G{0x91eb1u};
    constexpr int Stacks=54,N=33;
    const auto Base=M.Vertices.size();
    for (int I=0;I<=Stacks;++I)
    {
        const double T=double(I)/Stacks;
        const double Size=8.91+5.73*std::sin(T*1.89)+1.68*T-.66*std::cos(T*8.);
        const double Layer=G.Next()*.81;
        for (int K=0;K<N;++K)
        {
            const double A=2.*Pi*K/N,C=std::cos(A),S=std::sin(A);
            const double V=std::sin(A*5.+T*6.)+.51*std::cos(A*7.+T*8.);
            const double R=Size+.67*V+Layer+.63*G.Next();
            const bool Fresh=C<-.73 && S<.02;
            const auto Cut=Fresh ? Finish{0xa44a1e,.51f,0.f}:Juice;
            const double Bright=.44+.61*G.Next()+(I%2 ? .37:.13);
            const Point Q{X+std::max(-13.63,C*R),Y+S*R,116.45+T*69.1+.21*V};
            const Point Normal=Unit({C,S,I%2 ? .64:-.53});
            M.Add(Q,Normal,Tone(Cut,Bright));
        }
        if (!I) continue;
        for (int K=0;K<N;++K)
        {
            const auto A=Mesh::Index(Base+I*N+K),B=Mesh::Index(Base+I*N+(K+1)%N);
            M.Indices.insert(M.Indices.end(),{A-N,B,B-N,A-N,A,B});
        }
    }
    M.Part({X,Y,185.36},Axis::Top,0.,0.,8,{{-.63,16.,-36.,Juice},{.58,16.12,11.,Toast},
        {1.67,12.,57.,Juice},{2.08,6.,79.,Toast},{2.11,5.,88.,Alloy}});
    for (int I=0;I<24;++I)
    {
        const double A=I*.263,R=11.+6.*G.Next();
        Shell(M,{X+R*std::cos(A),Y+R*std::sin(A),111.68},Axis::Top,2.5,1.1,.48,.33,I%3 ? Juice:Toast,1);
    }
}

inline void Bread(Mesh& M)
{
    // Лепёшки складывают в корзину прямо у окна. Разный изгиб теста,
    // зерно кунжута, тёмные вздутия у края и бортики плетения.
    Noise G{0x1481u};
    constexpr double X=213.,Y=-77.;
    M.Part({X,Y,110.},Axis::Top,0.,0.,9,{{0.,16.,-50.,Elm},{.71,17.,2.,Toast},
        {3.62,19.,-22.,Scratch},{4.08,18.,46.,Scratch},{2.,16.,133.,Toast}});
    for (int K=0;K<5;++K)
    {
        const auto Begin=M.Vertices.size();
        const double R=14.26+.83*G.Next();
        const auto Crust=Tone(Crumb,.82+.21*G.Next());
        M.Part({},Axis::Top,0.,0.,10,{{0.,R-1.7,-68.,Toast},{.3,R,-32.,Toast},{.86,R+.09,11.,Crust},
            {1.42,R-.3,43.,Crust},{1.92,R-1.14,66.,Toast},{2.16,R-2.38,81.,Crust},{1.68,R-3.5,102.,Crust}});
        for (auto I=Begin;I<M.Vertices.size();++I)
        {
            auto& V=M.Vertices[I];auto* P=V.Position;
            P[2]+=float(.19*std::sin(.41*P[0]+K)*std::sin(.64*P[1]+.51*K));
            if ((I+3*K)%17==0) for (auto& Channel:V.Color) Channel=std::uint8_t(.74*Channel);
            V.Color[3]=255;
        }
        Yaw(M,Begin,{X+.93*std::sin(K*2.),Y+.91*std::cos(3.9*K),112.+1.74*K},41.*K);
    }
    for (int I=0;I<106;++I)
    {
        const double A=2.*Pi*G.Next(),R=10.55*std::sqrt(G.Next()),D=.08+.32*G.Next();
        const double U=X+.93*std::sin(8.)+R*std::cos(A),V=Y+.91*std::cos(15.6)+R*std::sin(A);
        Pen{M,{U,V,120.68},true}.Line(D,I%4 ? Toast:Light,{{-.39*D,0.},{D,.21*D}});
    }
    for (int I=0;I<34;++I)
    {
        const double A=2.*Pi*I/34.;
        Tube(M,I%3 ? Faded:Buff,.64,6,0.,{{X+17.*std::cos(A),Y+17.*std::sin(A),111.},
            {X+19.28*std::cos(A),Y+19.28*std::sin(A),118.}});
    }
    M.Part({X,Y,117.},Axis::Top,0.,0.,11,{{-.1,18.34,-84.,Toast},{.86,20.,-29.,Faded},
        {1.51,19.13,32.,Toast},{1.54,17.78,92.,Toast},{-.09,17.54,151.,Faded}});
}

inline void Kitchen(Mesh& M)
{
    // Белый кафель с пятнами на швах, вытяжной зонт и ряд фильтров.
    Stroke(M,{274.,0.,153.},6.,317.,164.,Trim);
    for (int I=-6;I<=6;++I) for (int J=0;J<5;++J)
        Stroke(M,{270.,23.*I,120.+23.*J},3.,22.68,22.68,(7*J+5*I)%13 ? Cream:Buff);
    Stroke(M,{245.,79.,206.},49.,124.,13.,Alloy);
    for (int I=-12;I<=12;++I) Stroke(M,{220.,79.+4.51*I,206.},2.,2.86,8.66,Iron);
    for (double S:{-1.,1.}) Stroke(M,{230.,S*157.,159.},73.,12.,139.,Steel);
    Stroke(M,{230.,0.,103.},79.,316.,12.,Iron);
    Shell(M,{227.,0.,108.},Axis::Top,314.,77.,2.,2.,Alloy,2,.41);
    Grill(M);
    Bread(M);
    // Контактная жарочная поверхность, открытая крышка и съёмная рукоять.
    Shell(M,{227.,-19.,110.},Axis::Top,53.,46.,10.26,3.,Steel,3,.67);
    Stroke(M,{227.,-19.,120.5},43.,51.,1.6,Foam);
    for (int I=0;I<25;++I) Stroke(M,{227.,-43.+I*2.,121.58},42.,.85,.78,Wire);
    for (double U:{-39.,-2.})
    {
        Disk(M,{204.56,U,115.4},2.77,2.73,Ebony);
        Stroke(M,{201.82,U,116.71},.13,.35,1.78,Cream);
    }
    Disk(M,{204.05,-22.,115.68},1.11,.72,Scarlet);
    Shell(M,{254.,-19.,139.},Axis::Face,52.,37.,6.,2.62,Alloy,3,.51);
    for (int I=0;I<20;++I) Stroke(M,{248.,-42.+I*2.41,139.},1.56,1.1,34.,Iron);
    Tube(M,Steel,1.1,8,2.,{{251.,-38.,157.},{243.,-38.,164.},{243.,0.,164.},{251.,0.,157.}});
    Tube(M,Bakelite,1.51,10,0.,{{243.,-33.,164.},{243.,-5.,164.}});
    for (int I=0;I<2;++I)
    {
        const double Y=-30.+20.*I;
        Shell(M,{228.,Y,122.},Axis::Top,11.,30.,5.5,5.,Crumb,6,1.54);
        for (int J=0;J<9;++J) Stroke(M,{228.,Y+J-4.,127.52},21.,.43,.09,Toast);
    }
    // Кипятильник со сливным краном и прозрачным индикатором уровня.
    M.Part({236.,-121.,110.},Axis::Top,0.,0.,12,{
        {0.,15.,-64.,Ink},{2.4,16.,-9.,Panel},{7.9,15.9,9.,Panel},{8.6,14.41,52.,Iron},
        {46.,14.41,0.,Nickel},{47.,15.42,-36.,Steel},{48.,15.42,36.,Steel},
        {49.,9.,79.,Nickel},{49.2,3.,82.,Ebony},{52.,2.69,24.,Bakelite}});
    Tube(M,Glass,1.11,8,0.,{{222.,-127.,124.},{222.,-127.,152.}});
    Tube(M,Steel,1.18,10,3.5,{{223.,-121.,124.},{211.,-121.,124.},{211.,-121.,118.}});
    Tube(M,Ebony,1.47,10,2.,{{213.,-121.,124.},{211.,-121.,129.},{209.,-121.,132.}});
    for (int I=0;I<3;++I)
    {
        const double Y=121.+10.*I;
        const auto Colour=I==0 ? Enamel:I==1 ? Cream:Amber;
        M.Part({216.,Y,110.},Axis::Top,0.,0.,5,{
            {0.,3.48,-76.,Colour},{.54,3.68,-21.,Colour},{15.7,3.68,0.,Colour},
            {17.,2.91,52.,Colour},{18.8,1.93,27.,Colour},{20.,2.43,16.,Ivory},
            {21.,1.14,62.,Ivory},{25.,.43,17.,Porcelain}});
    }
}

inline void Board(Mesh& M,double S)
{
    const double Y=222.*S;
    Shell(M,{194.,Y,156.},Axis::Face,103.,121.,6.,3.7,Alloy,3,.68);
    Plaque(M,{188.,Y,156.},98.,116.,.82,2.,S<0. ? Lake:Garnet);
    if (S<0.)
    {
        Print(M,{187.09,Y,199.},U"МЕНЮ",13.,Light,false);
        ShopName(M,{187.09,Y-13.,171.},8.7,Salt);
        Print(M,{187.09,Y+27.,171.},U"180",9.,Sodium,false);
        Print(M,{187.09,Y-18.,148.},U"ЧАЙ",10.,Salt,false);
        Print(M,{187.09,Y+27.,148.},U"40",10.,Sodium,false);
        Print(M,{187.09,Y-21.,125.},U"СОК",10.,Salt,false);
        Print(M,{187.09,Y+27.,125.},U"60",10.,Sodium,false);
        for (double H:{114.,136.,159.,184.}) Stroke(M,{186.95,Y,H},.31,86.,.68,Alloy);
    }
    else
    {
        Print(M,{187.07,Y,202.},U"БПАН",13.7,Cream,false);
        Print(M,{187.07,Y,175.},U"ХАРОВСК",10.,Salt,false);
        Disk(M,{187.12,Y,135.},27.,1.1,Alloy,9);
        Disk(M,{186.18,Y,135.},24.94,1.17,Shadow,9);
        Pen{M,{184.85,Y,135.}}.Text(U"35",19.71,Cream,.18,.15);
        for (int I=0;I<8;++I)
        {
            const double A=2.*Pi*I/8.;
            Disk(M,{185.12,Y+21.7*std::cos(A),135.+21.7*std::sin(A)},1.,.51,Nickel,2);
        }
    }
    for (double T:{-1.,1.}) for (double D:{-1.,1.}) Bolt(M,{187.91,Y+T*49.,156.+D*58.},1.31);
}

// Соседние ряды под общим козырьком. В закрытых секциях читаются
// зазоры ламелей, направляющие, объявления и свет из служебных окон.
inline void Arcade(Mesh& M)
{
    const Finish Paving{0x101419,.54f,.02f},Brick{0x411f18,.88f,.01f};
    Quad(M,{220.,-490.,0.},{360.,-490.,0.},{360.,490.,0.},{220.,490.,0.},Paving);
    Stroke(M,{427.,0.,265.},14.,2600.,530.,Brick);
    Noise G{37};
    for (int I=-5;I<=5;++I)
    {
        const double Y=233.*I;
        Stroke(M,{417.,Y,400.},9.,142.,147.,Iron);
        for (double D:{-1.,1.})
        {
            Stroke(M,{411.,Y+33.*D,401.},6.,59.,134.,I==2 || I==-4 ? Tarnish:Smoke);
            Stroke(M,{407.,Y+33.*D,437.},5.,61.,5.,Iron);
            if (I==2 || I==-4)
                for (int J=-2;J<=2;++J) Stroke(M,{407.,Y+33.*D+J*11.,383.},4.,4.,99.,Buff);
        }
        Stroke(M,{402.,Y,327.},39.,163.,8.,Alloy);
    }
    for (double S:{-1.,1.})
    {
        const double A=S>0. ? 490.:-1300.,B=A+810.;
        Quad(M,{-640.,A,0.},{360.,A,0.},{360.,B,0.},{-640.,B,0.},Paving);
        const auto Paint=S>0. ? Lake:Cobalt;
        Stroke(M,{389.,790.*S,148.},58.,1020.,296.,Paint);
        Stroke(M,{339.,810.*S,243.},112.,980.,8.,Iron);
        Stroke(M,{285.,810.*S,247.},6.,979.,15.,Alloy);
        Stroke(M,{349.,810.*S,29.},24.,980.,58.,Iron);
        Stroke(M,{342.,810.*S,60.},38.,980.,6.,Alloy);
        Stroke(M,{298.,S*550.,238.},17.,107.,5.,Alloy);
        Stroke(M,{298.,S*550.,234.},14.,102.,3.2,S>0. ? Frost:Sodium);
        for (int K=0;K<3;++K)
        {
            const double Y=S*(501.+K*310.);
            const Finish Rib=K==1 ? Finish{0x293935,.49f,.21f}:Finish{0x52524c,.51f,.25f};
            Stroke(M,{357.,Y,143.},8.,238.,161.,Shadow);
            for (int J=0;J<24;++J)
            {
                const double H=66.6+6.5*J;
                Stroke(M,{352.,Y,H},4.,229.,6.03,Tone(Rib,.74+.24*G.Next()));
                Stroke(M,{350.,Y,H+2.4},1.3,228.,.94,Tone(Alloy,.72+.41*G.Next()));
            }
            Stroke(M,{349.,Y,68.},7.,229.,8.,Alloy);
            Stroke(M,{342.,Y,229.},35.,251.,19.,Rib);
            for (double D:{-1.,1.})
            {
                Stroke(M,{350.,Y+D*118.,143.},19.,8.,160.,Alloy);
                Tube(M,Iron,2.2,7,0.,{{359.,Y+D*130.,182.},{288.,Y+D*130.,240.}});
                Tube(M,Steel,1.41,8,3.,{{346.,Y+D*66.,68.},{339.,Y+D*66.,68.},
                     {339.,Y+D*49.,68.},{346.,Y+D*49.,68.}});
            }
            Stroke(M,{354.,Y,271.},15.,283.,46.,K==0 ? Paint:Oxide);
            const char32_t* Name=S>0. ? (K==0 ? U"ХЛЕБ":K==1 ? U"МОЛОКО":U"ЧАЙ"):
                                          (K==0 ? U"ГАЗЕТЫ":K==1 ? U"КВАС":U"РЫБА");
            Print(M,{345.,Y,271.},Name,24.,Cream,false);
            const double R=Y-S*68.;
            Stroke(M,{348.,R,154.},3.,53.,74.,K==0 ? Cream:Buff);
            Stroke(M,{346.,R,179.},2.,49.,17.,K==0 ? Enamel:Lake);
            Print(M,{344.7,R,179.},K==0 ? U"БПАН":U"СКИДКА",7.,Salt,false);
            Print(M,{345.6,R,153.},K==0 ? U"35":U"20",15.,Iron,false);
            for (int J=0;J<4;++J) Stroke(M,{346.,R,126.+3.5*J},2.,24.+19.*G.Next(),1.25,Iron);
            Tube(M,Alloy,3.42,9,7.,{{285.,Y+S*146.,245.},{285.,Y+S*146.,211.},
                {315.,Y+S*146.,164.},{315.,Y+S*146.,19.},{301.,Y+S*146.,8.}});
        }
    }
}

inline void Stall(Mesh& M)
{
    // Профильный лист снизу и два простенка по краям настоящего проёма.
    Stroke(M,{201.,0.,53.},14.,656.,106.,Lake);
    for (int I=-32;I<=32;++I)
        Stroke(M,{193.82,I*10.,53.},1.02,2.74,98.,Rail);
    for (double S:{-1.,1.})
    {
        Stroke(M,{201.,240.*S,168.},14.,176.,124.,Lake);
        for (int I=0;I<17;++I) Stroke(M,{193.81,S*(161.+10.*I),168.},1.02,2.74,122.,Rail);
        Stroke(M,{234.,325.*S,119.},79.,9.,238.,Iron);
        for (int I=0;I<9;++I)
            Stroke(M,{193.,S*324.,15.+25.6*I},3.1,7.4,24.7,Buff);
        Board(M,S);
        // Рамы и направляющие роллеты.
        Stroke(M,{197.,S*151.,161.},14.,7.,117.,Cream);
        Stroke(M,{196.,S*146.,161.},10.,3.,117.,Alloy);
        for (int J=0;J<5;++J) Bolt(M,{189.85,S*151.,119.+22.*J},.92);
        Tube(M,Iron,2.36,10,0.,{{191.,S*291.,161.},{126.,S*291.,225.}});
        Tube(M,Alloy,2.73,10,0.,{{191.,S*291.,225.},{122.,S*291.,225.}});
    }
    // Откидная полка с кронштейнами и отбойником для выдачи горячего.
    Shell(M,{179.,0.,106.},Axis::Top,314.,38.,4.,1.89,Alloy,4,.52);
    for (double Y:{-132.,-56.,56.,132.})
        Tube(M,Trim,1.36,10,0.,{{194.,Y,74.},{163.,Y,106.}});
    for (int I=0;I<3;++I)
    {
        const double H=215.+4.78*I;
        Stroke(M,{193.,0.,H},6.,302.,4.6,Cream);
        Stroke(M,{189.78,0.,H+2.1},.67,298.,.67,Steel);
    }
    for (double H:{6.,67.,81.,102.})
        Stroke(M,{193.,0.,H},3.45,654.,H==67. ? 9.:3.,H==67. ? Enamel:Cream);
    Stroke(M,{211.,0.,237.},176.,684.,14.,Lake);
    Stroke(M,{126.,0.,236.},11.,686.,16.92,Garnet);
    Stroke(M,{120.,0.,237.},2.02,683.,4.36,Sodium);
    Shell(M,{176.,0.,268.},Axis::Face,439.,58.,37.,5.7,Iron,4,1.35);
    Shell(M,{139.,0.,268.},Axis::Face,429.,51.,3.2,4.61,Enamel,3,.73);
    ShopName(M,{135.43,-22.,268.},34.,Cream);
    Pen{M,{134.86,143.,268.}}.Text(U"24",29.,Light,.16);
    for (int I=-15;I<=15;++I) Disk(M,{135.91,I*12.91,246.},1.17,.98,Sodium,3);
    for (double S:{-1.,1.})
    {
        const double Y=91.*S;
        M.Part({137.,Y,230.},Axis::Bottom,0.,0.,8,{{0.,6.,-68.,Trim},{4.,9.,-37.,Alloy},
            {7.3,9.,11.,Wire},{7.7,7.42,75.,Nickel},{8.,5.56,71.,Light}});
        Tube(M,Wire,.79,7,5.,{{141.,Y,229.},{185.,Y,229.},{185.,151.*S,229.},{195.,151.*S,215.}});
    }
    Shell(M,{210.,0.,216.},Axis::Bottom,118.,13.,5.,4.,Porcelain,4,.57);
    Shell(M,{210.,0.,211.41},Axis::Bottom,113.,10.26,1.71,3.,Light,3,.58);
    // Более узкая вывеска над окном, повёрнутая к пешеходной дорожке.
    Print(M,{189.53,0.,219.28},U"ХАРОВСК",10.51,Lake,false);
    Kitchen(M);
}
}

inline Mesh Stage()
{
    Mesh M;
    M.Vertices.reserve(96000);
    M.Indices.reserve(308000);
    Detail::Ground(M);
    Detail::Counter(M);
    Detail::Tea(M);
    Detail::Napkins(M);
    Detail::Stall(M);
    Detail::Arcade(M);
    return M;
}
}
