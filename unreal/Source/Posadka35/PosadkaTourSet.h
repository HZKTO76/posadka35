// №62. Съёмочный стол «Севера», сантиметры UE. Вся мелкая печать
// и экран набраны геометрией, MI_1 берёт шероховатость и металл из UV.
#pragma once
#include "PosadkaTourProps.h"
#include "PosadkaSuiteSet.h"

namespace PosadkaTour::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
namespace Hotel=PosadkaSuite::Set::Detail;

constexpr Finish Chalk{0xf0ddbc,.74f,.001f},Carbon{0x091119,.76f,.003f},
    Petrol{0x053944,.48f,.02f},Copper{0xe98839,.41f,.03f},Mint{0x6ad8ca,.48f,.01f},
    PrintRed{0xa70b02,.69f,.003f},Pale{0xe3dece,.79f,.001f},Blue{0x11306a,.82f,.001f},
    Grey{0x838578,.59f,.004f},Linen{0xd5c298,.96f,.001f},SteelBlue{0x223d48,.34f,.23f},
    Sky{0xc5dae1,.22f,.04f},Fir{0x354b3b,.89f,.003f},Tea{0x542208,.13f,.001f},
    PorcelainWhite{0xe5dbc6,.24f,.01f},Croissant{0xb05615,.74f,.002f};

// Телефон показывает не ролик, а миниатюру из трёх кадров. Блик на
// молдинге «тройки» и поднятая рука во дворе дают разные ориентиры.
inline Mesh Evidence(bool Reel,bool Yard)
{
    Mesh M;
    Shell(M,{},Axis::Top,7.35,14.7,.73,1.03,Hotel::Brushed,8,.206);
    Plaque(M,{0.,0.,.68},7.24,14.51,.216,.97,Glass,9,Axis::Top);
    Plaque(M,{0.,0.,.88},6.93,13.35,.02,.83,Carbon,9,Axis::Top);
    Plaque(M,{6.91,0.,.892},1.61,.144,.026,.064,Steel,5,Axis::Top);
    for (double X:{1.55,3.17}) Shell(M,{X,-3.674,.36},Axis::Face,.16,.36,.048,.058,Bakelite);
    for (double S:{-1.,1.}) for (int I=0;I<6;++I)
        Disk(M,{-7.317,S*(1.21+.289*I),.391},.077,.041,Rubber,3);
    const Pen Draw{M,{0.,0.,.914},true};
    Draw.Line(.091,Pale,{{-.9,-6.22},{.9,-6.22}});
    Type(M,{-3.38,0.,.914},U"ВИКА",.53,Mint);
    Type(M,{5.13,0.,.914},U"КАДР 3",.91,Pale);
    for (int I=-1;I<=1;++I)
    {
        const auto F=I!=1 ? Grey:Reel ? Mint:PrintRed;
        Plaque(M,{-4.73,1.96*I,.895},1.64,1.2,.024,.14,F,4,Axis::Top);
        const char32_t K=char32_t(U'2'+I);
        Type(M,{-4.73,1.96*I,.927},std::u32string_view(&K,1),.68,Carbon);
    }
    if (!Reel)
    {
        Type(M,{2.21,0.,.912},U"НЕТ",1.31,Copper);
        for (int I=-2;I<=2;++I)
            Draw.Line(.109,Grey,{{1.04*I-.32,-1.95},{1.04*I+.32,-1.95}});
        return M;
    }
    Plaque(M,{.77,0.,.899},6.19,5.68,.011,.14,Sky,4,Axis::Top);
    Plaque(M,{-1.12,0.,.91},6.19,1.93,.01,.09,Grey,3,Axis::Top);
    if (Yard)
    {
        Plaque(M,{.73,-1.68,.915},1.18,1.45,.011,.59,Croissant,5,Axis::Top);
        Plaque(M,{-1.07,-1.68,.922},2.32,2.06,.011,.76,Petrol,5,Axis::Top);
        Pen{M,{0.,0.,.933},true}.Line(.61,Petrol,{{-1.27,-.84},{-.23,.27},{-.5,1.78}});
        Plaque(M,{2.06,-.54,.92},.56,.86,.014,.26,Croissant,5,Axis::Top);
    }
    else
    {
        Plaque(M,{.35,0.,.918},6.19,4.83,.012,.39,SteelBlue,5,Axis::Top);
        Pen{M,{0.,0.,.935},true}.Line(.39,Sky,{{-2.9,-1.33},{2.94,-1.82}});
        Pen{M,{0.,0.,.936},true}.Line(.17,Mint,{{-2.83,2.34},{2.74,1.94}});
        Pen{M,{0.,0.,.937},true}.Line(.64,Hotel::Dove,{{-1.65,-.84},{-1.18,1.83}});
    }
    const double Y=Yard ? 1.69:.91;
    Plaque(M,{.84,Y,.938},2.49,3.48,.012,.04,Carbon,3,Axis::Top);
    Type(M,{1.42,Y,.958},U"17",.95,Copper);
    Type(M,{.12,Y,.958},U"ДК",.86,Mint);
    return M;
}

