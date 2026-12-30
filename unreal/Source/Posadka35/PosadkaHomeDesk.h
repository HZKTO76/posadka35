// №34 «Не глуши». Подоконник у двери Ромы. Лицевая сторона −X,
// верх доски Z=105 см. Подменный и свой ключи уходят независимо.
#pragma once
#include "PosadkaStarletCraft.h"
#include "PosadkaBoxKey.h"

namespace PosadkaHome::Desk
{
using PosadkaStory::Handset::Mesh;

namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
constexpr Finish Enamel{0xbdb7a2,.45f,.01f},Chalk{0x948672,.81f,.01f},
    Flake{0x766049,.82f,.02f},Ocean{0x15473e,.61f,.01f},BottleBlue{0x0d3441,.32f,.03f},
    Dusk{0x0e1c26,.105f,.025f},Clay{0x782b12,.71f,.005f},Fired{0x421904,.83f,.01f},
    Cinder{0x100907,.95f,0.f},Biro{0x111935,.73f,.01f},Moss{0x1a370a,.66f,.01f};

// Наклонная головка винта с крестовой прорезью. Лицом наружу от панели.
inline void Bolt(Mesh& M,Point At,double R)
{
    M.Part(At,Axis::Face,0.,0.,4,{{0.,R,-12.,Trim},{.18*R,R,9.,Steel},
        {.33*R,.86*R,48.,Nickel},{.39*R,.57*R,81.,Steel}});
    Stroke(M,{At.X-.40*R,At.Y,At.Z},R*.043,R*1.1,R*.22,Ink);
    Stroke(M,{At.X-.405*R,At.Y,At.Z},R*.046,R*.224,R*.95,Ink);
}

// Отдельная компакт-кассета 100,4 × 63,8 мм. Неиспользованный кусок
// ленты на одной катушке, две скошенные направляющие и съёмная наклейка.
inline void Evidence(Mesh& M)
{
    const auto Begin=M.Vertices.size();
    Shell(M,{},Axis::Top,10.04,6.38,.49,.235,Bakelite,5,.095);
    Shell(M,{0.,0.,.47},Axis::Top,9.99,6.31,.133,.22,Felt,4);
    Shell(M,{0.,0.,.58},Axis::Top,10.04,6.38,.55,.229,Panel,5,.085);
    Shell(M,{.38,0.,1.121},Axis::Top,9.38,4.64,.022,.19,Paper);
    Stroke(M,{2.382,0.,1.144},.41,9.13,.011,Vermilion);
    for (int I=0;I<4;++I)
        Stroke(M,{.21+.077*I,0.,1.144},.055,9.34,.01,I==1 ? Bottle:Amber);
    Shell(M,{.117,0.,1.141},Axis::Top,7.539,2.77,.03,.59,Glass,5);
    for (double S:{-1.,1.})
    {
        const double Y=S*2.125;
        M.Part({.123,Y,1.167},Axis::Top,0.,0.,10,{
            {0.,1.315,-20.,Bakelite},{.035,1.289,38.,Tape},{.041,1.24,63.,Tape},
            {.05,1.12,83.,S>0. ? Ivory:Tape},{.057,.902,83.,Ivory},
            {.057,.728,90.,Porcelain},{.013,.69,150.,Ivory},{.012,.64,97.,Ebony}});
        for (int J=0;J<6;++J)
        {
            const auto Start=M.Vertices.size();
            Stroke(M,{0.,.574,.025},.205,.287,.038,Ivory);
            Yaw(M,Start,{.123,Y,1.186},J*60.+S*11.);
        }
        for (double T:{-1.,1.})
        {
            const double X=T*2.763;
            Shell(M,{X,S*4.597,1.121},Axis::Top,.42,.42,.021,.21,Felt,4);
            Shell(M,{X,S*4.597,1.14},Axis::Top,.278,.278,.025,.139,Steel,4);
            Stroke(M,{X,S*4.597,1.167},.042,.183,.019,Felt);
            Stroke(M,{X,S*4.597,1.169},.155,.036,.019,Felt);
        }
        Pen{M,{0.,0.,1.138},true}.Line(.13,Trim,{{3.12*S,-1.66},{3.39*S,-2.974}});
        for (int J=0;J<22;++J)
            Stroke(M,{-2.701+.057*J,Y+S*1.9+.019*std::sin(.5*J),1.135},.033,.677,.037,Lip);
    }
    for (int I=-4;I<=4;++I)
        Stroke(M,{.17, .144*I,1.173},I==0 ? 1.52:.41,.033,.024,Ivory);
    Shell(M,{-2.34,0.,1.116},Axis::Top,6.34,1.46,.206,.105,Bakelite,4);
    for (double S:{-1.,1.}) for (double Y:{1.09,2.36})
        Shell(M,{-2.358,Y*S,1.319},Axis::Top,.439,.439,.01,.2195,Felt,5);
    Pen{M,{1.802,-1.07,1.166},true}.Text(U"ХАРОВСК",.454,Biro,.2,.113);
    Pen{M,{1.81,3.89,1.166},true}.Text(U"А",.471,Biro);
    Noise Wear{1349};
    for (int I=0;I<30;++I)
    {
        const double X=2.37+.153*(Wear.Next()-.5),Y=-4.47+8.46*Wear.Next();
        Pen{M,{X,Y,1.158},true}.Line(.034,Paper,{{0.,0.},{.157,.051},{.326,.055}});
    }
    Yaw(M,Begin,{-10.,26.,105.},-8.);

    // Рваный край построен из сегментов с участками подгоревшей бумаги.
    // Листок приподнят и загнут у дальнего края.
    const auto Receipt=M.Vertices.size();
    const auto Lift=[](double X){const double A=std::max(0.,std::abs(X)-4.29);return .039+.052*A*A;};
    Noise Burn{198013};
    double Prev=0.;
    for (int I=0;I<=58;++I)
    {
        const double X=-7.25+I*.25;
        const double End=3.73-.65*std::exp(-.61*(X-2.7)*(X-2.7))-.31*Burn.Next();
        const auto Side=[&](double X0,double X1,double Y0,double Y1,Finish F)
        {
            PosadkaFirst::BoxKey::Detail::Quad(M,
                {X-.25,X0,Lift(X-.25)},{X,X1,Lift(X)},
                {X,Y1,Lift(X)},{X-.25,Y0,Lift(X-.25)},F);
        };
        if (I)
        {
            Side(-3.66,-3.66,Prev-.44,End-.44,Enamel);
            Side(Prev-.44,End-.44,Prev-.179,End-.179,Flake);
            Side(Prev-.179,End-.179,Prev-.08,End-.08,Fired);
            Side(Prev-.08,End-.08,Prev,End,Cinder);
        }
        Prev=End;
    }
    Pen{M,{.212,-.57,.075},true}.Text(U"035",1.87,Biro,.134,.108);
    Pen{M,{1.42,1.97,.074},true}.Line(.08,Biro,{{0.,0.},{-.92,.095},{-2.74,.088},{-4.5,.171}});
    Pen{M,{2.969,-.28,.061},true}.Text(U"КАССА",.586,Ink,0.,.116);
    for (int I=0;I<47;++I)
        Stroke(M,{-3.491,-2.87+.107*I,.052},.65+.19*Burn.Next(),I%5==1 ? .091:.051,.01,Ink);
    for (int J=0;J<2;++J) for (int I=0;I<12;++I)
        Stroke(M,{2.251-J*4.48,-2.84+.45*I,.055},.062,.34,.016,Seam);
    for (int I=0;I<91;++I)
    {
        const double X=7.5*Burn.Next()-3.58,Y=2.096+Burn.Next()*.45;
        const double R=.016+.031*Burn.Next();
        Pen{M,{X,Y,.067},true}.Line(R,I%3 ? Flake:Cinder,{{0.,0.},{.148,R}});
    }
    Yaw(M,Receipt,{-11.,37.,105.},7.);
}

// Узнаваемая «Волна 35» из первого ряда. В подъезде стоит её малая
// модификация с домашней перемычкой на антенне.
inline void Receiver(Mesh& M)
{
    const auto Begin=M.Vertices.size();
    Cabinet(M);
    const auto Knob=PosadkaStory::FirstDeck::BuildEncore(.41);
    const auto Offset=Mesh::Index(M.Vertices.size());
    M.Vertices.insert(M.Vertices.end(),Knob.Vertices.begin(),Knob.Vertices.end());
    for (auto I:Knob.Indices) M.Indices.push_back(Offset+I);
    Tube(M,Trim,.49,12,0.,{{5.91,-17.,72.3},{5.91,-17.,76.}});
    Tube(M,Nickel,.31,12,0.,{{5.91,-17.,75.88},{5.91,-31.,99.}});
    Tube(M,Steel,.23,12,0.,{{5.91,-30.84,98.7},{5.91,-40.,113.86}});
    Tube(M,Ink,.35,12,0.,{{5.91,-39.79,113.51},{5.91,-40.05,113.95}});
    for (int I=0;I<4;++I)
        Tube(M,I==3 ? Ivory:BottleBlue,.41,10,0.,{{5.91,-30.2-I*.258,97.68+I*.424},
                                              {5.91,-30.466-I*.258,98.12+I*.424}});
    for (auto I=Begin;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        V.Position[0]=float(10.+.777*V.Position[0]);
        V.Position[1]=float(.777*V.Position[1]);
        V.Position[2]=float(105.+.777*(V.Position[2]-46.));
    }
    // Удлинитель у левой стойки рамы, шнур лежит за корпусом.
    Shell(M,{22.6,-69.,119.4},Axis::Face,9.,9.,2.,1.34,Porcelain,4,.44);
    Disk(M,{20.62,-69.,119.4},3.17,.41,Chalk);
    Disk(M,{20.26,-69.,119.4},2.36,3.81,Ebony);
    Tube(M,Ebony,.328,10,3.,{{16.71,-69.,119.4},{14.51,-69.,119.4},{14.6,-68.,105.37},
                              {17.8,-55.,105.37},{17.4,-17.,105.37},{17.9,-11.,106.9},{14.,-11.,106.9}});
}

// Стена до окна и дверь изнутри. Фрамуга выходит в тёмный двор.
// Светотень на стекле задают оттенки вершин, отражение даёт материал.
inline void Door(Mesh& M)
{
    Stroke(M,{31.,0.,125.},12.,690.,250.,Chalk);
    Stroke(M,{24.85,0.,53.},.41,689.,106.,Ocean);
    Stroke(M,{24.36,0.,105.},.7,689.,2.3,Pine);
    Stroke(M,{24.36,0.,6.3},1.86,689.,12.6,Elm);
    Stroke(M,{25.,0.,264.},23.,690.,28.,Chalk);
    // Пол вдоль прохода, пустое место для обоих героев.
    Stroke(M,{-133.,0.,-2.65},315.,680.,5.,Plaster);
    for (int I=0;I<10;++I) for (int J=0;J<18;++J)
        Stroke(M,{9.-30.*I,30.*J-255.,-.11},29.64,29.64,.22,(I+J)%2 ? Flake:Silk);
    for (double S:{-1.,1.})
    {
        const double Y=36.*S;
        Shell(M,{24.98,Y,169.},Axis::Face,74.,132.,3.78,1.2,Enamel,4,.29);
        Plaque(M,{21.31,Y,170.},65.1,121.,.61,.55,Pine);
        const auto Start=M.Vertices.size();
        Plaque(M,{20.76,Y,170.},63.86,119.4,.36,.35,Dusk);
        for (auto J=Start;J<M.Vertices.size();++J)
        {
            auto& V=M.Vertices[J];
            const double Height=(V.Position[2]-110.)/120.;
            for (int K=0;K<3;++K)
                V.Color[K]=std::uint8_t(V.Color[K]*(.34+.9*Height));
        }
        for (double Side:{-1.,1.})
            Shell(M,{21.38,Y+32.5*Side,170.},Axis::Face,1.58,120.,1.44,.54,Porcelain);
        for (int J=0;J<2;++J)
        {
            const double H=139.+60.*J;
            Shell(M,{21.96,S*70.,H},Axis::Face,3.96,9.,1.,.35,Steel);
            Tube(M,Trim,1.08,12,0.,{{20.16,70.*S,H-3.78},{20.16,70.*S,H+3.78}});
            for (double Side:{-1.,1.}) Bolt(M,{20.89,69.*S,H+3.67*Side},.41);
        }
        Shell(M,{21.41,Y,144.},Axis::Face,64.,3.1,1.6,.45,Enamel,3,.25);
    }
    Shell(M,{21.395,0.,171.},Axis::Face,7.,126.,2.4,.74,Enamel);
    Plaque(M,{19.1,0.,155.},3.8,10.7,1.28,1.,Nickel);
    Tube(M,Enamel,1.07,16,2.45,{{18.33,0.,155.},{13.76,0.,155.},{13.76,0.,145.}});
    // Трещины шпаклёвки следуют от угла проёма.
    const Pen Crack{M,{24.936,-73.,212.}};
    Crack.Line(.19,Flake,{{0.,0.},{-2.,-5.},{-6.4,-6.2},{-7.81,-14.3},{-14.9,-21.1},{-19.,-31.}});
    Crack.Line(.103,Flake,{{-6.4,-6.2},{-9.,-9.},{-15.,-10.5},{-19.,-15.}});
    Shell(M,{24.,154.,108.1},Axis::Face,96.,216.,3.,1.1,Trim);
    Shell(M,{21.15,154.,106.3},Axis::Face,90.,212.,1.78,.55,Ink);
    Shell(M,{19.53,154.,106.4},Axis::Face,88.81,210.5,2.51,.63,Pine);
    for (int I=0;I<7;++I)
        Shell(M,{17.11,119.2+11.59*I,106.5},Axis::Face,10.55,202.,.48,.53,Ocean);
    for (double Z:{60.,162.})
    {
        Plaque(M,{16.72,119.3,Z+45.98-51.},5.9,10.4,1.,1.1,Trim);
        for (double D:{-3.82,3.82}) Bolt(M,{15.72,119.3,Z-5.02+D},.53);
    }
    Tube(M,Steel,1.56,18,4.24,{{16.,119.3,55.},{7.5,119.3,55.},{7.5,119.3,157.},{16.,119.3,157.}});
    Tube(M,Wire,1.76,18,0.,{{7.5,119.3,86.},{7.5,119.3,136.}});
    for (int J=0;J<3;++J)
    {
        const double H=37.+74.*J;
        Tube(M,Bakelite,1.32,14,0.,{{17.,199.,H-7.},{17.,199.,H+7.}});
        Tube(M,Steel,1.442,14,0.,{{17.,199.,H-1.},{17.,199.,H+1.}});
    }
    // Старая панель вызова в утопленной рамке. Три колонки кнопок и
    // затёртая контрольная цифра, изгиб кабель-канала над козырьком.
    Tube(M,Trim,.82,10,4.,{{24.39,94.,146.},{24.39,94.,225.},{24.39,209.,225.}});
    Shell(M,{24.36,94.,138.},Axis::Face,16.,35.,4.19,1.56,Trim,4,.64);
    Plaque(M,{20.26,94.,138.},14.6,33.,.62,.721,Steel);
    for (double S:{-1.,1.}) for (double T:{-1.,1.})
        Bolt(M,{19.66,94.+S*6.115,138.+T*15.15},.57);
    for (int J=0;J<6;++J)
        Plaque(M,{19.65,94.,147.+.73*J},9.86,.37,.109,.167,Felt);
    Plaque(M,{19.68,94.,143.1},11.,4.1,.63,.4,Glass);
    Pen{M,{18.98,94.,143.1}}.Text(U"14",2.53,Scarlet);
    for (int I=0;I<12;++I)
    {
        const double Y=94.+4.*(I%3-1),H=138.1-3.79*(I/3);
        Shell(M,{19.66,Y,H},Axis::Face,3.44,3.21,.36,.64,Ink);
        Shell(M,{19.37,Y,H},Axis::Face,3.09,2.91,.54,.512,I==4 ? Nickel:Trim);
        const char32_t Label[]={U"123456789С0В"[I],0};
        if (I==8)
            Pen{M,{18.783,Y,H}}.Line(.161,Ivory,{{-.4,-.69},{.33,-.2},{.48,.64},{-.43,.64},
                                              {-.49,-.07},{.29,-.07}});
        else Pen{M,{18.781,Y,H}}.Text(Label,1.53,Ivory);
    }
    Disk(M,{19.69,94.,124.24},1.58,.32,Lip);
    Disk(M,{19.41,94.,124.24},1.24,.27,Nickel);
    Disk(M,{19.17,94.,124.24},.84,.15,Felt);
}

inline void Sill(Mesh& M)
{
    Shell(M,{0.,0.,100.8},Axis::Top,160.,50.,4.2,1.4,Enamel,7,.666);
    for (double S:{-1.,1.})
    {
        const double Y=65.*S;
        Tube(M,Ocean,1.1,12,0.,{{23.8,Y,91.},{-16.,Y,99.24}});
        Shell(M,{23.8,Y,99.52},Axis::Face,5.2,2.56,40.62,.61,Ocean);
        Shell(M,{24.89,Y,94.},Axis::Face,6.,13.,1.9,.74,Ocean);
    }
    Noise Pat{93219};
    const Pen Edge{M,{-23.,0.,105.021},true};
    for (int I=0;I<156;++I)
    {
        const double Y=145.*Pat.Next()-72.,X=.63*Pat.Next()-.71,L=.41+2.95*Pat.Next();
        Edge.Line(.076+.22*Pat.Next(),I%4 ? Chalk:Flake,
            {{Y-L,X},{Y-L*.3,X+.15},{Y+.44*L,X+.071},{Y+L,X-.05}});
    }
    // Возле положенных вещей краска исцарапана короткими штрихами.
    for (int I=0;I<177;++I)
    {
        const double Y=137.*Pat.Next()-69.,X=35.*Pat.Next()-20.;
        if ((X<-.45 && std::abs(Y)<19.) || (X<-.53 && Y>18. && Y<44.) || (X>3. && std::abs(Y)<19.)) continue;
        const double L=.39+2.55*Pat.Next();
        Pen{M,{X,Y,105.014},true}.Line(.037+.035*Pat.Next(),I%6 ? Chalk:Flake,
                {{0.,0.},{L*.62,L*.36},{L,L*.54}});
    }
    // Подтёки чайной кружки слева от ключей.
    const Pen Stain{M,{-12.3,-25.5,105.028},true};
    for (int I=0;I<63;++I)
    {
        const double A=I*.1,R=3.68+.092*Pat.Next();
        if (std::cos(3.*A+.4)+std::sin(4.*A)<-.39) continue;
        Stain.Line(.061+.158*Pat.Next(),I%3 ? Flake:Silk,{{R*std::cos(A),R*std::sin(A)},
                  {R*std::cos(A+.102),R*std::sin(A+.102)}});
    }
    // Старые секции радиатора и два окрашенных отвода.
    for (int I=-6;I<=6;++I)
    {
        const double Y=8.*I;
        Shell(M,{16.5,Y,17.},Axis::Top,6.57,13.,64.3,2.56,Chalk,5,.73);
        Shell(M,{11.4,Y,18.},Axis::Top,4.475,5.,62.,1.9,Enamel,5,.94);
    }
    for (double Z:{22.,76.})
        Tube(M,Enamel,2.15,15,5.4,{{24.,-57.,Z},{16.,-57.,Z},{16.,57.,Z},{24.,57.,Z}});
}


// В контрплане за друзьями видны ряды почтовых ящиков. Светлая
// заплатка от клейкой ленты на щитке, заход кабеля и свежая побелка.
inline void Landing(Mesh& M)
{
    const auto Begin=M.Vertices.size();
    Stroke(M,{5.,0.,134.},10.,675.,268.,Chalk);
    Stroke(M,{-.36,0.,53.},.76,675.,106.,Ocean);
    Stroke(M,{-1.,0.,106.},1.28,675.,2.2,Pine);
    Stroke(M,{-1.63,0.,5.9},2.77,675.,11.8,Elm);
    for (int Col=0;Col<3;++Col)
    {
        const double Y=31.62*Col-32.;
        Shell(M,{.1,Y,133.},Axis::Face,31.4,78.,18.,.68,Trim,2);
        for (int I=0;I<4;++I)
        {
            const double Z=104.41+I*19.11;
            Shell(M,{-17.78,Y,Z},Axis::Face,30.43,18.56,1.41,.66,I==Col ? BottleBlue:Ocean,2);
            Stroke(M,{-19.22,Y,Z+4.91},.21,24.6,1.5,Felt);
            Stroke(M,{-19.33,Y,Z+5.8},.72,25.2,.31,Steel);
            Disk(M,{-19.15,Y+11.1,Z-3.7},1.03,.72,Nickel,3);
            Stroke(M,{-19.91,Y+11.1,Z-3.7},.17,.31,1.19,Ink);
            if (I==2 && !Col) Stroke(M,{-19.52,Y,Z+5.9},.13,16.,3.2,Paper);
            Plaque(M,{-19.09,Y-6.9,Z-3.4},6.96,4.16,.18,.17,Ivory,2);
            const int Number=10+Col*4+I;
            const char32_t No[]={char32_t(U'0'+Number/10),char32_t(U'0'+Number%10),0};
            if (Number!=19) Pen{M,{-19.36,Y-6.9,Z-3.4}}.Text(No,2.8,Biro);
        }
    }
    Shell(M,{0.,113.,153.},Axis::Face,47.,62.,6.1,1.18,Steel);
    Plaque(M,{-6.,113.,153.},44.2,59.,1.42,.76,Trim);
    for (int I=0;I<5;++I)
        Stroke(M,{-7.43,113.,131.72+I*1.81},.19,34.,1.,Ink);
    Shell(M,{-7.27,113.,165.},Axis::Face,24.,15.,.63,1.34,Amber);
    Pen{M,{-8.,113.,165.}}.Text(U"220В",5.6,Ink);
    for (double D:{-3.,0.,3.})
        Tube(M,Wire,.92,8,4.,{{-1.,113.+D,181.},{-1.,113.+D,228.-D},{-1.,-333.,228.-D}});
    for (int I=-3;I<=1;++I)
        Stroke(M,{-2.23,I*94.-25.,228.},1.16,2.63,14.2,Steel);
    Yaw(M,Begin,{-285.,0.,0.},180.);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-130.,S*333.,134.},312.,11.,268.,Chalk);
        Stroke(M,{-130.,S*327.,53.},312.,1.22,106.,Ocean);
        Stroke(M,{-130.,S*326.,106.},312.,1.89,2.2,Pine);
        Stroke(M,{-130.,S*325.,5.9},312.,3.,11.8,Elm);
    }
    Stroke(M,{-131.,0.,269.},314.,673.,6.,Enamel);
}

