// №83. Вымышленный Дом судоходства. Вид из кабинета на реку и
// подсобный коридор через отдельные проёмы. Цвет, шероховатость и металл MI_1.
#pragma once
#include "PosadkaContractSet.h"

namespace PosadkaWharf::Decor
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Mesh;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
constexpr Finish Olive{0x42554b,.84f,0.f},Honey{0x743719,.4f,.012f},
    Slate{0x131e25,.74f,.01f},Ice{0x98c4db,.31f,.019f},Linen{0xb1a68e,.96f,0.f},
    Cedar{0x421e0f,.47f,.01f},Pool{0x043a2c,.23f,.04f},Ivory{0xdbc597,.74f,.01f},
    Hull{0x1c2c30,.49f,.42f},Gold{0xe5972e,.21f,.85f},Night{0x081117,.82f,.004f};

inline void Buoy(Mesh& M,double X,double Y,double Z)
{
    // Две половины манильского линя расходятся от четырёх обмоток.
    Drapery(M,128,22,[=](double U,double V)
    {
        const double A=2.*Pi*U,B=2.*Pi*V,R=29.+7.21*std::cos(B);
        return Point{X-7.21*std::sin(B),Y+R*std::cos(A),Z+R*std::sin(A)};
    },[](double U,double V)
    {
        const double T=std::cos(8.*Pi*U);
        const auto F=T>.71 ? PosadkaStarlet::Room::Craft::Sheet:Finish{0xbb330b,.52f,.015f};
        return Shade(F,.88+.09*std::sin(66.*U+58.*V));
    });
    Drapery(M,144,10,[=](double U,double V)
    {
        const double A=2.*Pi*U,B=2.*Pi*V,R=37.8-1.61*std::cos(A*4.)+.86*std::cos(B);
        return Point{X-.86*std::sin(B),Y+R*std::cos(A),Z+R*std::sin(A)-1.43*std::sin(2.*A)*std::sin(2.*A)};
    },[](double U,double V){return Shade(Paper,.85+.13*std::sin(U*720.+V*6.28));});
    for (double S:{-1.,1.})
    {
        Tube(M,Linen,.95,9,0.,{{X-2.,Y+S*33.,Z},{X-1.,Y+S*38.,Z}});
        Tube(M,Linen,.95,9,0.,{{X-2.,Y,Z+S*33.},{X-1.,Y,Z+S*38.}});
    }
    Tube(M,Steel,.88,9,3.,{{X+8.,Y,Z+23.},{X-7.,Y,Z+23.},{X-10.,Y,Z+26.}});
}

inline void Chart(Mesh& M)
{
    Shell(M,{0.,0.,0.},Axis::Face,167.,96.,3.,1.8,Elm,4,.68);
    Shell(M,{-3.,0.,0.},Axis::Face,161.,90.,1.5,.71,Brass,4,.31);
    Plaque(M,{-4.54,0.,0.},158.,87.,.53,.41,Linen);
    Pen Grid{M,{-5.13,0.,0.}};
    for (int I=-6;I<=6;++I) Grid.Line(.09,Seam,{{12.*I,-43.},{12.*I,43.}});
    for (int I=-3;I<=3;++I) Grid.Line(.09,Seam,{{-78.,12.*I},{78.,12.*I}});
    Type(M,{-5.22,-45.,33.},U"КУБЕНА",5.,Olive,false);
    for (int I=-1;I<=1;++I)
        Pen{M,{-5.29,double(I)*1.2,double(I)*2.3}}.Line(I ? .67:3.8,I ? Seam:Jade,
            {{-77.,19.},{-69.,12.},{-54.,10.},{-51.,-10.},{-31.,-14.},{-18.,-2.},{-9.,-1.},
             {1.,11.},{6.,24.},{27.,28.},{29.,22.},{24.,4.},{29.,-9.},{56.,-29.},{74.,-37.}});
    for (int I=0;I<8;++I)
    {
        const double X=17.*I-49.,Y=22.*std::sin(.86*I-1.71);
        Disk(M,{-5.34,X,Y},.87,.49,Vermilion,4);
    }
    Type(M,{-5.43,-29.,-22.},U"ХАРОВСК",3.8,Ink,false);
    Pen Compass{M,{-5.38,62.,25.}};
    Compass.Line(.97,Grain,{{0.,-9.},{0.,9.}});
    Compass.Line(.97,Grain,{{-8.,0.},{8.,0.}});
    Compass.Line(.85,Vermilion,{{-1.7,-3.22},{0.,8.},{1.7,-3.22},{-1.7,-3.22}});
}