inline Mesh Flyer()
{
    Mesh M;
    Shell(M,{},Axis::Top,23.,28.,.08,.167,Carbon,4,.022);
    const Pen Inked{M,{0.,0.,.089},true};
    for (double S:{-1.,1.})
        for (int I=0;I<6;++I)
        {
            const double X=8.41+.79*I,Y=S*(8.67+.25*I);
            Inked.Line(.37,I%2 ? Mint:Copper,{{Y-.32,X},{Y+.32,X}});
        }
    Type(M,{10.6,0.,.089},U"ТУР  35",2.03,Copper);
    Type(M,{5.97,0.,.089},U"ЦАРЁВ",3.92,Chalk);
    Inked.Line(.13,Hotel::Brushed,{{-10.45,2.98},{10.45,2.98}});
    Type(M,{.31,0.,.089},U"17 МАЯ",2.87,Mint);
    Type(M,{-3.71,0.,.089},U"ДК  20 00",2.21,Chalk);
    for (double Z:{-4.23,-3.13}) Inked.Line(.39,Chalk,{{4.12,Z},{4.36,Z}});
    Type(M,{-7.47,0.,.089},U"ХАРОВСК",1.41,Copper);
    Noise G{612u};
    for (int I=0;I<61;++I)
    {
        const double L=.08+.784*G.Next(),Y=.329*(I-30);
        Inked.Line(.147,Mint,{{Y,-11.37-L},{Y,-11.37+L}});
    }
    return M;
}

inline Mesh Register()
{
    Mesh M;
    Shell(M,{},Axis::Top,26.,30.,.08,.21,Pale,4,.021);
    const Pen P{M,{0.,0.,.092},true};
    Type(M,{12.54,0.,.093},U"ДК    17 МАЯ",1.49,Petrol);
    P.Line(.11,Petrol,{{-11.5,10.83},{11.5,10.83}});
    Type(M,{8.48,-5.,.093},U"МЕСТ",1.78,Carbon);
    Type(M,{8.48,6.,.093},U"240",2.22,Carbon);
    for (int I=0;I<2;++I)
    {
        const double X=3.23-I*4.42;
        Type(M,{X,-5.37,.093},I ? U"СОКОЛОВ":U"ВОРОНОВ",1.61,Blue);
        Type(M,{X,4.61,.093},U"120",1.92,Blue);
    }
    for (double X:{5.41,.93,-3.56}) P.Line(.068,Grey,{{-11.5,X},{7.,X}});
    P.Line(.08,Grey,{{1.31,5.41},{1.31,-3.56}});
    Type(M,{-6.58,-5.39,.093},U"ПРОШЛО",1.92,Carbon);
    Type(M,{-6.58,4.61,.093},U"0",3.14,PrintRed);
    P.Line(.186,PrintRed,{{3.74,-9.06},{8.18,-9.06}});
    Type(M,{-12.61,0.,.093},U"ХАРОВСК",1.37,Petrol);
    return M;
}

// Наклейки над обеими фамилиями, колонка продаж остаётся видна.
inline Mesh Labels()
{
    Mesh M;
    constexpr Finish Paper{0xadbfb0,.81f,.001f};
    for (int I=0;I<2;++I)
    {
        const double X=3.23-I*4.42;
        Shell(M,{X,-5.37,.08},Axis::Top,12.12,3.33,.095,.061,Paper,4,.024);
        Type(M,{X,-5.37,.189},I ? U"БРОНЬ 2":U"БРОНЬ 1",1.55,Carbon);
    }
    return M;
}

