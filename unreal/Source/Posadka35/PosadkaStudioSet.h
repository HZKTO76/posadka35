// №51. Радиорубка ДК. Операторы смотрят вдоль +X, сверху текст читается от −X.
// Плашка титров и два движка в локальных координатах, остальное в см UE.
#pragma once
#include "PosadkaContractSet.h"

namespace PosadkaStudio::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;
constexpr Finish Cream{0xece1c3,.76f,.001f},Bank{0x041021,.77f,.001f},Carmine{0x890900,.67f,.001f},
    Cobalt{0x0c3470,.4f,.056f},Ice{0x79ffe6,.31f,.03f},Lemon{0xffc353,.22f,.033f},
    Dial{0xffd890,.57f,.003f},Foil{0x828f89,.48f,.47f},Aquamarine{0x0b3439,.45f,.18f},
    Birch{0x81472a,.37f,.013f},Leather{0x200d08,.63f,.005f},Oxide{0x3f1809,.62f,.014f},
    Russet{0x4d0e0a,.89f,.001f},Wall{0x737869,.98f,.001f},Weave{0x243334,.98f,.001f},
    Frost{0xd0f6fa,.22f,.004f},Rose{0xff2414,.27f,.013f},WarmWhite{0xfff4d5,.44f,.006f};

inline void Crosshead(Mesh& M,Point P)
{
    M.Part(P,Axis::Top,0.,0.,4,{{0.,.29,-14.,Trim},{.065,.28,25.,Steel},{.104,.21,73.,Nickel}});
    const Pen Draw{M,Plus(P,{0.,0.,.109}),true};
    Draw.Line(.059,Ebony,{{-.16,-.044},{.16,.044}});
    Draw.Line(.062,Ebony,{{-.044,.16},{.044,-.16}});
}
}

inline Mesh Credits(bool Both)
{
    using namespace Detail;
    Mesh M;
    // Лист эфирной папки с двумя отверстиями под кольца, печать в две краски.
    Shell(M,{},Axis::Top,30.,20.,.082,.34,Aquamarine,3,.021);
    Shell(M,{0.,.12,.08},Axis::Top,29.42,19.59,.067,.17,Cream,3,.017);
    for (double X:{-4.,4.})
        M.Part({X,-13.64,.147},Axis::Top,0.,0.,5,{{0.,.43,0.,Paper},{.015,.34,73.,Aquamarine}});
    constexpr double Z=.16;
    const Pen Frame{M,{0.,.46,Z},true};
    Frame.Line(.077,Bank,{{-13.,-8.89},{-13.,8.89},{13.,8.89},{13.,-8.89},{-13.04,-8.89}});
    for (double S:{-1.,1.})
    {
        Frame.Line(.11,Carmine,{{-13.,S*5.88},{13.,S*5.88}});
        Pen{M,{7.44,.46+10.36*S,Z},true}.Star(.65,Carmine);
    }
    Type(M,{7.44,.46,Z},U"ТИТРЫ",1.62,Carmine);
    Type(M,{-7.41,.46,Z},U"ДК  ХАРОВСК",1.24,Bank);
    if (Both)
    {
        Type(M,{2.83,.46,Z},U"БПАН",3.15,Carmine);
        Frame.Line(.26,Bank,{{-.77,.18},{.77,.18}});
        Frame.Line(.26,Bank,{{0.,-.58},{0.,.94}});
    }
    Type(M,{Both ? -2.69:0.,.46,Z},U"ЦАРЁВ",Both ? 3.04:4.37,Bank);
    return M;
}