inline void Records(Mesh& M)
{
    Noise Slots{8381};
    Stroke(M,{17.,0.,108.},34.,150.,216.,Elm);
    for (double S:{-1.,1.}) Stroke(M,{-.9,S*73.,108.},36.,4.,216.,Honey);
    for (int I=0;I<6;++I)
    {
        const double Z=4.+41.*I;
        Stroke(M,{-.7,0.,Z},36.,148.,3.,Honey);
        if (I==5) continue;
        for (int K=0;K<16;++K)
        {
            if (Slots.Next()<.08) continue;
            const double Y=-66.+K*8.63,H=30.+Slots.Next()*7.5,D=11.+5.1*Slots.Next();
            const auto F=Slots.Next()<.21 ? Maroon:Slots.Next()<.36 ? Slate:Pool;
            Plaque(M,{.15,Y,Z+1.5+H*.5},8.14,H,D,.62,F,2);
            Stroke(M,{-D,Y,Z+H*.7},.22,6.3,12.,Shade(Paper,.7+Slots.Next()*.34));
            for (int N=0;N<4;++N)
                Stroke(M,{-D-.126,Y,Z+H*.7+2.*N-2.},.04,1.91+3.2*Slots.Next(),.23,Ink);
            Plaque(M,{-D-.04,Y,Z+7.},2.73,2.73,.36,1.365,Brass,3);
            Plaque(M,{-D-.44,Y,Z+7.},1.9,1.9,.18,.95,Ink,3);
        }
    }
}