inline Mesh Ticket(bool Second)
{
    Mesh M;
    Shell(M,{},Axis::Top,13.,6.,.08,.21,Second ? Chalk:Pale,4,.021);
    const Pen P{M,{0.,0.,.09},true};
    for (int I=0;I<10;++I)
        P.Line(.064,Grey,{{3.14,-2.83+I*.58},{3.14,-2.54+I*.58}});
    Type(M,{.08,4.8,.092},Second ? U"02":U"01",1.22,Blue);
    Type(M,{1.89,-1.64,.092},U"ДК  17 МАЯ",.76,Petrol);
    Type(M,{-1.94,-1.64,.092},U"ЦАРЁВ",.83,Petrol);
    return M;
}

inline Mesh Seal()
{
    Mesh M;
    const Pen P{M,{0.,0.,.031},true};
    P.Line(.079,PrintRed,{{-2.52,-.98},{-2.52,.98},{2.52,.98},{2.52,-.98},{-2.52,-.98}});
    Type(M,{0.,0.,.03},U"ВХОД",1.12,PrintRed);
    return M;
}


// Стойки из латуни остаются на столе, каретка с двумя втулками
// проходит по ним 30 мм. Просвет спереди оставляет видимым номер билета.
inline void Rails(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double Y=62.+S*7.29;
        Shell(M,{50.,Y,74.},Axis::Top,1.45,6.92,.44,.46,SteelBlue,5,.18);
        M.Part({50.,Y,74.44},Axis::Top,0.,0.,5,
               {{0.,.53,-78.,Brass},{.23,.56,0.,Brass},{.55,.26,65.,Dull},
                {7.31,.26,0.,Nickel},{7.52,.35,-16.,Gilt},{7.71,.35,84.,Brass}});
        for (double X:{47.5,52.5}) Shell(M,{X,Y,74.44},Axis::Top,.61,.61,.12,.305,Brass);
    }
}

inline Mesh Plunger()
{
    Mesh M;
    Shell(M,{},Axis::Top,5.52,2.42,.4,.32,PrintRed,5,.088);
    Shell(M,{0.,0.,.39},Axis::Top,5.89,2.83,.87,.48,Rubber,6,.16);
    Shell(M,{0.,0.,1.25},Axis::Top,6.21,3.18,1.64,.49,SteelBlue,6,.18);
    Shell(M,{0.,0.,2.2},Axis::Top,14.6,1.21,.66,.43,SteelBlue,4,.2);
    for (double Y:{-7.29,7.29})
        M.Part({0.,Y,1.58},Axis::Top,0.,0.,5,
               {{0.,.58,-70.,Nickel},{.37,.63,0.,Brass},{1.99,.56,8.,Dull},{2.21,.47,71.,Gilt}});
    M.Part({0.,0.,2.87},Axis::Top,0.,0.,12,
           {{0.,1.24,-88.,Brass},{.28,1.25,0.,Gilt},{.62,.71,48.,Nickel},
            {3.57,.71,0.,Brass},{4.1,1.13,-54.,Dull},{4.36,1.55,-41.,Rubber},
            {5.01,1.96,-26.,Hotel::Burgundy},{6.31,2.19,-4.,Hotel::Burgundy},
            {6.73,2.09,21.,Hotel::Burgundy},{7.05,1.85,77.,Hotel::Burgundy}});
    return M;
}

inline Mesh Spoiled()
{
    Mesh M;
    Noise G{173u};
    for (int I=0;I<25;++I)
    {
        const double X=(I-12.)*.114;
        const Pen P{M,{X,0.,.036+.0003*I},true};
        const auto F=Shade(PrintRed,.67+.55*G.Next());
        P.Line(.179,F,{{1.1+2.*G.Next(),-.23},{3.4,.12},{4.71,.088},{5.89+.45*G.Next(),.13}});
    }
    return M;
}