inline Mesh Slider()
{
    using namespace Detail;
    Mesh M;
    // Ось, юбка, молочная клавиша со вставкой и нескользящими рёбрами.
    Stroke(M,{0.,0.,.31},1.42,.52,.62,Steel);
    Shell(M,{0.,0.,.49},Axis::Top,4.79,3.52,.52,.36,Rubber,4,.14);
    Shell(M,{0.,0.,.88},Axis::Top,5.,3.6,1.73,.46,Porcelain,6,.32);
    Shell(M,{0.,0.,2.59},Axis::Top,4.6,.48,.21,.21,Record,4,.061);
    for (double S:{-1.,1.}) for (int J=0;J<3;++J)
        Tube(M,Cream,.10,10,0.,{{S*(.56+.33*J),-2.13,2.61},{S*(.56+.33*J),2.13,2.61}});
    return M;
}

namespace Detail
{
inline void Trestles(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double Y=S*79.;
        Tube(M,Panel,2.46,12,8.,{{46.,Y,1.2},{46.,Y,91.},{100.,Y,91.},{100.,Y,1.2}});
        for (double X:{46.,100.})
            M.Part({X,Y,0.},Axis::Top,0.,0.,5,{{0.,2.93,-73.,Rubber},{.77,3.,0.,Rubber},
                {2.7,2.99,0.,Trim},{3.02,2.46,47.,Steel}});
        Stroke(M,{73.,Y,94.},65.,9.,2.,Panel);
        Stroke(M,{73.,Y,24.},54.,4.,6.,Trim);
    }
    Tube(M,Steel,2.25,12,0.,{{52.,-79.,24.},{52.,79.,24.}});
    Stroke(M,{100.,0.,74.},4.6,158.,38.,Elm);
    for (int I=-15;I<=15;++I) Stroke(M,{102.9,I*5.,73.},1.61,4.46,33.,I%3 ? Ash:Grain);
    Shell(M,{73.,0.,95.},Axis::Top,180.,78.,4.91,2.8,Elm,5,.65);
    Shell(M,{73.,0.,97.43},Axis::Top,180.,78.,.38,2.81,Brass,4,.10);
    Noise GrainNoise{5101};
    Drapery(M,80,39,[](double U,double V)
    {
        const double X=(V-.5)*77.17,D=std::max(0.,std::abs(X)-36.);
        return Point{73.+X,(U-.5)*2.*(87.+std::sqrt(6.76-D*D)),100.};
    },[&](double U,double V)
    {
        const double Swirl=1.87*std::sin(17.*U+6.*V);
        auto F=Birch;
        F.Rough=float(.47-.11*std::sin(U*Pi)+.057*GrainNoise.Next());
        return Shade(F,.82+.12*std::cos(83.*V+Swirl)+.10*std::sin(V*32.+U*7.)+.14*GrainNoise.Next());
    });
    for (int I=0;I<61;++I)
    {
        const auto X=43.+62.*GrainNoise.Next(),Y=(I%2 ? -1.:1.)*(73.+12.*GrainNoise.Next());
        Pen{M,{X,Y,100.012},true}.Line(.053,I%4 ? Ash:Scratch,{{-2.,0.},{1.,.09},{3.1,.03}});
    }
}