inline Mesh Office()
{
    Mesh M;
    Stroke(M,{-88.,0.,-4.2},596.,650.,8.,Grain);
    Noise Scuff{8375};
    for (int J=-21;J<=21;++J)
    {
        const double Y=15.15*J;
        const double A=-351.+127.*Scuff.Next();
        for (double X=A-157.;X<210.;X+=157.)
        {
            const double B=std::min(210.,X+157.),C=std::max(-386.,X);
            if (B-C>.6) Stroke(M,{(B+C)*.5,Y,-.13},B-C-.13,15.,.26,Shade(Cedar,.69+.29*Scuff.Next()));
        }
    }
    Stroke(M,{-88.,0.,322.},596.,650.,8.,Linen);
    Stroke(M,{-392.,0.,159.},12.,650.,318.,Olive);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-88.,S*331.,159.},596.,12.,318.,Olive);
        for (double Z:{6.,111.,306.})
        {
            Stroke(M,{-88.,S*322.,Z},595.,6.,11.,Elm);
            Stroke(M,{-383.,0.,Z},6.,640.,11.,Elm);
        }
        for (int K=0;K<33;++K)
        {
            const auto F=Shade(Cedar,.68+.33*Scuff.Next());
            Stroke(M,{-376.+18.*K,323.*S,58.},17.81,4.2,105.,F);
            Stroke(M,{-384.,(9.6*K+5.)*S,58.},4.2,9.45,105.,F);
        }
        const auto Begin=M.Vertices.size();
        Records(M);
        Yaw(M,Begin,{-50.,S*290.,0.},S*90.);
    }
    Stroke(M,{216.,-280.,159.},12.,90.,318.,Olive);
    Stroke(M,{216.,6.,159.},12.,140.,318.,Olive);
    Stroke(M,{216.,253.5,159.},12.,143.,318.,Olive);
    Stroke(M,{216.,129.,268.},12.,106.,100.,Olive);
    Stroke(M,{216.,-149.5,45.},12.,171.,90.,Olive);
    Stroke(M,{216.,-149.5,280.},12.,171.,76.,Olive);
    Buoy(M,201.,-280.,162.);
    auto A=M.Vertices.size();
    Chart(M);
    Yaw(M,A,{-386.,0.,179.},180.);
    A=M.Vertices.size();
    Buoy(M,-9.,0.,0.);
    Yaw(M,A,{-386.,181.,172.},180.);
    for (double Y:{-210.,-132.,131.,225.})
    {
        Tube(M,Steel,1.63,9,0.,{{-378.,Y,0.},{-378.,Y,318.}});
        for (double Z:{26.,167.,247.})
            Plaque(M,{-378.,Y,Z},4.3,4.3,1.93,2.15,Dull,3,Axis::Top);
    }
    return M;
}
inline Mesh River()
{
    Mesh M;
    // Сумерки за окном. Дальний и ближний планы разделены по глубине,
    // в движении видна смена перекрытий за переплётом и оградой.
    Drapery(M,6,36,[](double U,double V){return Point{1370.,4800.*U-2600.,-2200.+4800.*V};},
        [](double,double V){return Shade(Ice,.34+1.1*std::exp(-315.*(V-.476)*(V-.476)));});
    Drapery(M,181,57,[](double U,double V)
    {
        return Point{214.+1083.*V,3680.*U-1990.,32.+.9*std::sin(96.*U+178.*V)+.4*std::sin(49.*U-113.*V)};
    },[](double U,double V){return Shade(Finish{0x2a5c76,.28f,.08f},1.+.22*std::sin(45.*U+248.*V)+.17*std::cos(95.*V));});
    Noise Far{8339};
    for (int K=0;K<2;++K)
    {
        const double X=1250.-267.*K;
        Drapery(M,1230,2,[=](double U,double V)
        {
            const double Z=148.-35.*K+13.*std::sin(26.*U+K)+4.*std::cos(74.*U+2.7*K)+
                1.9*std::sin(381.*U+K)+1.4*std::sin(811.*U+K)+.83*std::cos(1853.*U+2.*K);
            return Point{X,3920.*U-2080.,V*Z};
        },[=](double,double V){return Shade(K ? Slate:Hull,.51+.31*V);});
    }
    // Ивы и ольха на том берегу. Ветви имеют общую неровную крону,
    // вдали меняются размер и плотность групп.
    for (int J=0;J<34;++J)
    {
        const double Y=-798.+J*31.+17.*Far.Next(),X=854.+51.*Far.Next();
        const double H=14.+34.*Far.Next(),W=12.+13.*Far.Next();
        const auto F=Shade(Finish{0x0f2326,.95f,0.f},.62+.51*Far.Next());
        Tube(M,Grain,2.48,7,0.,{{X,Y,47.},{X,Y,92.+H*.31}});
        Drapery(M,12,10,[=](double U,double V)
        {
            const double A=-2.*Pi*U,B=3.13*(V-.5);
            const double R=std::cos(B)*W*(1.+.094*std::sin(3.*A+B*7.)+.079*std::sin(A*5.-B*4.));
            return Point{X+R*std::cos(A),Y+R*std::sin(A),98.+H*std::sin(B)};
        },[=](double U,double V){return Shade(F,.93+.14*std::cos(14.*U+27.*V));});
    }
    for (int K=-10;K<=5;++K)
    {
        const double Y=K*118.+31.*Far.Next();
        Stroke(M,{940.,Y,89.},61.,73.,41.,Olive);
        Stroke(M,{940.,Y,112.},69.,83.,11.,Hull);
        for (int J=-1;J<=1;++J)
        {
            Stroke(M,{909.,Y+J*21.,96.},3.,11.,14.,Far.Next()<.38 ? Light:Slate);
            Stroke(M,{907.,Y+J*21.,96.},1.,1.,14.,Hull);
        }
        Tube(M,Slate,1.63,6,0.,{{880.,Y,19.},{880.,Y,133.}});
        Stroke(M,{880.,Y,133.},5.,18.,4.,Light);
        for (int I=0;I<5;++I)
            Stroke(M,{600.+197.*Far.Next(),Y+double(I)-3.,33.75},2.,8.+28.*Far.Next(),.4,Shade(Light,.42));
    }
    for (int J=-6;J<4;++J)
        Tube(M,Hull,2.62,8,0.,{{297.,98.*J,19.},{297.,98.*J,119.}});
    for (double Z:{68.,116.})
        Tube(M,Trim,2.61,10,0.,{{297.,-588.,Z},{297.,294.,Z}});
    for (double Y:{-235.,-152.,-64.}) Shell(M,{221.,Y,166.},Axis::Face,9.,157.,16.,1.49,Cedar,4,.65);
    for (double Z:{90.,201.,242.}) Shell(M,{221.,-149.5,Z},Axis::Face,178.,7.,16.,1.49,Cedar,4,.65);
    for (double Y:{-235.,-152.,-64.})
    {
        Stroke(M,{204.,Y,166.},2.5,4.,156.,Honey);
        for (double S:{-1.,1.}) Stroke(M,{206.,Y+4.51*S,166.},5.,1.75,153.,Dull);
    }
    Shell(M,{202.,-149.,86.},Axis::Top,186.,35.,4.,1.37,Honey,4,.69);
    Tube(M,Brass,1.12,10,3.,{{204.,-152.,151.},{198.,-152.,151.},{198.,-163.,151.}});
    // Секционный радиатор, чугунные муфты и подводка.
    for (int J=0;J<17;++J)
    {
        const double Y=-220.+8.7*J;
        Shell(M,{201.,Y,44.},Axis::Face,6.4,61.,14.,2.9,Shade(PosadkaStarlet::Room::Craft::Sheet,.79+.15*Far.Next()),5,1.91);
        Shell(M,{187.3,Y,44.},Axis::Face,2.9,55.,1.66,1.31,Seam,3,.67);
    }
    for (double Z:{19.,69.})
        Tube(M,Seam,3.4,11,0.,{{195.,-236.,Z},{195.,-73.,Z}});
    Tube(M,Trim,2.09,11,7.,{{195.,-236.,18.},{195.,-253.,18.},{195.,-253.,318.}});
    Tube(M,Trim,2.09,11,0.,{{195.,-236.,69.},{195.,-253.,69.}});
    return M;
}
inline Mesh Desk()
{
    Mesh M;
    // Шпон вровень с обкладкой. Между сучками волокно отклоняется
    // плавно. Высота опорной поверхности сохраняется по всей рабочей зоне.
    Shell(M,{62.5,0.,89.},Axis::Top,210.,63.,5.92,1.6,Cedar,5,.75);
    Drapery(M,136,114,[](double U,double V){return Point{32.+61.*V,208.*U-104.,95.};},
        [](double U,double V)
    {
        const double X=32.+61.*V,Y=208.*U-104.;
        const double Knot=std::hypot(.86*(X-49.),.18*(Y-26.));
        const double Lean=std::sin(Y*.127+V*12.)+.75*std::cos(.17*X-.08*Y);
        const double F=4.1*X+.51*Lean+3.4*std::exp(-Knot*.38);
        const double Ring=.102*std::sin(F)+.078*std::sin(2.38*F)+.11*std::cos(.19*F);
        const double Wear=std::exp(-.067*(X-32.)*(X-32.)-.0027*(Y-7.)*(Y-7.));
        auto Wood=Shade(Honey,.84+Ring+.18*Wear-.45*std::exp(-.29*Knot*Knot));
        Wood.Rough=float(.398+.075*std::sin(F)+.23*Wear);
        return Wood;
    });
    Noise Gouge{8325};
    for (int I=0;I<98;++I)
    {
        const double X=33.5+56.*Gouge.Next(),Y=I%2 ? 62.+26.*Gouge.Next():-97.+23.*Gouge.Next();
        Pen{M,{X,Y,95.024+.001*(I%9)},true}.Line(.024+.09*Gouge.Next(),I%4 ? Cedar:Scratch,
            {{0.,0.},{2.1+.6*Gouge.Next(),-.08},{2.97+9.*Gouge.Next(),.52*Gouge.Next()-.41}});
    }
    Shell(M,{62.5,0.,5.},Axis::Top,197.,52.,84.,1.8,Cedar,4,.86);
    for (double Z:{0.,78.})
        Shell(M,{62.5,0.,Z},Axis::Top,201.,56.,8.,1.65,Elm,5,.95);
    for (double Z:{7.,84.,90.})
        Shell(M,{62.5,0.,Z},Axis::Top,202.,56.6,.93,1.36,Brass,4,.26);
    for (double S:{-1.,1.})
    {
        const auto Start=M.Vertices.size();
        for (int K=-2;K<=2;++K)
        {
            const double Y=K*38.;
            Plaque(M,{-26.,Y,43.},34.,63.,.91,1.71,Elm);
            Plaque(M,{-27.,Y,43.},31.,60.,1.31,1.42,Honey);
            Plaque(M,{-28.4,Y,43.},27.,56.,.76,1.61,Grain);
            Plaque(M,{-29.21,Y,43.},24.,53.,.84,1.4,Cedar);
            Disk(M,{-30.08,Y,66.},1.15,1.1,Brass);
        }
        Yaw(M,Start,{62.5,0.,0.},S<0. ? 0.:180.);
    }
    return M;
}
inline Mesh Banker()
{
    Mesh M;
    M.Part({68.,-83.,95.},Axis::Top,0.,0.,16,{{0.,9.64,-68.,Rubber},{.49,9.64,0.,Rubber},
        {.53,10.2,-13.,Dull},{.86,10.52,0.,Brass},{1.04,10.37,54.,Gilt},
        {1.23,9.81,66.,Brass},{1.59,9.52,19.,Dull},{2.71,8.89,39.,Brass},
        {2.93,8.42,62.,Gilt},{3.11,5.62,84.,Brass},{3.45,4.87,52.,Dull},
        {3.84,4.62,15.,Brass},{4.64,4.62,0.,Brass},{4.8,4.42,56.,Gilt},
        {5.44,3.17,46.,Brass},{6.71,2.56,12.,Dull},{7.52,2.61,0.,Brass},
        {7.81,2.71,18.,Gilt},{8.08,1.72,69.,Brass},{17.,1.36,0.,Brass},
        {17.41,1.76,-33.,Gilt},{18.63,1.69,0.,Brass},{19.,1.27,64.,Gilt}});
    for (double S:{-1.,1.})
    {
        const double Y=-83.+S*16.3;
        Tube(M,Brass,.77,12,6.,{{68.,-83.,113.},{68.,Y,113.},{68.,Y,133.},{68.,-83.+S*12.,133.}});
        Tube(M,Gilt,1.6,16,0.,{{68.,Y+S*1.41,133.},{68.,Y-S*2.17,133.}});
    }
    // Отдельная белая внутренняя эмаль, зелёный наружный плафон.
    // Кромка открыта снизу для практического источника на Z125.
    for (int Inner=0;Inner<2;++Inner)
    {
        Drapery(M,37,31,[=](double U,double V)
        {
            const double A=-.26+(Inner ? 1.-V:V)*(Pi+.52);
            const double R=8.22-.32*Inner-.81*std::pow(2.*U-1.,8.);
            return Point{68.-R*std::cos(A),-83.+(U-.5)*29.,130.1+R*std::sin(A)};
        },[=](double U,double V){return Shade(Inner ? Light:Pool,.92+.1*V+.12*std::cos(U*Pi));});
    }
    for (double S:{-1.,1.})
    {
        Tube(M,Gilt,.27,8,0.,{{68.+S*7.93,-97.4,128.04},{68.+S*7.93,-68.6,128.04}});
        const auto K=M.Vertices.size();
        Shell(M,{.32,0.,0.},Axis::Face,14.31,9.47,.63,4.59,Pool,7,.23);
        Yaw(M,K,{68.,-83.+S*14.44,132.65},90.);
    }
    Tube(M,Light,2.18,20,0.,{{68.,-96.,131.9},{68.,-72.,131.9}});
    Tube(M,Dull,2.77,20,0.,{{68.,-74.1,131.9},{68.,-68.5,131.9}});
    Tube(M,Brass,.09,7,0.,{{66.,-71.,131.},{66.,-71.,117.}});
    for (int I=0;I<20;++I)
        M.Part({66.,-71.,117.+I*.61},Axis::Top,0.,0.,3,{{0.,.11,-67.,Gilt},{.23,.239,0.,Gilt},{.47,.11,71.,Gilt}});
    Tube(M,Gilt,.55,12,0.,{{66.,-71.,115.42},{66.,-71.,117.4}});
    Tube(M,Ebony,.32,9,3.,{{76.,-85.,96.1},{82.,-88.,95.41},{88.,-99.,95.46},{90.,-106.8,95.41},
        {90.,-107.,92.6},{87.,-106.,79.},{87.,-98.,71.}});
    return M;
}
inline Mesh Files()
{
    Mesh M;
    Noise Stack{8352};
    for (int I=0;I<4;++I)
    {
        const auto Begin=M.Vertices.size();
        const auto Cover=I%2 ? Pool:Maroon;
        Shell(M,{0.,0.,0.},Axis::Top,24.4,32.,.27,.53,Cover,3,.095);
        for (int K=0;K<10;++K)
            Stroke(M,{.18*Stack.Next(),.13*Stack.Next(),.37+K*.2},31.45,23.91,.2,Shade(Ivory,.75+.25*Stack.Next()));
        Shell(M,{0.,0.,2.27},Axis::Top,24.4,32.,.26,.53,Cover,3,.085);
        Tube(M,Cover,.91,11,0.,{{-15.82,-11.84,1.22},{15.82,-11.84,1.22}});
        Stroke(M,{4.,0.,2.59},11.4,16.,.12,Paper);
        Type(M,{6.23,0.,2.665},U"КУБЕНА",1.63,Ink);
        Type(M,{1.44,0.,2.665},I==3 ? U"СМЕНА 02":U"РЕЙСЫ",1.22,Ink);
        Pen{M,{4.2,0.,2.662},true}.Line(.081,Elm,{{-7.,0.},{7.,0.}});
        Yaw(M,Begin,{62.+3.*Stack.Next(),82.+1.61*Stack.Next(),95.+I*2.53},18.*Stack.Next()-9.);
    }
    return M;
}
inline Mesh Window()
{
    Mesh M;
    Shell(M,{210.,0.,155.},Axis::Face,119.,108.,8.,1.,Cedar);
    for (double S:{-1.,1.})
    {
        Shell(M,{201.9,S*54.,155.},Axis::Face,12.,108.,6.8,1.3,Honey,4,.69);
        Stroke(M,{197.,S*48.,155.},3.,2.2,96.,Dull);
        Shell(M,{201.9,0.,155.+49.*S},Axis::Face,98.,10.,6.8,1.1,Honey,3,.5);
        Stroke(M,{197.,0.,155.+43.7*S},3.,97.,2.,Dull);
        for (double H:{110.,152.,199.}) Disk(M,{195.23,S*54.,H},.71,.67,Brass);
    }
    Shell(M,{195.,0.,98.},Axis::Top,121.,25.,5.1,1.33,Cedar,4,.64);
    Shell(M,{195.,0.,103.},Axis::Top,122.,26.,1.3,1.,Honey,4,.32);
    Shell(M,{210.,0.,222.},Axis::Face,109.,17.,6.3,1.7,Brass,4,.61);
    Plaque(M,{203.58,0.,222.},107.,15.,.81,1.3,Pool);
    Type(M,{202.69,0.,222.},U"ДОМ СУДОХОДСТВА",6.35,Ivory,false);
    for (double S:{-1.,1.}) Disk(M,{202.77,S*50.,222.},.65,.31,Gold);
    return M;
}
inline void Footing(Mesh& M);
inline Mesh Hall()
{
    Mesh M;
    Footing(M);
    Stroke(M,{364.,129.,139.},10.,398.,278.,Shade(Olive,.39));
    Stroke(M,{290.,129.,-4.},160.,398.,8.,Slate);
    Stroke(M,{290.,129.,272.},160.,398.,8.,Linen);
    for (double S:{-1.,1.})
    {
        Stroke(M,{290.,129.+S*110.,135.},160.,8.,270.,Olive);
        Stroke(M,{355.,129.+S*74.,115.},6.,63.,230.,Shade(Cedar,.49));
        Shell(M,{210.,129.+S*56.5,109.},Axis::Face,9.,218.,4.,1.,Elm);
    }
    Stroke(M,{354.,129.,156.},6.,85.,143.,Ice);
    for (int J=-3;J<=3;++J) Stroke(M,{350.,129.+J*16.,156.},4.,2.,143.,Slate);
    for (int J=0;J<6;++J)
    {
        Stroke(M,{304.+9.*J,129.,4.+8.*J},9.,183.,8.+16.*J,Slate);
        Stroke(M,{304.+9.*J,129.,8.53+16.*J},11.,184.,1.,Trim);
    }
    for (double Y:{81.,215.,297.})
    {
        Stroke(M,{203.,Y,235.},15.,4.,3.,Hull);
        Disk(M,{195.,Y,235.},1.29,1.11,Brass,3);
    }
    Shell(M,{205.2,189.,224.},Axis::Face,237.,3.,7.3,.73,Hull,3,.41);
    Stroke(M,{201.,189.,225.8},4.,237.,.7,Nickel);
    return M;
}
inline Mesh Slide()
{
    Mesh M;
    Shell(M,{204.,129.,112.},Axis::Face,114.,222.,5.,1.4,Cedar,4,.44);
    Noise Chips{8331};
    for (int J=0;J<12;++J)
    {
        const double Y=79.5+9.*J;
        Plaque(M,{199.1,Y,112.},8.81,217.,.7,.41,Shade(Honey,.57+.29*Chips.Next()),2);
        for (int K=0;K<24;++K)
        {
            const double Z=8.+190.*Chips.Next(),D=8.*Chips.Next();
            Pen{M,{198.36,Y+D-4.,Z}}.Line(.08+.22*Chips.Next(),K%3 ? Elm:Scratch,{{0.,0.},{.15,5.},{.34,9.+7.*Chips.Next()}});
        }
    }
    for (double S:{-1.,1.})
    {
        const double Y=129.+50.5*S;
        Shell(M,{198.42,Y,112.},Axis::Face,12.,221.,2.4,.75,Elm,3,.43);
        const double B=129.+38.*S;
        Shell(M,{198.43,B,213.},Axis::Face,6.,36.,2.,1.47,Hull);
        Disk(M,{205.,B,230.},5.,7.,Slate,10);
        Disk(M,{198.,B,230.},3.72,1.1,Steel,10);
        for (double Z:{230.,215.,201.}) Disk(M,{196.51,B,Z},1.43,1.1,Brass,3);
    }
    for (double Z:{9.,90.,185.5,214.})
        Shell(M,{198.41,129.,Z},Axis::Face,89.,14.,2.51,.88,Elm,4,.49);
    for (double Z:{22.,80.,100.,176.})
        Shell(M,{198.4,129.,Z},Axis::Face,89.,2.,1.6,.7,Honey,3,.31);
    Shell(M,{198.4,129.,136.},Axis::Face,71.,52.,2.,5.,Dull,6,.87);
    Plaque(M,{196.3,129.,136.},69.,50.,1.1,4.2,Pool);
    Type(M,{195.08,129.,148.},U"АРХИВ",9.5,Ivory,false);
    Type(M,{195.08,129.,127.},U"ПРИЧАЛ  03",5.1,Paper,false);
    for (double Y:{99.,159.}) for (double Z:{116.,156.}) Disk(M,{195.23,Y,Z},.72,.61,Gold);
    for (double Z:{93.,118.}) Disk(M,{196.,80.5,Z},3.21,1.44,Brass,7);
    Tube(M,Brass,1.55,15,8.,{{195.,80.5,93.},{187.,80.5,93.},{187.,80.5,118.},{195.,80.5,118.}});
    Tube(M,Nickel,1.63,15,0.,{{187.,80.5,98.},{187.,80.5,113.}});
    return M;
}