// Фарфор с двумя тонкими каёмками. Цвет чая темнее у бортика,
// ложка лежит в канавке блюдца, ушко чашки с внешней стороны.
inline void TeaSet(Mesh& M,double S)
{
    const double X=86.,Y=48.*S;
    const Point P{X,Y,74.};
    M.Part(P,Axis::Top,0.,0.,14,
           {{0.,4.69,-90.,PorcelainWhite},{.39,5.22,-35.,PorcelainWhite},
            {1.03,7.49,-61.,PorcelainWhite},{1.18,7.53,8.,PorcelainWhite},{1.33,7.36,62.,Gilt},
            {1.31,7.12,99.,PorcelainWhite},{1.21,6.89,108.,Petrol},{.6,4.71,112.,PorcelainWhite},
            {.62,2.75,87.,PorcelainWhite},{.77,2.76,0.,PorcelainWhite},{.92,2.94,18.,PorcelainWhite},{2.18,3.74,-14.,PorcelainWhite},
            {6.59,4.32,-6.,PorcelainWhite},{6.76,4.33,0.,Petrol},{7.15,4.36,0.,PorcelainWhite},
            {7.39,4.34,18.,Gilt},{7.47,4.17,90.,PorcelainWhite},{7.18,4.03,159.,PorcelainWhite},
            {6.02,3.88,174.,PorcelainWhite},{5.91,3.83,135.,Tea},{5.89,3.6,101.,Grain},
            {5.89,3.31,90.,Tea}});
    Tube(M,PorcelainWhite,.451,11,1.37,{{X,Y+S*4.,79.9},{X,Y+S*6.84,80.8},
            {X,Y+S*7.34,79.22},{X,Y+S*6.21,77.44},{X,Y+S*3.72,76.68}});
    Tube(M,Nickel,.196,9,1.29,{{X-5.04,Y+S*2.,75.41},{X-5.81,Y-4.52*S,75.64},
                                {X-6.57,Y-8.58*S,75.59}});
    Shell(M,{X-5.,Y+S*2.4,75.25},Axis::Top,3.63,2.34,.26,1.15,Nickel,9,.12);
    // Лимон с кольцом цедры и волокнами мякоти.
    const Finish Zest{0xca8a13,.38f,.02f};
    const Point Lemon{X+.73,Y+.58*S,79.89};
    M.Part(Lemon,Axis::Top,0.,0.,12,
           {{0.,2.47,-84.,Zest},{.15,2.48,21.,Zest},{.21,2.37,78.,Zest},
            {.21,2.17,90.,Chalk},{.21,1.99,90.,Finish{0xe1bb32,.28f,.008f}}});
    const Pen Wick{M,Plus(Lemon,{0.,0.,.218}),true};
    for (int I=0;I<9;++I)
        Wick.Line(.089,Chalk,{{0.,0.},{2.22*std::sin(I*.698+S),2.22*std::cos(I*.698+S)}});
}

inline void Buns(Mesh& M)
{
    // Лёгкий рельеф корочки меняется по длине каждого надреза.
    M.Part({87.,-18.,74.},Axis::Top,0.,0.,12,
        {{0.,6.,-82.,PorcelainWhite},{.48,8.,-67.,PorcelainWhite},
         {1.21,11.83,-77.,PorcelainWhite},{1.49,11.96,-21.,Petrol},
         {1.72,11.73,71.,PorcelainWhite},{1.62,11.28,98.,Gilt},
         {.86,8.,104.,PorcelainWhite},{.76,7.,96.,PorcelainWhite}});
    Noise G{7611u};
    for (int K=0;K<2;++K)
    {
        const auto Start=M.Vertices.size();
        const auto Crust=[&](double U,double V)
        {
            const double A=2.*Pi*U,B=-.47*Pi+V*.951*Pi;
            const double X=6.74*std::sin(A)*std::cos(B),Y=3.83*std::cos(A)*std::cos(B);
            const double H=std::cos(1.39*X+.71*Y+.35*std::cos(Y+K));
            const double Cut=.23*std::pow(std::max(0.,H),5.)*std::sin(B);
            return Point{X,Y,2.49+2.41*std::sin(B)-Cut};
        };
        Drapery(M,44,26,Crust,[&](double U,double V)
        {
            const auto P=Crust(U,V);
            const double Kink=std::cos(1.39*P.X+.71*P.Y+.35*std::cos(P.Y+K));
            return Shade(P.Z>2.5 && Kink>.81 ? Copper:Croissant,.86+.26*G.Next());
        });
        Shell(M,{0.,0.,.005},Axis::Top,4.17,7.61,.84,2.,Croissant,6,.31);
        for (int J=0;J<17;++J)
        {
            const auto P=Crust(G.Next(),.73+.22*G.Next());
            Shell(M,Plus(P,{0.,0.,-.071}),Axis::Top,.18,.38,.146,.089,Chalk,3,.069);
        }
        Yaw(M,Start,{87.,-18.+(K ? -4.43:4.43),74.755},K ? -8.:5.);
    }
}