inline void Channel(Mesh& M,double S)
{
    const double Y=S*18.;
    // Накладка с щелью, гравировка в децибелах и стёртая дорожка около нуля.
    Plaque(M,{54.,Y,100.88},1.32,17.3,.155,.64,Steel,5,Axis::Top);
    Plaque(M,{54.,Y,101.01},.82,16.16,.051,.4,Felt,5,Axis::Top);
    for (double D:{-1.,1.})
    {
        const Pen ScaleMarks{M,{54.,Y+D*3.25,101.015},true};
        for (int I=-10;I<=10;++I)
        {
            const bool Major=I%5==0;
            ScaleMarks.Line(Major ? .127:.065,I>5 ? Record:Bank,
                {{0.,.7*I},{D*(Major ? 1.54:.69),.7*I}});
        }
        for (double X:{41.32,65.64}) Crosshead(M,{X,Y+D*12.73,101.});
        Crosshead(M,{54.,Y+D*12.73,101.});
        for (int I=0;I<8;++I)
        {
            const double U=1.+.16*I;
            Pen{M,{54.,Y,101.012},true}.Line(.044,I%3 ? Nickel:Trim,
                {{D*U,-3.+std::cos(I)},{D*(U+.05),1.},{D*U,4.+std::sin(I)}});
        }
    }
    for (int I=0;I<5;++I)
    {
        constexpr std::u32string_view Marks[]{U"60",U"20",U"6",U"0",U"3"};
        const double X=47.+3.5*I;
        Type(M,{X,Y+6.61,101.017},Marks[I],1.05,I==4 ? Record:Bank);
        if (I==3) continue;
        Pen{M,{X,Y+5.24,101.017},true}.Line(.109,Bank,{{-.34,0.},{.34,0.}});
        if (I==4) Pen{M,{X,Y+5.24,101.017},true}.Line(.109,Bank,{{0.,-.34},{0.,.34}});
    }
    Shell(M,{42.31,Y,101.},Axis::Top,16.,3.61,.076,.13,Cream,2,.018);
    Type(M,{42.31,Y,101.092},S<0. ? U"ЦАРЁВ":U"УТЮГ",2.,Bank);
    for (double D:{-1.,1.})
        Pen{M,{42.31,Y+6.72*D,101.09},true}.Line(.27,S<0. ? Cobalt:Carmine,{{0.,-1.53},{0.,1.53}});
    // Гнездо индикации уровня с отдельными рассеивателями.
    Plaque(M,{54.,Y-8.,101.},3.16,17.21,.18,.39,Bakelite,3,Axis::Top);
    for (int I=0;I<17;++I)
        Stroke(M,{46.6+I*.92,Y-8.,101.19},.67,2.37,.08,I>12 ? Maroon:I>9 ? Amber:I>7 ? Lemon:Ice);
    Type(M,{64.17,Y,101.018},S<0. ? U"01":U"02",1.55,Bank);
}

inline void DialKnob(Mesh& M,double X,double Y,double A,Finish F)
{
    M.Part({X,Y,101.},Axis::Top,0.,0.,7,{{0.,2.17,-62.,Steel},{.21,2.21,-8.,Steel},
        {.29,1.96,72.,Trim},{.38,1.75,84.,Rubber},{.67,1.83,-11.,Bakelite},
        {2.67,1.81,5.,Bakelite},{2.92,1.65,32.,F},{3.03,1.41,74.,F}});
    const Pen Arrow{M,{X,Y,104.05},true};
    Arrow.Line(.21,Cream,{{.4*std::sin(A),.4*std::cos(A)},{1.49*std::sin(A),1.49*std::cos(A)}});
    for (int I=-5;I<=5;++I)
    {
        const double B=I*.47,R=I%5 ? 2.91:3.27;
        Pen{M,{X,Y,101.018},true}.Line(I%5 ? .083:.145,Bank,
            {{2.57*std::sin(B),2.57*std::cos(B)},{R*std::sin(B),R*std::cos(B)}});
    }
}

inline void Meter(Mesh& M,double Y)
{
    // Стрелочный индикатор с сектором перегрузки и вынесенной осью стрелки.
    Shell(M,{89.,Y,110.},Axis::Face,20.8,13.41,1.51,1.04,Trim,4,.32);
    Plaque(M,{87.6,Y,110.},19.77,12.5,.61,.81,Ebony);
    Plaque(M,{87.08,Y,110.7},18.25,9.21,.26,.36,Dial);
    const Pen Face{M,{86.79,Y,105.67}};
    for (int I=-14;I<=14;++I)
    {
        const double A=.059*I,R=I%4 ? 8.6:7.85;
        Face.Line(I%4 ? .082:.16,I>6 ? Record:Bank,{{R*std::sin(A),R*std::cos(A)},
            {9.18*std::sin(A),9.18*std::cos(A)}});
    }
    Type(M,{86.76,Y+3.,111.1},U"0",1.1,Record,false);
    Face.Line(.135,Bank,{{0.,0.},{Y<0. ? -3.45:1.64,8.6}});
    Disk(M,{86.72,Y,105.71},.93,.49,Panel,5);
    Disk(M,{86.29,Y,105.71},.41,.19,Steel,4);
}