// Шерстяное пальто, фуражка и перстень. Мужчина стоит в контровом
// свете лестницы. Козырёк с выступающим околышем закрывает линию глаз.
constexpr Finish Wool{0x04070a,.94f,0.f},Fold{0x080f14,.89f,.001f},
    Flesh{0x8d4731,.62f,.002f},Jaw{0x0d0907,.93f,.001f},Nail{0xb36953,.31f,.001f};

inline void Form(Mesh& M,Point P,double X,double Y,double Z,Finish F,
                 double SlantX=0.,double SlantY=0.,double Cloth=0.,int Count=22)
{
    Drapery(M,Count,Count,[&](double U,double V)
    {
        const double A=-2.*Pi*U,L=3.137*(V-.5),D=std::sin(L);
        const double R=std::cos(L)*(1.+Cloth*(.53*std::sin(6.*A+4.*D)+std::sin(16.*L+std::cos(4.*A))));
        return Point{P.X+X*R*std::cos(A)+SlantX*D,P.Y+Y*R*std::sin(A)+SlantY*D,P.Z+Z*D};
    },[=](double U,double V){return Shade(F,1.+Cloth*4.*std::cos(47.*V+14.*U));});
}

inline void Signet(Mesh& M)
{
    // На тыльной стороне видны сгибы проксимальных суставов. Концы
    // пальцев уходят в воротник, большой палец за лацканом.
    Form(M,{222.,117.4,125.9},2.61,4.51,5.87,Flesh,-1.12,1.15,.006,32);
    Form(M,{223.9,115.9,120.8},2.58,3.52,5.93,Flesh,-1.72,1.31);
    Form(M,{224.1,121.4,127.9},1.47,1.61,4.05,Flesh,1.8,1.21);
    Form(M,{227.1,123.1,132.4},1.18,1.28,2.34,Flesh,1.4,.8);
    for (int J=0;J<4;++J)
    {
        const double Y=117.+(J-1)*2.09,Z=132.+(J==0 ? -1.4:J==2 ? .37:0.);
        Form(M,{221.32,Y,Z},1.19,1.04,2.96,Flesh,.49,.18);
        Form(M,{223.07,Y+.32,Z+3.42},1.05,.96,2.15,Flesh,1.82,.12);
        Form(M,{225.6,Y+.52,Z+4.5},1.78,.88,1.01,Flesh);
        Form(M,{225.94,Y+.52,Z+5.43},.94,.54,.104,Nail,0.,0.,0.,12);
        for (double T:{-1.94,-1.7})
            Form(M,{220.25,Y-.13,Z+T},.191,.63,.065,Shade(Flesh,.71),0.,0.,0.,10);
    }
    // Кольцо с объёмным ободом, овальным ониксом и миниатюрой якоря.
    M.Part({221.32,117.,131.36},Axis::Top,0.,0.,10,{{0.,1.23,-75.,Brass},{.12,1.4,-32.,Gold},
        {.21,1.41,0.,Gold},{.27,1.36,0.,Brass},{1.04,1.36,0.,Gold},
        {1.12,1.41,0.,Gold},{1.22,1.37,47.,Gold},{1.27,1.18,83.,Brass}});
    M.Part({220.42,117.,132.},Axis::Face,0.,.11,11,{{0.,.91,-26.,Brass},{.96,1.06,-5.,Gold},
        {1.17,1.18,-9.,Brass},{1.24,1.21,0.,Gold},{1.35,1.16,37.,Gold},
        {1.37,1.,71.,Brass},{1.39,.96,65.,Gold},{1.43,.9,70.,Glass},{1.54,.47,78.,Glass}});
    Pen Chain{M,{218.841,117.,132.}};
    Chain.Line(.101,Gold,{{0.,.42},{0.,-.51}});
    Chain.Line(.089,Gold,{{-.36,.22},{.36,.22}});
    Chain.Line(.092,Gold,{{-.55,-.16},{-.41,-.37},{0.,-.53},{.42,-.37},{.54,-.16}});
    Disk(M,{218.86,117.,132.54},.151,.084,Gold);
}