inline void Kettle(Mesh& M)
{
    const Point P{94.,16.,74.};
    M.Part(P,Axis::Top,0.,0.,17,
        {{0.,4.7,-90.,PorcelainWhite},{.49,4.99,-21.,Gilt},{1.1,5.12,-23.,PorcelainWhite},
         {2.68,6.72,-35.,PorcelainWhite},{5.41,7.71,-8.,PorcelainWhite},{6.83,7.73,9.,PorcelainWhite},
         {8.52,7.28,18.,Petrol},{8.73,7.2,20.,Gilt},{9.28,6.92,28.,Petrol},
         {12.04,4.73,44.,PorcelainWhite},{12.27,4.83,11.,Gilt},{12.54,4.57,71.,PorcelainWhite},
         {12.69,4.54,63.,Grain},{13.1,4.59,20.,PorcelainWhite},{13.72,3.3,75.,PorcelainWhite},
         {13.93,.81,80.,PorcelainWhite},{14.44,.7,6.,Gilt},{15.12,1.34,-22.,Petrol},
         {15.73,1.25,36.,Petrol},{16.1,.83,79.,Gilt}});
    Tube(M,PorcelainWhite,.87,10,2.51,{{94.,21.61,84.42},{94.,27.82,86.97},
        {94.,29.31,84.72},{94.,27.92,80.19},{94.,21.61,77.23}});
    Tube(M,PorcelainWhite,1.31,15,1.53,{{94.,10.,78.81},{94.,6.82,81.},
        {94.,5.71,84.19},{94.,2.31,87.61}});
    Hotel::North({M,{86.22,16.,80.17}},1.21,PorcelainWhite);
}

inline Mesh Service()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        Hotel::Chair(M,50.*S);
        for (double X:{45.,103.})
            M.Part({X,S*78.,0.},Axis::Top,0.,0.,8,
                {{0.,2.65,-88.,Felt},{.99,3.07,0.,Dull},{5.89,2.83,12.,Brass},{6.32,2.52,39.,Hotel::Maple},
                 {57.,2.93,-1.,Elm},{61.,3.36,-7.,Hotel::Maple},{64.,3.36,6.,Gilt},{70.,3.36,0.,Elm}});
        Stroke(M,{74.,S*78.,66.7},58.,3.41,6.61,Ash);
    }
    Shell(M,{74.,0.,70.},Axis::Top,169.,71.,2.53,3.61,Elm,7,.88);
    Shell(M,{74.,0.,72.51},Axis::Top,169.4,71.32,.56,3.73,Gilt,7,.16);
    // Мелкая меланжевая фактура и узкие тканые полоски по долевой.
    const Finish Fabric{0x9c927c,.94f,.001f},Hem{0x655e4c,.82f,.003f};
    Shell(M,{74.,0.,73.05},Axis::Top,170.,72.,.93,3.86,Fabric,7,.31);
    Noise Weave{1457u};
    Drapery(M,61,32,[](double U,double V)
    {
        return Point{39.25+V*69.5,(U-.5)*166.,74.};
    },[&](double U,double V)
    {
        const double Thread=std::cos(U*Pi*61.)*.018+std::cos(V*Pi*32.)*.023;
        return Shade(Fabric,.92+Thread+.16*Weave.Next());
    });
    const Pen Seam{M,{74.,0.,74.014},true};
    for (double X:{-34.13,-33.79,33.79,34.13})
        Seam.Line(.11,Hem,{{-72.,X},{72.,X}});
    for (double Y:{24.99,25.41,26.86,27.22})
        Seam.Line(.14,Hem,{{Y,-33.55},{Y,33.55}});
    // Жаккардовая полоса на белой скатерти вне рабочей зоны листов.
    for (double S:{-1.,1.})
    {
        const Pen Sew{M,{74.,76.*S,74.015},true};
        for (double Y:{-2.35,2.35})
            Sew.Line(.164,Petrol,{{Y,-35.63},{Y,35.63}});
        for (int I=-7;I<=7;++I)
        {
            const double X=4.51*I;
            Sew.Line(.13,Petrol,{{-1.84,X},{0.,X+1.96},{1.84,X},{0.,X-1.96},{-1.84,X}});
            Sew.Line(.35,Copper,{{-.58,X},{.58,X}});
        }
        TeaSet(M,S);
    }
    Buns(M);Kettle(M);
    // Фирменная салфетка. Гребень сгиба и второй слой у бокового шва.
    const auto Start=M.Vertices.size();
    Shell(M,{},Axis::Top,12.45,18.94,.16,.37,Pale,4);
    Shell(M,{0.,.22,.13},Axis::Top,12.,18.92,.15,.32,PorcelainWhite,4);
    Tube(M,Pale,.17,8,0.,{{-9.12,-6.,.17},{9.13,-6.,.17}});
    Hotel::North({M,{2.7,0.,.288},true},2.84,Petrol);
    Type(M,{-3.02,0.,.288},U"СЕВЕР",1.42,Petrol);
    Yaw(M,Start,{84.,-65.,74.},-7.);
    Rails(M);
    return M;
}