inline void Plant(Mesh& M)
{
    const Point At{-.57,-50.,105.03};
    M.Part(At,Axis::Top,0.,0.,13,{{0.,9.1,-90.,Fired},{.38,9.51,-18.,Clay},
        {1.51,9.87,11.,Clay},{1.88,9.67,62.,Fired},{1.77,7.6,96.,Fired},
        {1.82,6.86,90.,Clay},{14.,8.84,-9.,Clay},{14.34,9.4,-26.,Fired},
        {14.77,9.57,-3.,Clay},{17.02,9.57,1.,Clay},{17.32,9.3,70.,Clay},
        {17.33,8.51,90.,Clay},{16.98,8.19,139.,Fired},{15.4,8.1,162.,Fired},{15.2,7.71,90.,Grain}});
    // Розетка хлорофитума. Каждый лист с продольным желобком и светлой
    // полосой, со своей кривизной, виден и с нижней стороны.
    for (int I=0;I<22;++I)
    {
        const double A=I*2.39996,H=11.+.68*I,L=20.-.55*I;
        const Point Out{std::cos(A),std::sin(A),0.},Side{-Out.Y,Out.X,0.};
        const auto Blade=[&](int J,double Edge)
        {
            const double T=J*.1;
            const double W=(.08+std::sin(.4+2.7*T))*1.42;
            const auto Stem=Plus(Scale(Out,1.95+L*T*T),Scale(Side,Edge*W));
            return Plus(At,Plus(Stem,{0.,0.,14.9+T*H*2.2-1.63*L*T*T+.37*std::abs(Edge)*W}));
        };
        double Last=-1.;
        for (double U:{-.22,.21,1.})
        {
            for (int J=0;J<10;++J)
            {
                const auto A0=Blade(J,Last),A1=Blade(J,U),B0=Blade(J+1,Last),B1=Blade(J+1,U);
                const auto Leaf=std::abs(U)<.215 ? Finish{0x85954b,.66f,.01f}:Moss;
                PosadkaFirst::BoxKey::Detail::Quad(M,A0,B0,B1,A1,Leaf);
                PosadkaFirst::BoxKey::Detail::Quad(M,A0,A1,B1,B0,Leaf);
            }
            Last=U;
        }
    }
}
}