// Ступни остаются на пороге, корпус смещается поверх стойки ног.
inline void Footing(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double Y=130.+10.*S,X=252.+S*5.;
        Form(M,{X-5.,Y,5.36},15.,5.9,5.35,Ebony);
        Drapery(M,31,43,[=](double U,double V)
        {
            const double A=-2.*Pi*U,T=V*Pi;
            const double R=7.16+2.59*V+.29*std::sin(31.*V+3.*std::cos(A))+.41*std::sin(39.*V+1.4*std::cos(3.*A));
            return Point{X-S*4.7*V-2.34*std::sin(T)+R*1.11*std::cos(A),Y+R*std::sin(A),7.2+82.*V};
        },[=](double U,double V){return Shade(Night,.85+.11*std::sin(42.*V+6.*U));});
    }
}

inline Mesh Visitor()
{
    Mesh M;
    Drapery(M,68,70,[](double U,double V)
    {
        const double A=-2.*Pi*U,R=21.+1.83*std::cos(6.282*V)+.55*std::sin(8.*A+V*5.)+
            .48*std::sin(28.*V+1.2*std::cos(3.*A));
        return Point{249.-3.81*V+.68*R*std::cos(A),130.+R*std::sin(A),66.+V*75.};
    },[](double U,double V){return Shade(Wool,.9+.1*std::sin(42.*U+5.*V));});
    Form(M,{245.6,130.,141.},14.7,25.3,10.,Wool,0.,0.,.021,35);
    Form(M,{245.,130.,150.},8.21,7.94,14.,Jaw);
    M.Part({244.,130.,145.},Axis::Top,0.,0.,10,{{0.,9.36,-21.,Night},{2.,9.22,8.,Wool},
        {5.,9.07,12.,Wool},{8.21,8.54,18.,Night},{9.16,8.09,52.,Night}});
    for (double S:{-1.,1.})
    {
        // Отложные лацканы, правый приподнят до пальцев руки.
        Drapery(M,17,30,[=](double U,double V)
        {
            const double T=S<0. ? 1.-U:U,H=std::sin(Pi*V),Lift=S<0. ? H*H:0.;
            const double B=std::min(1.,V*4.);
            const double W=.1+B*(9.5-1.38*V);
            return Point{232.71-2.17*H+6.2*std::pow(V,8.)+1.63*T*T+1.7*V*T-6.1*Lift+.4*std::sin(6.*V),
                130.+S*(8.*V+W*T+4.2*Lift),116.+38.*V-4.2*T*V};
        },[=](double U,double V)
        {
            const double T=S<0. ? 1.-U:U;
            return Shade(T>.94 ? Slate:Fold,.72+.15*std::sin(22.*V+3.*U));
        });
        for (double Z:{85.,101.,117.})
        {
            Disk(M,{233.68,130.+S*5.,Z},1.04,2.68,Dull);
            Disk(M,{231.,130.+S*5.,Z},.87,.15,Brass);
            for (double Q:{-1.,1.})
                Disk(M,{230.81,130.+S*5.+Q*.29,Z},.119,.09,Ebony,2);
        }
        Tube(M,Slate,.21,7,2.,{{238.,130.+S*18.,99.},{234.8,130.+S*14.,106.},{234.,130.+S*11.,106.}});
    }
    // Край нагрудного кармана под петлицей.
    Drapery(M,24,4,[](double U,double V)
    {
        return Point{232.42+6.*U*U,138.+10.*U,127.+2.4*V+1.7*U};
    },[](double,double V){return V>.87 ? Fold:Wool;});
    // Ближний локоть согнут, другая рука уходит в боковой карман.
    Form(M,{242.,108.7,127.2},8.23,7.84,20.3,Wool,5.27,1.32,.032,37);
    Form(M,{231.89,112.,113.5},10.8,6.7,7.4,Wool,-5.,2.18,.026,31);
    Form(M,{225.7,114.9,117.8},5.32,5.05,5.51,Fold,-2.4,1.38,.014);
    Form(M,{224.5,115.6,119.1},4.25,4.19,4.63,Shade(Linen,.64),-1.81,1.11,.006);
    Form(M,{245.7,151.3,126.7},8.3,8.,22.,Wool,.74,-2.32,.028,33);
    Form(M,{239.,151.9,103.8},6.22,6.02,17.2,Wool,8.17,2.24,.021,31);
    Form(M,{235.2,148.9,93.4},4.7,4.3,8.4,Wool,-4.7,1.31,.012);
    Form(M,{245.,130.,168.4},10.27,8.61,12.4,Shade(Flesh,.145),1.,.1,.002,36);
    Form(M,{240.62,129.9,161.9},7.6,7.23,7.41,Jaw,1.,0.,.009,28);
    for (double S:{-1.,1.})
    {
        Form(M,{243.72,130.+8.28*S,166.8},2.47,1.22,3.76,Shade(Flesh,.18),.24,.2*S);
        Form(M,{237.87,130.+3.77*S,166.7},3.4,3.59,3.4,Shade(Flesh,.19));
        Form(M,{235.6,130.+3.52*S,169.22},1.41,2.39,1.29,Jaw);
    }
    Form(M,{234.59,129.68,166.6},1.88,1.77,3.49,Shade(Flesh,.26),1.31,.07);
    Form(M,{233.,129.83,161.21},.64,2.44,.57,Ebony);
    Form(M,{232.89,129.83,160.7},.63,2.02,.45,Shade(Flesh,.21));
    for (double S:{-1.,1.})
    {
        Form(M,{233.6,130.+S*1.71,162.37},1.61,1.94,1.04,Shade(Jaw,.41),.13,-.98*S,.031);
        Form(M,{234.7,130.+S*3.87,160.},1.62,1.72,3.42,Shade(Jaw,.58),.71,.61*S,.038);
        Form(M,{234.26,130.+S*3.47,169.17},.41,1.71,.51,Shade(Slate,.38));
        Form(M,{233.91,130.+S*3.45,169.18},.28,.55,.59,Ebony);
        Form(M,{234.42,130.+S*3.39,170.37},.91,2.7,.86,Shade(Jaw,.43),.14,-.58*S,.027);
        Form(M,{237.61,130.+S*6.27,164.53},1.67,1.83,3.84,Shade(Jaw,.39),.7,.58*S,.021);
        Tube(M,Shade(Flesh,.096),.49,8,0.,{{234.,130.+S*2.72,165.64},{235.19,130.+S*4.81,163.12}});
    }
    Form(M,{235.,130.,157.64},3.14,5.03,3.78,Shade(Jaw,.51),-.25,.05,.044,32);
    Form(M,{244.82,130.,173.84},10.97,9.68,4.54,Night);
    Form(M,{244.59,130.,177.92},12.32,11.98,4.33,Wool,1.25,.19,.013,36);
    Form(M,{235.9,130.,171.13},8.3,9.17,1.19,Ebony,3.87);
    Tube(M,Dull,.24,9,4.,{{241.2,121.14,173.2},{233.94,124.64,173.2},{233.94,135.36,173.2},{241.2,138.86,173.2}});
    Signet(M);
    return M;
}
inline Mesh Silhouette()
{
    Mesh M;
    // Матированная поверхность. Тень шевелится за неподвижным фальцем.
    Drapery(M,126,104,[](double U,double V)
    {
        return Point{199.4+.018*std::sin(267.*U+5.*V)+.014*std::cos(164.*V),112.*U-56.,105.+100.*V};
    },[](double U,double V)
    {
        const double Y=112.*U-56.,Z=105.+100.*V;
        const double A=Y+.73*std::sin(.44*Z)+.62*std::sin(Y*.69+Z*.57);
        const double Face=std::hypot((A-2.)/11.12,(Z-164.-.12*A)/15.8);
        const double Coat=std::hypot((A+3.)/31.,(Z-119.-.08*A)/27.);
        const double Neck=std::hypot(A/9.4,(Z-146.)/14.);
        const double Ear=std::hypot((A+8.)/4.1,(Z-162.)/5.2);
        const double Fog=.5+.5*std::tanh(4.84*(std::min({Face,Coat,Neck,Ear})-1.));
        const double Fall=1.-.37*std::hypot(Y/60.,(Z-174.)/60.);
        const double Flaw=.053*std::sin(171.*U+Z*.81)+.04*std::cos(Z*.73-Y*2.);
        return Shade(Ivory,(Fall+Flaw)*(.069+.93*Fog));
    });
    return M;
}
}