// За рамой — ряд крыш и линии связи. Глубина между проводами, трубами
// и стенами нужна при движении камеры. Квартал за рестораном условный.
inline void Roofs(Mesh& M,bool Side)
{
    // MI_1 непрозрачный. Цвет стекла перенесён на дальний план,
    // блики остаются на створках. Через проём видна объёмная геометрия.
    Drapery(M,6,19,[](double U,double V)
    {
        return Point{-942.,(1.-2.*U)*1600.,-320.+990.*V};
    },[](double,double V){return Shade(Sky,1.21-.36*V);});
    Noise G{Side ? 4659u:2287u};
    for (int I=-2;I<=2;++I)
    {
        const double X=-727.+111.*G.Next(),Y=I*284.+(Side ? 74.:0.);
        const double Z=95.+49.*G.Next(),H=Z+150.;
        const auto Wall=Shade(Hotel::Alabaster,.53+.36*G.Next());
        const auto Roof=I%2 ? Hotel::Evening:Hotel::Burgundy;
        Stroke(M,{X,Y,Z-H*.5},172.,245.,H,Wall);
        Stroke(M,{X+3.,Y,Z-3.44},186.,255.,8.,Petrol);
        for (double S:{-1.,1.})
        {
            const double T=-S;
            Drapery(M,24,4,[&](double U,double V)
            {
                return Point{X+S*99.*V,Y+T*(.5-U)*265.,Z+50.*(1.-V)+.64*std::cos(U*78.)};
            },[&](double U,double){return Shade(Roof,.78+.19*std::cos(U*78.));});
        }
        Stroke(M,{X,Y,Z+50.},7.,267.,4.,Steel);
        Stroke(M,{X+15.,Y+37.,Z+48.},19.,22.,57.,Wall);
        Stroke(M,{X+15.,Y+37.,Z+77.},23.,24.,4.,Steel);
        // В прямом простреле — дом с резным карнизом, водостоком и антенной.
        // Настил и кладка трубы имеют разный рельеф и выцветание.
        if (I==0)
        {
            Noise Pine{Side ? 371u:512u};
            Drapery(M,14,38,[&](double U,double V)
            {
                return Point{X+86.58+.47*std::cos(38.*Pi*V),Y+244.*(.5-U),Z-166.+159.*V};
            },[&](double,double V)
            {
                return Shade(Wall,.86+.12*std::cos(38.*Pi*V)+.13*Pine.Next());
            });
            Stroke(M,{X+88.,Y,Z-10.},7.,255.,6.,Dull);
            Stroke(M,{X+91.,Y,Z-9.},6.,257.,2.1,PorcelainWhite);
            for (int L=-8;L<=8;++L)
                Stroke(M,{X+91.,Y+14.66*L,Z-6.1},6.91,3.78,5.52,Elm);
            for (double D:{-1.,1.})
                Stroke(M,{X+87.,Y+D*118.,Z-83.},4.,7.,148.,PorcelainWhite);
            for (int L=0;L<6;++L)
                Stroke(M,{X+15.,Y+37.,Z+44.+5.21*L},19.64,22.61,4.96,
                       Shade(Hotel::Maple,.72+.31*Pine.Next()));
            Stroke(M,{X+14.,Y+37.,Z+82.},17.,19.,5.3,Carbon);
            Stroke(M,{X+14.,Y+37.,Z+85.},22.,23.,1.41,Nickel);
            const double Post=Y-57.;
            Stroke(M,{X,Post,Z+66.},1.6,1.6,63.,Steel);
            Stroke(M,{X,Post,Z+96.},1.7,46.,1.5,Steel);
            for (int J=0;J<4;++J)
                Stroke(M,{X,Post-18.+J*12.,Z+96.},1.4,1.4,11.+J*4.,Steel);
            Tube(M,Nickel,2.26,8,0.,{{X+99.,Y-128.,Z-1.},{X+99.,Y+128.,Z-1.}});
            Tube(M,Dull,2.61,9,6.,{{X+99.,Y-111.,Z-1.},{X+99.,Y-111.,Z-14.},
                {X+91.,Y-111.,Z-27.},{X+91.,Y-111.,Z-139.}});
        }
        for (int K=-1;K<=1;++K)
        {
            const Point C{X+86.,Y+74.*K,Z-48.};
            Stroke(M,C,4.2,37.,59.,PorcelainWhite);
            const Finish Pane=(K+I)%2 ? Hotel::Evening:Hotel::Teal;
            Stroke(M,Plus(C,{2.21,0.,0.}),2.,32.,54.,Pane);
            if (I==0)
            {
                Stroke(M,Plus(C,{3.24,0.,18.63}),.11,31.,13.42,Hotel::Fog);
                for (double D:{-1.,1.})
                {
                    Stroke(M,Plus(C,{3.21,D*13.,-8.}),.12,5.,36.,K==-1 ? Hotel::Glaze:Hotel::Mid);
                    Stroke(M,Plus(C,{2.5,D*19.,-1.}),3.2,4.,63.,PorcelainWhite);
                }
                Stroke(M,Plus(C,{2.82,0.,30.}),5.,44.,4.,PorcelainWhite);
                Stroke(M,Plus(C,{2.82,0.,32.}),6.,47.,2.1,SteelBlue);
                Stroke(M,Plus(C,{2.82,0.,-33.}),4.,37.,4.,PorcelainWhite);
            }
            Stroke(M,Plus(C,{3.65,0.,0.}),1.,2.,55.,PorcelainWhite);
            Stroke(M,Plus(C,{3.57,0.,11.}),1.,34.,2.,PorcelainWhite);
            Stroke(M,Plus(C,{2.2,0.,-30.}),8.,41.,3.,Hotel::Alabaster);
        }
    }
    // Улица уходит вдоль фасада. У проводов разный провис между опорами.
    const double Y=Side ? -124.:157.;
    Stroke(M,{-428.,Y,66.},10.,9.,296.,Grey);
    Stroke(M,{-428.,Y,206.},38.,5.,4.,Steel);
    for (int I=-1;I<=1;++I)
    {
        const double X=-428.+I*14.;
        Stroke(M,{X,Y,211.},3.3,3.3,7.,Petrol);
        for (double S:{-1.,1.}) for (int K=0;K<10;++K)
        {
            const auto WireAt=[&](double A)
            {
                return Point{X,Y+S*751.*A,214.-(87.+I*9.)*A*(1.-A)};
            };
            Tube(M,Hotel::Evening,.42,5,0.,{WireAt(K*.1),WireAt((K+1)*.1)});
        }
    }
}