inline void Console(Mesh& M)
{
    Shell(M,{73.5,0.,100.},Axis::Top,70.,69.,.88,1.22,Panel,5,.22);
    Shell(M,{73.5,0.,100.79},Axis::Top,67.,68.,.21,.81,Foil,4,.066);
    for (double S:{-1.,1.})
    {
        Shell(M,{73.5,S*34.29,100.},Axis::Top,1.88,69.1,2.26,.85,Lacquer,4,.32);
        Channel(M,S);
        for (int I=0;I<3;++I) for (int J=0;J<2;++J)
            DialKnob(M,70.+J*9.,S*(12.+I*8.),1.59*std::cos(7.*I+2.3*J+S),J ? Aquamarine:Record);
    }
    Shell(M,{98.5,0.,101.},Axis::Top,66.64,20.,18.,.78,Aquamarine,4,.47);
    for (double S:{-1.,1.})
    {
        Meter(M,17.*S);
        for (int I=0;I<18;++I)
            Stroke(M,{98.,S*(5.+1.37*I),119.01},11.7,.64,.073,Ebony);
        for (double X:{91.,106.}) Crosshead(M,{X,S*30.,119.});
        for (int J=0;J<3;++J)
            Disk(M,{88.6,S*30.,105.+J*4.6},1.11,.83,J==2 ? Rose:J ? Lemon:Ice,5);
    }
    Type(M,{88.4,0.,110.},U"ДК",3.85,Cream,false);
    // Переговорная линия с дисплеем, решёткой и клавишей вызова.
    Shell(M,{76.,0.,101.},Axis::Top,14.,17.,.46,.62,Panel,3,.17);
    Plaque(M,{77.,0.,101.44},12.66,5.66,.14,.38,Glass,3,Axis::Top);
    Type(M,{77.,0.,101.60},U"ВИКА",2.32,Ice);
    for (int I=-5;I<=5;++I) Stroke(M,{82.,double(I),101.46},2.53,.54,.06,Ebony);
    Shell(M,{70.82,0.,101.45},Axis::Top,10.1,3.71,.92,.48,Record,4,.18);
    Type(M,{70.82,0.,102.39},U"СВЯЗЬ",1.57,Cream);
    Pen{M,{53.,0.,101.012},true}.Line(.24,Trim,{{0.,-11.},{0.,11.}});
}

inline void Cassette(Mesh& M)
{
    // Кассета МК с открытым окном ленты, двумя зубчатыми ступицами и бумажной этикеткой.
    const auto Start=M.Vertices.size();
    Shell(M,{},Axis::Top,10.02,6.37,1.21,.42,Bakelite,4,.12);
    Plaque(M,{.43,0.,1.20},9.56,4.83,.059,.28,Cream,4,Axis::Top);
    Plaque(M,{-.11,0.,1.24},6.71,2.09,.058,.72,Glass,4,Axis::Top);
    for (double S:{-1.,1.})
    {
        M.Part({-.11,S*2.13,1.296},Axis::Top,0.,0.,6,{{0.,.78,-38.,Steel},{.08,.73,36.,Ivory},
            {.092,.6,87.,Porcelain},{.026,.57,152.,Rubber}});
        for (int I=0;I<6;++I)
        {
            const double A=Pi*I/3.;
            Pen{M,{-.11,S*2.13,1.393},true}.Line(.15,Cream,
                {{.37*std::sin(A),.37*std::cos(A)},{.63*std::sin(A),.63*std::cos(A)}});
        }
        for (double D:{-1.,1.}) Crosshead(M,{2.72*D,S*4.49,1.207});
        Stroke(M,{-.11,S*.87,1.31},1.12,.61,.026,Oxide);
    }
    Type(M,{1.92,0.,1.27},U"БПАН  35",.84,Carmine);
    Shell(M,{-2.54,0.,1.18},Axis::Top,6.66,1.2,.24,.26,Panel);
    Yaw(M,Start,{56.,-54.,100.},-19.);
}
}