inline Mesh Keys(bool Loan)
{
    using namespace PosadkaStarlet::Room::Craft;
    // Тот же штамп, что на ключе от бокса. Второй виток пружины
    // держит бирку. В мотеле бирка синяя, у героев красный брелок.
    Mesh M=PosadkaFirst::BoxKey::Build();
    Yaw(M,0,{1.54,0.,.325},0.);
    const double X=-1.591,Y=-1.611;
    Tube(M,Nickel,.053,12,.474,{{X,-2.98,.064},{X,-4.36,.064},{.835,-4.36,.064},{.835,-4.36,.786},{X,-4.36,.786},{X,-3.16,.674}});
    Shell(M,{X,Y,0.},Axis::Top,4.09,2.353,.72,.611,Loan ? Detail::BottleBlue:Maroon,6,.141);
    Shell(M,{X,Y,.713},Axis::Top,3.74,2.01,.071,.386,Loan ? Paper:Vermilion,4);
    Pen{M,{X,Y,.818},true}.Text(Loan ? U"07":U"35",1.14,Loan ? Ink:Ivory,Loan ? .15:0.);
    // Фактура шва и заклёпка на торце бирки.
    for (double S:{-1.,1.}) for (int I=0;I<9;++I)
        Stroke(M,{X+.829*S,Y-1.36+.335*I,.791},.044,.156,.024,Loan ? Detail::BottleBlue:Amber);
    Shell(M,{X,Y-1.484,.782},Axis::Top,.477,.477,.079,.2385,Nickel,5);
    Shell(M,{X,Y-1.484,.857},Axis::Top,.254,.254,.021,.127,Ink,4);
    return M;
}

inline Mesh Set()
{
    Mesh M;
    M.Vertices.reserve(71000);
    M.Indices.reserve(237000);
    Detail::Door(M);
    Detail::Landing(M);
    Detail::Sill(M);
    Detail::Receiver(M);
    Detail::Evidence(M);
    Detail::Plant(M);
    return M;
}
}