inline void Window(Mesh& M,bool Side)
{
    Roofs(M,Side);
    Stroke(M,{-252.,0.,37.},26.,537.,74.,Hotel::Alabaster);
    Stroke(M,{-252.,0.,289.},26.,537.,47.,Linen);
    for (double S:{-1.,1.})
        Stroke(M,{-252.,224.*S,171.},26.,89.,194.,Hotel::Alabaster);
    for (int I=-2;I<=2;++I)
    {
        Stroke(M,{-248.,90.*I,170.},14.,6.7,195.,Hotel::Maple);
        Stroke(M,{-241.,90.*I,170.},2.1,4.21,195.,Petrol);
        for (double S:{-1.,1.})
        {
            Stroke(M,{-246.,90.*I+3.74*S,170.},6.,.81,192.,Hotel::Brushed);
            Stroke(M,{-246.,90.*I+4.25*S,170.},1.41,.22,192.,Sky);
        }
        if (std::abs(I)==1)
        {
            Stroke(M,{-239.,90.*I,142.},2.63,3.31,12.77,Hotel::Brushed);
            Tube(M,Brass,.81,8,1.86,{{-238.,90.*I,144.},{-233.,90.*I,144.},{-233.,90.*I,133.}});
        }
    }
    for (double Z:{74.,211.,265.})
    {
        Stroke(M,{-247.,0.,Z},14.,364.,7.35,Hotel::Maple);
        Stroke(M,{-240.,0.,Z},1.88,359.,4.21,Petrol);
        Stroke(M,{-246.,0.,Z+3.96},6.11,359.,.76,Brass);
    }
    Shell(M,{-237.,0.,68.},Axis::Top,387.,34.,6.,2.96,PorcelainWhite,6,.96);
    // Секции конвектора и подводящие трубы.
    for (double Z:{19.,54.})
        Tube(M,Dull,2.44,8,0.,{{-231.,-157.,Z},{-231.,157.,Z}});
    for (int I=-14;I<=14;++I)
    {
        Shell(M,{-237.,I*8.3,37.},Axis::Back,7.69,46.,11.,3.6,Pale,4,2.1);
        Stroke(M,{-225.95,I*8.3,37.},.31,.78,36.,Grey);
    }
    Tube(M,Gilt,1.43,10,0.,{{-205.,-237.,277.},{-205.,237.,277.}});
    for (double S:{-1.,1.})
    {
        if (Side && S>0.) continue; // в общем углу уже висит штора торцевого окна.
        const auto Fold=[&](double U,double V)
        {
            const double A=U*Pi*(12.+S)+.64*std::cos(V*11.+U*8.)+.48*std::cos(U*14.);
            return .73*std::cos(A)+.21*std::sin(2.1*A+V*6.);
        };
        Drapery(M,84,21,[&](double U,double V)
        {
            const double F=Fold(U,V),D=1.-V;
            return Point{-205.+(6.+2.1*D)*F,S*(178.-5.*D)+(.5-U)*(86.+13.*D),
                          5.+V*267.+1.27*F};
        },[&](double U,double V)
        {
            const bool Trimmed=U<.026 || U>.974 || V<.045;
            return Shade(Trimmed ? Hotel::Glaze:Hotel::Teal,.94+.23*Fold(U,V));
        });
        for (int I=-2;I<=2;++I)
        {
            const auto First=M.Vertices.size();
            SplitRing(M,{},3.33,.34,false);
            Yaw(M,First,{-205.,178.*S+I*17.,276.21},90.);
            Stroke(M,{-205.,178.*S+I*17.,271.5},2.36,4.21,5.93,Hotel::Teal);
        }
    }
}