inline Mesh Desk()
{
    Mesh M;
    Detail::Trestles(M);
    Detail::Console(M);
    Detail::Cassette(M);
    return M;
}

namespace Detail
{
inline void OnAir(Mesh& M)
{
    // Пожелтевший рассеиватель под красным оргстеклом, литой кант, ввод проводки.
    Shell(M,{220.,0.,224.},Axis::Face,96.,30.,6.88,2.84,Panel,5,.53);
    Plaque(M,{213.25,0.,224.},94.,28.,.93,2.3,Nickel);
    Plaque(M,{212.43,0.,224.},92.,26.52,.37,2.,Record);
    Drapery(M,32,12,[](double U,double V){return Point{212.04,88.*(U-.5),224.+24.5*(V-.5)};},
        [](double U,double V){return Shade(Rose,.74+.41*std::sin(U*Pi)*std::sin(V*Pi));});
    // Буква Э дополняет набор «Рубеж».
    const Pen Sign{M,{212.,-26.,224.}};
    Sign.Line(2.54,WarmWhite,{{-5.6,5.43},{-3.26,8.1},{2.92,8.1},{5.14,5.46},{5.14,-5.46},
        {2.92,-8.1},{-3.26,-8.1},{-5.6,-5.43}});
    Sign.Line(2.54,WarmWhite,{{-2.44,0.},{5.14,0.}});
    Type(M,{212.,8.51,224.},U"ФИР",16.9,WarmWhite,false);
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
        Disk(M,{212.11,42.*S,224.+D*10.},.71,.42,Trim,3);
    Tube(M,Wire,.88,8,3.,{{215.,0.,238.},{215.,0.,267.},{217.,61.,267.},{217.,61.,307.}});
}

inline void Monitor(Mesh& M,double Y)
{
    // Фанерный корпус, кольцо подвеса, конус с пылезащитным колпачком,
    // два слоя проволоки, ВЧ-головка и передний фазоинвертор.
    Shell(M,{220.,Y,160.},Axis::Face,43.,70.,29.,1.85,Elm,4,.71);
    Plaque(M,{191.21,Y,160.},40.,67.,1.44,1.41,Panel);
    const Point Woofer{189.84,Y,151.};
    M.Part(Woofer,Axis::Face,0.,0.,12,{{0.,16.,-82.,Rubber},{.34,16.25,-29.,Trim},
        {1.18,16.23,2.,Steel},{1.43,15.92,55.,Nickel},{1.42,14.83,97.,Steel},
        {.53,14.42,171.,Ebony},{.92,13.68,59.,Foam},{.95,13.2,91.,Foam},
        {.39,12.46,119.,Rubber},{.27,4.81,91.,Foam},{.74,4.,56.,Lip},{1.04,2.,83.,Ebony}});
    for (int I=-16;I<=16;++I)
    {
        const double T=.89*I,H=std::sqrt(14.8*14.8-T*T);
        Tube(M,Wire,.089,5,0.,{{188.71,Y+T,151.-H},{188.71,Y+T,151.+H}});
        Tube(M,Lip,.093,5,0.,{{188.52,Y-H,151.+T},{188.52,Y+H,151.+T}});
    }
    Disk(M,{189.83,Y-5.,180.},8.88,.91,Trim);
    Disk(M,{189.,Y-5.,180.},7.71,.54,Ebony);
    M.Part({188.5,Y-5.,180.},Axis::Face,0.,0.,8,{{0.,4.23,-22.,Steel},{.88,3.71,52.,Nickel},
        {1.63,2.,79.,Trim},{1.73,.8,88.,Steel}});
    Disk(M,{189.83,Y+11.,180.},5.61,1.12,Trim);
    Disk(M,{188.73,Y+11.,180.},4.79,.14,Felt);
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
        Disk(M,{189.82,Y+S*17.,160.+D*30.},.61,.43,Nickel,3);
    Type(M,{189.69,Y,130.},U"ВОЛНА  35",2.68,Cream,false);
    Tube(M,Rubber,.71,8,4.,{{205.,Y,125.},{207.,Y,104.},{216.,Y+14.,87.},{218.,Y+14.,8.}});
}

inline void Booth(Mesh& M)
{
    // Аппаратная за двойной рамой. Центр стекла оставлен прозрачным,
    // косые блики вынесены к краю, за ними видны сукно и микрофон.
    Stroke(M,{225.,0.,52.},10.,480.,104.,Weave);
    Stroke(M,{225.,0.,255.},10.,480.,106.,Wall);
    for (double S:{-1.,1.})
    {
        Stroke(M,{225.,173.*S,153.},10.,134.,98.,Wall);
        Stroke(M,{284.,S*111.,153.},111.,10.,100.,Weave);
        Stroke(M,{284.,0.,153.+S*54.},111.,212.,10.,Elm);
        for (double X:{221.,229.})
        {
            Stroke(M,{X,S*105.,153.},7.,6.,98.,Grain);
            Stroke(M,{X,0.,153.+S*48.},7.,213.,5.,Ash);
            Stroke(M,{X-1.,S*101.,153.},2.,2.3,91.,Trim);
        }
        Pen{M,{219.,S*84.,166.}}.Line(1.06,Seam,{{-8.,8.},{11.,21.}});
        Pen{M,{219.,S*83.,161.}}.Line(.46,Sheet,{{-7.,8.},{9.,19.}});
        Monitor(M,143.*S);
    }
    Shell(M,{218.,0.,99.},Axis::Top,224.,19.,5.,1.43,Birch,3,.45);
    Stroke(M,{342.,0.,153.},8.,220.,100.,Maroon);
    Drapery(M,112,12,[](double U,double V)
    {
        const double Fold=U*Pi*26.+1.4*std::sin(7.*U+V);
        return Point{326.+6.*std::cos(Fold)+1.76*std::sin(2.*Fold),209.*(U-.5),102.+V*103.};
    },[](double U,double V){return Shade(Russet,.76+.24*std::cos(26.*Pi*U+V));});
    Shell(M,{304.,0.,157.},Axis::Face,110.,42.,4.,2.41,Aquamarine,4,.64);
    Plaque(M,{300.09,0.,157.},108.,40.,.68,1.69,Brass);
    Plaque(M,{299.54,0.,157.},106.,38.,.68,1.3,Weave);
    Type(M,{298.81,0.,165.},U"РАДИО  ДК",9.32,Dial,false);
    Type(M,{298.81,0.,149.},U"ХАРОВСК",12.11,Cream,false);
    for (double S:{-1.,1.})
        Tube(M,Brass,.64,8,0.,{{302.,S*46.,177.},{302.,S*46.,203.}});
    M.Part({261.,-61.,104.},Axis::Top,0.,0.,8,{{0.,12.,-82.,Rubber},{2.,12.,3.,Ebony},
        {3.61,6.,72.,Panel},{4.,2.,83.,Trim},{38.,2.,0.,Steel},{39.,2.31,-32.,Nickel},
        {42.,2.,12.,Trim},{42.11,1.41,76.,Trim},{54.,1.41,0.,Steel},{55.,1.,51.,Trim}});
    Tube(M,Trim,.73,10,2.6,{{261.,-67.,168.},{261.,-67.,158.},{261.,-55.,158.},{261.,-55.,168.}});
    M.Part({261.,-61.,168.},Axis::Face,0.,0.,9,{{-8.,3.78,-82.,Steel},{-7.31,4.03,-11.,Nickel},
        {5.,4.46,-3.,Panel},{6.,4.72,-12.,Steel},{6.8,4.73,4.,Steel},{7.72,4.52,31.,Trim},
        {8.44,3.7,60.,Wire},{8.67,1.77,79.,Wire}});
    for (int I=-6;I<=6;++I)
    {
        const double Offset=.53*I,R=std::sqrt(14.-Offset*Offset);
        Tube(M,Nickel,.096,6,0.,{{252.46,-61.-R,168.+Offset},{252.46,-61.+R,168.+Offset}});
    }
    Tube(M,Rubber,.37,7,6.,{{269.,-61.,168.},{277.,-61.,168.},{277.,-61.,104.5},{330.,-50.,104.5}});
}

inline void Interior(Mesh& M)
{
    Noise G{5135};
    Stroke(M,{90.,0.,-4.},620.,480.,7.6,Leather);
    for (int J=0;J<24;++J) for (int I=0;I<7;++I)
    {
        const double X=-220.-(J%2 ? 52.:0.)+103.*I;
        const double A=std::max(-220.,X),B=std::min(400.,X+103.);
        Stroke(M,{(A+B)*.5,J*20.-230.,-.6},B-A-.23,19.84,1.2,Shade(Birch,.43+.37*G.Next()));
    }
    Stroke(M,{90.,0.,312.},620.,480.,8.,Wall);
    Stroke(M,{405.,0.,154.},10.,480.,308.,Weave);
    for (double S:{-1.,1.})
    {
        Stroke(M,{90.,244.*S,154.},620.,8.,308.,Weave);
        for (int J=0;J<10;++J)
        {
            const double X=-189.+J*62.;
            // Секции деревянного рассеивателя чередуются со звукопоглощающими панелями.
            if (J%3==0) for (int I=-4;I<=4;++I)
            {
                const double D=4.+9.*G.Next();
                Stroke(M,{X+6.75*I,S*(240.-D*.5),165.},5.41,D,174.,Shade(Birch,.5+.48*G.Next()));
            }
            else
            {
                const auto Start=M.Vertices.size();
                Shell(M,{},Axis::Face,59.,174.,7.45,2.26,J%2 ? Seam:Wall,3,1.3);
                Yaw(M,Start,{X,240.*S,165.},90.*S);
            }
            Stroke(M,{X,238.*S,37.},61.4,5.,74.,J%2 ? Grain:Elm);
        }
        for (double H:{8.,75.,256.,296.}) Stroke(M,{90.,234.*S,H},620.,13.,6.,Ash);
        // Люминесцентные плафоны с парой трубок и поперечными ламелями.
        for (double X:{9.,101.}) Tube(M,Trim,.54,7,0.,{{X,S*74.,283.},{X,S*74.,308.}});
        Shell(M,{55.,S*74.,276.},Axis::Top,31.,124.,7.,1.42,Seam,3,.74);
        for (double D:{-1.,1.})
        {
            const double Y=S*74.+D*7.;
            Tube(M,Frost,1.86,14,0.,{{-4.,Y,274.},{114.,Y,274.}});
            Stroke(M,{55.,S*74.+D*15.,274.},124.,1.2,5.,Steel);
            Stroke(M,{55.+D*60.,S*74.,274.},2.43,31.,5.,Steel);
        }
        for (int J=-6;J<=6;++J) Stroke(M,{55.+J*9.,S*74.,271.8},.54,30.,.58,Nickel);
    }
    Shell(M,{400.,0.,111.},Axis::Face,106.,222.,8.,2.4,Elm);
    Plaque(M,{392.22,0.,113.},96.,211.,1.14,1.6,Aquamarine);
    Plaque(M,{391.2,0.,168.},64.,17.,.8,1.31,Brass);
    Type(M,{390.29,0.,168.},U"АППАРАТНАЯ",5.81,Bank,false);
    Tube(M,Nickel,1.4,9,3.8,{{391.,36.,101.},{384.,36.,101.},{384.,20.,101.}});
}
}

inline Mesh Room()
{
    Mesh M;
    Detail::Interior(M);
    const auto K=M.Vertices.size();
    Detail::Booth(M);
    Detail::OnAir(M);
    // Лицевая сторона короба смотрит в радиорубку, вдоль +X.
    Detail::Yaw(M,K,{},180.);
    return M;
}
}