inline void Planter(Mesh& M,double Y)
{
    const Point P{-227.,Y,74.};
    M.Part(P,Axis::Top,0.,0.,9,
        {{0.,6.,-84.,Vinyl},{1.,6.56,0.,PorcelainWhite},{12.,8.16,-8.,PorcelainWhite},
         {13.,8.31,11.,Petrol},{14.,8.33,13.,Brass},{14.33,8.,74.,PorcelainWhite},
         {13.52,7.57,148.,PorcelainWhite},{12.61,7.41,114.,Grain}});
    Noise G{Y>0. ? 126u:993u};
    for (int I=0;I<20;++I)
    {
        const double A=I*2.416+G.Next()*.31,B=12.+G.Next()*21.,H=16.+G.Next()*35.;
        const double C=std::cos(A),S=std::sin(A),Reach=C<0. ? 16.:B;
        const double Tint=.71+.49*G.Next();
        const auto Leaf=[&](double U,double V)
        {
            const double W=U-.5,L=.44+7.51*std::sin(Pi*(.07+.92*V));
            const double D=V*(.36+.64*V)*Reach;
            return Plus(P,{C*D-S*W*L,S*D+C*W*L,12.+H*V*(2.17-1.47*V)+2.1*std::abs(W)});
        };
        Drapery(M,4,11,Leaf,[&](double U,double V)
        {
            return Shade(Fir,Tint*(U==.5 ? 1.54:.72+.61*V));
        });
    }
}

inline Mesh DiningRoom()
{
    Mesh M;
    Stroke(M,{25.,0.,-3.1},584.,530.,6.,Grain);
    Stroke(M,{25.,0.,315.},584.,530.,10.,Linen);
    for (int I=0;I<8;++I) for (int J=0;J<8;++J)
        Stroke(M,{-222.+71.*I,-231.+66.*J,-.19},70.92,65.91,.38,
               Shade(Hotel::Vein,.89+.049*((I+3*J)%5)));
    Stroke(M,{309.,0.,152.},6.,539.,316.,Linen);
    Stroke(M,{25.,263.,152.},566.,6.,316.,Linen);
    Stroke(M,{284.,-251.,152.},56.,21.,316.,Linen);
    Window(M,false);
    Planter(M,-76.);Planter(M,122.);
    const auto From=M.Vertices.size();
    Window(M,true);
    Yaw(M,From,{31.,-9.,0.},90.);
    return M;
}

}
inline Mesh Piece(const Take& V,int Item)
{
    switch (Item)
    {
    case Restaurant:return Detail::DiningRoom();
    case Breakfast:return Detail::Service();
    case Poster:return Detail::Flyer();
    case Cell:return Detail::Evidence(V.Reel,V.Yard);
    case Ledger:return Detail::Register();
    case StubA:case StubB:return Detail::Ticket(Item==StubB);
    case Stamp:return Detail::Plunger();
    case Imprint:return Detail::Seal();
    case Smudge:return Detail::Spoiled();
    case Booking:return Detail::Labels();
    default:return {};
    }
}
}
