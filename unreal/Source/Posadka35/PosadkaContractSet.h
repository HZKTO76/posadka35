// №49 «Без копии». Ночной бокс Антона на старом лесоскладе.
// В UE герои смотрят вдоль +X. Комната и стол в координатах сцены.
// Начало предметов на столешнице, у листа верхняя кромка направлена к +X.
#pragma once
#include "PosadkaDuetSet.h"

namespace PosadkaContract::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
using Nib=PosadkaStarlet::Room::Craft::Pen;
constexpr Finish Form{0xebdfbf,.88f,.001f},Copy{0xcddacc,.91f,.001f},
    Carbon{0x020713,.71f,.001f},Red{0xb20b07,.65f,.001f},Blue{0x032383,.58f,.001f},
    Ruling{0x758988,.72f,.001f},Navy{0x03112c,.25f,.04f},KeyBlue{0x021a5f,.24f,.08f},
    Signal{0x83f2c5,.23f,.005f},Enamel{0x104344,.4f,.27f},Casing{0x111d20,.42f,.49f},
    Hot{0xfeb95c,.21f,.02f},Cold{0x9ddbef,.35f,.01f},Slab{0x3b3934,.87f,.004f},
    Brick{0x642717,.94f,.003f},Joint{0x695349,.92f,.002f},Varnish{0x663819,.49f,.014f};

// Дополнительные знаки для двух бланков. Печать геометрией и в дальней съёмке,
// и в кадре с росчерком. Шрифт не требует внешнего файла или латинских подмен.
inline void Type(Mesh& M,Point P,std::u32string_view Word,double H,Finish F,bool Flat=true)
{
    for (std::size_t I=0;I<Word.size();++I)
    {
        const Point At=Plus(P,{0.,(double(I)-.5*(Word.size()-1))*.959*H,0.});
        const auto A=M.Vertices.size();
        Nib Draw{M,{},Flat};
        const auto L=[&](std::initializer_list<std::array<double,2>> Points){Draw.Line(.136,F,Points);};
        switch (Word[I])
        {
        case U'Ж':
            L({{0.,-.54},{0.,.54}});L({{-.38,.52},{-.07,.0},{-.37,-.54}});
            L({{.38,.52},{.07,.0},{.37,-.54}});break;
        case U'Ш':
            L({{-.36,.54},{-.36,-.47},{.36,-.47},{.36,.54}});L({{0.,-.47},{0.,.54}});break;
        case U'Ф':
            L({{0.,-.56},{0.,.56}});
            L({{0.,.37},{-.23,.37},{-.355,.23},{-.355,-.21},{-.23,-.35},{.22,-.35},{.355,-.21},
                {.355,.23},{.22,.37},{-.02,.37}});break;
        case U'Ц':
            L({{-.34,.54},{-.34,-.45},{.36,-.45},{.36,-.65}});L({{.25,-.45},{.25,.54}});break;
        default:
            PosadkaDawn::Parcel::Bench::Print(M,At,Word.substr(I,1),H,F,Flat);
            continue;
        }
        for (auto J=A;J<M.Vertices.size();++J)
        {
            auto* V=M.Vertices[J].Position;
            V[0]=float(At.X+H*V[0]);V[1]=float(At.Y+H*V[1]);V[2]=float(At.Z+H*V[2]);
        }
    }
}

inline void Rule(Mesh& M,double X,double Y,double Width,double Weight,Finish F)
{
    Nib{M,{X,Y,.091},true}.Line(Weight,F,{{-Width*.5,0.},{Width*.5,0.}});
}

inline Mesh Page(bool Extra)
{
    Mesh M;
    // Скошенная кромка пачки и синяя копировальная полоса вдоль корешка.
    Shell(M,{},Axis::Top,21.,29.7,.08,.11,Extra ? Copy:Form,3,.019);
    const Nib Draw{M,{0.,0.,.089},true};
    Draw.Line(.097,Extra ? Blue:Carbon,{{-9.51,-13.97},{-9.51,13.97},{9.51,13.97},{9.51,-13.97},{-9.55,-13.97}});
    Type(M,{12.67,0.,.092},Extra ? U"ЛИСТ  02":U"ДОГОВОР  01",.78,Carbon);
    Rule(M,11.65,0.,17.81,.07,Ruling);
    Type(M,{-12.83,0.,.092},U"ХАРОВСК  35",.76,Carbon);
    Rule(M,-11.71,0.,17.81,.06,Ruling);
    if (Extra)
    {
        Type(M,{7.,0.,.092},U"ОЖИДАНИЕ",2.17,Carbon);
        Type(M,{2.,0.,.092},U"БЕЗ ШТРАФА",1.86,Blue);
        Rule(M,-.21,0.,17.63,.16,Blue);
        Type(M,{-3.02,-4.16,.092},U"ДОПУСК",1.18,Carbon);
        Type(M,{-6.14,-4.16,.092},U"АНТОН",1.16,Carbon);
        Rule(M,-8.52,-4.16,8.17,.059,Carbon);
        Rule(M,-9.65,4.,6.75,.057,Ruling);
    }
    else
    {
        Type(M,{9.8,0.,.092},U"ЗВУК",2.76,Carbon);
        Type(M,{6.12,0.,.092},U"ШТРАФ",1.52,Red);
        Rule(M,4.33,0.,17.87,.09,Red);
        Type(M,{1.,0.,.092},U"50 000",3.02,Red);
        Rule(M,-1.71,0.,17.87,.13,Red);
        Type(M,{-4.,0.,.092},U"ПОДПИСИ",1.78,Carbon);
        for (double S:{-1.,1.})
            Rule(M,-9.21,S*4.5,7.77,.064,Carbon);
    }
    return M;
}

inline void Autograph(Mesh& M,bool Friend)
{
    // Чернильная лента переменной толщины. У Царёва резкий подъём,
    // у Утюга широкая петля и отдельный длинный росчерк в обратную сторону.
    const Nib Draw{M,{},true};
    const auto Curl=[&](double Y,double X,double RX,double RY,double Drift)
    {
        for (int I=0;I<42;++I)
        {
            const double A=I*Pi/21.,B=(I+1)*Pi/21.;
            const auto InkTone=Shade(Blue,.9+.19*std::sin(A*3.));
            const auto Press=.095+.037*std::cos(A-.35);
            Draw.Line(Press,InkTone,{{Y+RY*std::cos(A)+A*Drift,X+RX*std::sin(A)},
                {Y+RY*std::cos(B)+B*Drift,X+RX*std::sin(B)}});
        }
    };
    if (Friend)
    {
        Curl(-2.17,.29,.73,.84,.08);
        Draw.Line(.112,Blue,{{-3.33,.84},{-2.94,.94},{-2.44,.76},{-2.04,.48},{-1.22,-.39},
            {-.84,-.54},{-.48,-.43},{.37,.67},{.51,.68},{.51,.42},{-.11,-.85}});
        Curl(1.04,-.08,.39,.54,.11);
        Draw.Line(.074,Blue,{{2.,.06},{2.31,.31},{2.73,.41},{3.23,.36},{3.4,.18},
            {3.27,.04},{2.4,-.24},{-2.11,-1.04}});
    }
    else
    {
        Draw.Line(.134,Blue,{{-3.41,.5},{-3.07,.78},{-2.64,.93},{-2.55,.81},{-2.97,-.28},
            {-2.82,-.47},{-2.55,-.47},{-1.49,.16},{-.56,1.04},{-.41,.86},{-.83,-.47}});
        Curl(-.41,-.3,.62,.6,.04);
        Draw.Line(.106,Blue,{{.42,-.62},{.82,.37},{.99,.46},{1.13,.32},{1.38,-.15},
            {1.55,-.16},{2.21,.33},{2.52,.37},{3.25,.17}});
        Draw.Line(.072,Blue,{{-2.41,-1.03},{-.15,-.64},{1.7,-.5},{3.44,-.45}});
    }
}
}

inline Mesh Contract(){return Detail::Page(false);}
inline Mesh Rider(){return Detail::Page(true);}
inline Mesh Sign(bool Friend)
{
    Mesh M;
    Detail::Autograph(M,Friend);
    return M;
}

inline Mesh Seal()
{
    using namespace Detail;
    Mesh M;
    Noise Wear{49};
    // Двойной, местами прерывистый край клише, непропечатанный сектор снизу.
    for (double R:{1.76,2.06})
        for (int I=0;I<84;++I)
        {
            const auto A=I*Pi/42.,B=(I+1)*Pi/42.;
            if (A>3.87 && A<4.46 && I%3) continue;
            Nib{M,{},true}.Line((R<2. ? .069:.121)*(.77+.3*Wear.Next()),Shade(Blue,.74+Wear.Next()*.46),
                {{R*std::cos(A),R*std::sin(A)},{R*std::cos(B),R*std::sin(B)}});
        }
    Type(M,{.58,0.,0.},U"БПАН",.62,Blue);
    Type(M,{-.44,0.,0.},U"35",.85,Blue);
    for (double S:{1.,-1.}) Nib{M,{-.44,S*1.2,0.},true}.Star(.26,Blue);
    Yaw(M,0,{},-13.);
    return M;
}

inline Mesh Stamp()
{
    using namespace Detail;
    Mesh M;
    M.Part({},Axis::Top,0.,0.,11,{{0.,2.12,-85.,Rubber},{.15,2.16,0.,Rubber},{.36,2.16,0.,Rubber},
        {.36,2.31,-78.,Trim},{.48,2.39,-13.,Nickel},{.68,2.39,0.,Trim},{.81,2.33,34.,Steel},
        {.87,2.18,72.,Navy},{1.27,2.,27.,KeyBlue},{1.42,1.78,65.,KeyBlue},
        {1.61,1.27,59.,Navy},{1.76,1.09,37.,Trim},{2.05,1.,8.,Steel},
        {2.2,.91,24.,Navy},{2.41,.88,3.,Navy},{3.55,.97,-6.,KeyBlue},
        {4.77,1.48,-26.,KeyBlue},{5.68,1.73,-8.,KeyBlue},{6.28,1.73,5.,KeyBlue},
        {6.9,1.51,25.,KeyBlue},{7.3,1.18,43.,Navy},{7.49,.81,64.,Navy},
        {7.64,.74,27.,Steel},{7.72,.6,55.,Nickel},{7.84,.57,18.,KeyBlue},{8.,.19,78.,KeyBlue}});
    Stroke(M,{-2.13,0.,.97},.18,.24,.46,Porcelain);
    return M;
}

inline Mesh Pen()
{
    using namespace Detail;
    Mesh M;
    M.Part({0.,0.,.5},Axis::Back,0.,0.,6,{{0.,.028,-73.,Blue},{.08,.061,-19.,Steel},
        {.51,.084,0.,Nickel},{.58,.15,-60.,Steel},{1.49,.32,-8.,Steel},{1.63,.44,-39.,Trim},
        {1.78,.49,-6.,Navy},{4.69,.5,0.,KeyBlue},{4.98,.5,0.,Steel},{5.05,.47,11.,KeyBlue},
        {10.12,.47,0.,Navy},{10.24,.5,-15.,Steel},{10.44,.5,0.,Nickel},
        {12.89,.47,0.,Navy},{13.11,.42,19.,Trim},{13.18,.31,62.,Steel},
        {13.83,.31,0.,Nickel},{14.,.2,58.,Steel}});
    for (int I=0;I<8;++I)
        Tube(M,Rubber,.508,14,0.,{{2.+I*.31,0.,.51},{2.12+I*.31,0.,.51}});
    Tube(M,Nickel,.11,9,.34,{{12.8,0.,.9},{12.44,.06,1.24},{9.42,.06,1.08},{9.26,.06,.98}});
    return M;
}

inline Mesh Case()
{
    using namespace Detail;
    Mesh M;
    Shell(M,{},Axis::Top,14.2,12.5,.56,.23,Panel,4,.053);
    Shell(M,{0.,0.,.55},Axis::Top,14.2,12.5,.48,.18,Trim,4,.047);
    Shell(M,{0.,.7,1.019},Axis::Top,12.37,11.94,.081,.134,Navy);
    for (int I=-22;I<=22;++I) Stroke(M,{I*.257,-6.27,1.046},.041,1.32,.058,Bakelite);
    for (double S:{-1.,1.})
        Stroke(M,{S*5.47,-6.26,.71},1.23,1.66,.64,Wire);
    Type(M,{.04,.71,1.115},U"ДИСК",2.31,Porcelain);
    Type(M,{-3.5,.71,1.115},U"БПАН 35",.94,Light);
    for (int I=0;I<13;++I)
        Stroke(M,{3.33,-4.3+I*.82,1.109},.56+1.88*std::abs(std::sin(I*1.76)),.37,.021,I==9 ? Scarlet:Jade);
    return M;
}

inline Mesh Phone()
{
    using namespace Detail;
    auto M=PosadkaStory::Handset::Build();
    for (auto& V:M.Vertices)
    {
        for (auto* P:{V.Position,V.Normal})
        {
            const float X=P[0],Y=P[1];
            P[0]=Y;P[1]=-P[2];P[2]=-X;
        }
        V.Position[2]+=.425f;
    }
    Type(M,{4.65,0.,.851},U"ЗАЛ",1.36,Porcelain);
    Type(M,{2.98,0.,.851},U"ЗАПИСЬ",.74,Signal);
    for (int J=-16;J<=16;++J)
        Stroke(M,{.48,J*.17,.849},.22+2.13*std::abs(std::sin(.372*J-.44)*std::cos(.68*J)),.085,.018,
            J<4 ? Signal:Trim);
    Stroke(M,{-1.82,0.,.849},.061,5.25,.017,Trim);
    M.Part({-1.82,.61,.841},Axis::Top,0.,0.,4,{{0.,.179,0.,Porcelain},{.04,.164,66.,Porcelain}});
    M.Part({-4.04,0.,.841},Axis::Top,0.,0.,6,{{0.,1.12,0.,Red},{.034,1.1,65.,Red}});
    for (double S:{-1.,1.}) Stroke(M,{-4.04,S*.28,.89},.91,.23,.027,Porcelain);
    return M;
}

namespace Detail
{
inline void MarkWork(Mesh& M)
{
    Noise N{4902};
    const Nib Draw{M,{77.,0.,96.014},true};
    for (int I=0;I<184;++I)
    {
        const double U=225.*N.Next()-112.,V=83.*N.Next()-41.5,L=1.8+10.*N.Next();
        if (V<0. && std::abs(U)<79.) continue;
        const double Drift=.34*N.Next();
        Draw.Line(.027+.061*N.Next(),I%3 ? Elm:Scratch,{{U-L,V},{U-L*.27,V+Drift},{U+L*.4,V-.04},{U+L,V+.032}});
    }
    for (int I=0;I<86;++I)
    {
        const double A=I*2.*Pi/86.,R=3.51+.17*N.Next();
        if (std::sin(3.*A+.81)+.45*N.Next()>.98) continue;
        Draw.Line(.047+.18*N.Next(),I%5 ? Grain:Elm,{{-80.+R*std::sin(A),19.+R*std::cos(A)},
            {-80.+R*std::sin(A+.08),19.+R*std::cos(A+.08)}});
    }
    for (int I=0;I<71;++I)
    {
        const double U=236.*N.Next()-118.;
        Draw.Line(.045+.16*N.Next(),Scratch,{{U,-42.64},{U+.61,-42.6},{U+1.27+N.Next(),-42.51}});
    }
    for (double X:{39.,115.}) for (double Y:{-117.,117.})
    {
        M.Part({X,Y,95.94},Axis::Top,0.,0.,3,
            {{0.,.69,0.,Casing},{.092,.65,25.,Steel},{.12,.53,77.,Trim}});
        Nib{M,{X,Y,96.077},true}.Line(.112,Wire,{{-.31,-.23},{.31,.23}});
    }
}

inline void Frame(Mesh& M)
{
    // Гнутый стальной профиль, подпятники и поперечная полка под кабель.
    for (double Y:{-116.,116.})
    {
        for (double X:{42.,112.})
        {
            Shell(M,{X,Y,0.},Axis::Top,7.3,7.3,2.3,1.11,Rubber);
            Shell(M,{X,Y,2.18},Axis::Top,6.,6.,89.,.54,Enamel);
            Shell(M,{X,Y,2.14},Axis::Top,6.52,6.52,4.31,.58,Casing);
            for (double Z:{8.,77.}) Tube(M,Steel,.83,8,0.,{{X+2.81,Y,Z},{X+3.63,Y,Z}});
        }
        for (double Z:{18.,85.}) Shell(M,{77.,Y,Z},Axis::Top,4.92,65.31,5.54,.63,Casing);
    }
    for (double X:{42.,112.}) Stroke(M,{X,0.,87.2},5.,226.,8.32,Enamel);
    Stroke(M,{77.,0.,22.91},64.,232.,1.2,Trim);
    for (double X:{46.,108.}) Stroke(M,{X,0.,24.64},1.77,230.,3.1,Enamel);
    for (double Y:{-73.,73.})
    {
        Shell(M,{50.,Y,73.},Axis::Back,76.,19.,59.87,1.,Casing);
        Shell(M,{109.54,Y,73.},Axis::Back,74.,17.,2.68,.97,Enamel);
        Tube(M,Steel,.83,8,2.5,{{112.,Y-9.,74.},{116.,Y-9.,74.},{116.,Y+9.,74.},{112.,Y+9.,74.}});
        for (double D:{-24.,24.}) Tube(M,Nickel,.67,9,0.,{{112.,Y+D,74.},{112.7,Y+D,74.}});
    }
    const auto K=M.Vertices.size();
    Plaque(M,{-114.48,0.,87.23},39.,7.1,.63,.7,Panel);
    Type(M,{-115.19,0.,87.23},U"БПАН  35",4.29,Porcelain,false);
    Yaw(M,K,{},180.);
}

inline void Cup(Mesh& M)
{
    M.Part({101.,-96.,96.},Axis::Top,0.,0.,7,{{0.,3.17,-72.,Trim},{.53,3.71,-21.,Trim},
        {8.31,3.92,0.,Porcelain},{8.56,4.,-8.,Navy},{8.81,3.92,39.,Navy},
        {8.92,3.73,89.,Navy},{8.75,3.6,149.,Navy},{7.09,3.54,180.,Porcelain},
        {7.02,3.46,100.,Lacquer}});
    Tube(M,Porcelain,.57,9,2.2,{{101.,-99.43,103.07},{101.,-103.22,103.54},
        {101.,-103.,99.4},{101.,-99.41,97.95}});
}
}

inline Mesh Table()
{
    using namespace Detail;
    Mesh M;
    Frame(M);
    Stroke(M,{77.,0.,93.49},85.,249.,4.84,Elm);
    Noise G{4990};
    for (int I=0;I<8;++I)
    {
        const double X=34.+(I+.5)*10.75,Tone=.81+.22*G.Next();
        Shell(M,{X,0.,91.52},Axis::Top,250.,10.75,4.451,.36,Shade(Varnish,Tone),3,.074);
        // Срезы волокон зачищены вдоль длинной стороны. Возле сучка
        // рисунок огибает сердцевину, а в середине лак заполирован бумагой.
        const double Knot=202.*G.Next()-101.;
        Drapery(M,12,39,[=](double U,double V){return Point{X+5.297-10.594*U,-124.71+249.42*V,96.};},
            [&](double U,double V)
            {
                const double Y=249.42*V-124.71,D=std::hypot((Y-Knot)*.061,3.*(U-.46));
                const double K=std::exp(-4.2*D*D);
                const double Phase=25.1*U+.75*std::sin(Y*.089+I*2.)+3.2*K;
                auto F=Varnish;
                F.Rough=float(.52+.053*G.Next()-.21*std::exp(-.00025*Y*Y));
                return Shade(F,Tone*(1.+.084*std::sin(Phase)+.061*std::cos(4.23*U+V*8.1)+
                    .045*G.Next()-.47*K)*(U==0. || U==1. ? .64:1.));
            });
    }
    MarkWork(M);
    Cup(M);
    return M;
}

namespace Detail
{
inline void Building(Mesh& M)
{
    Noise N{4903};
    // Стыки плит и тёмные следы на проходе между воротами и верстаком.
    Stroke(M,{211.,0.,-4.1},858.,480.,8.,Slab);
    for (int I=0;I<7;++I) for (int J=0;J<4;++J)
    {
        const double X=-215.+122.*I,Y=-240.+120.*J;
        Drapery(M,7,7,[=](double U,double V){return Point{X+122.*V,Y+120.*U,0.};},
        [&](double U,double V)
        {
            const bool Crack=U==0. || V==0. || U==1. || V==1.;
            auto F=Slab;
            const auto Tyre=std::abs(std::abs(Y+120.*U)-72.)<11. && X>110.;
            F.Rough=Tyre ? .56f:.82f;
            return Shade(F,(Crack ? .75:1.)*(Tyre ? .63:1.)*(.86+.24*N.Next()));
        });
    }
    for (double S:{1.,-1.})
    {
        Stroke(M,{212.,S*244.,156.},856.,8.,312.,S<0. ? Navy:Joint);
        Stroke(M,{212.,S*235.,45.},854.,8.,90.,Enamel);
        Stroke(M,{212.,S*230.,92.},854.,4.,6.,Trim);
    }
    Stroke(M,{212.,0.,316.},856.,492.,8.,Casing);
    for (double X:{-193.,-58.,78.,214.,350.,486.,621.})
    {
        Stroke(M,{X,0.,305.},6.,481.,14.,Trim);
        for (double Z:{298.,311.}) Stroke(M,{X,0.,Z},16.,482.,1.67,Steel);
        for (double Y:{-225.,225.})
        {
            Stroke(M,{X,Y,148.},14.,11.,296.,Casing);
            Tube(M,Trim,2.54,7,0.,{{X,Y,247.},{X,.78*Y,302.}});
        }
    }
    // Ворота за камерой нужны и в обратном ракурсе, и в бликах металла.
    Stroke(M,{642.,0.,155.},8.,480.,310.,Panel);
    for (int I=-18;I<=18;++I)
        Stroke(M,{635.,I*12.47,143.},7.,11.72,286.,Shade(Enamel,.77+.14*N.Next()));
    for (double Y:{-216.,0.,216.}) Stroke(M,{630.,Y,143.},5.,7.,286.,Trim);
    for (double Z:{15.,251.}) Stroke(M,{629.,0.,Z},5.,451.,6.,FramePaint);
    Stroke(M,{-219.,0.,156.},8.,480.,312.,Joint);
    for (int I=0;I<26;++I) for (int J=-9;J<=9;++J)
    {
        const double Y=25.2*J+(I%2 ? 6.3:-6.3),Z=6.+12.*I;
        if (Z<204. && std::abs(Y+113.)<34.) continue;
        Stroke(M,{-215.08+.36*N.Next(),Y,Z},1.89,24.55,11.32,Shade(I<7 ? Enamel:Brick,.56+.52*N.Next()));
    }
    Stroke(M,{-212.,0.,81.},7.,478.,5.9,Casing);
}

inline void Hatch(Mesh& M)
{
    // Лесоскладские номера синей эмалью, наружный короб замка и трубная ручка.
    const auto Start=M.Vertices.size();
    Shell(M,{214.64,113.,103.},Axis::Face,102.,206.,7.,1.52,Steel);
    Shell(M,{207.92,113.,101.},Axis::Face,94.,201.6,3.,1.,Casing);
    for (double Z:{44.,155.})
        Plaque(M,{205.,113.,Z},84.,68.,1.38,.87,Enamel);
    for (int I=0;I<6;++I)
        Stroke(M,{203.22,81.+I*12.7,77.},1.16,6.12,1.76,Panel);
    Tube(M,Steel,1.42,8,4.,{{203.,146.,110.},{197.,146.,110.},{197.,146.,90.},{203.,146.,90.}});
    Plaque(M,{205.,146.,83.},7.,11.,2.8,1.08,Trim);
    Disk(M,{202.32,146.,83.},1.67,.99,Nickel,3);
    Stroke(M,{201.2,146.,82.68},.38,.41,1.83,Wire);
    Type(M,{203.38,113.,149.},U"04",24.,Porcelain,false);
    Plaque(M,{203.7,113.,178.},78.,15.4,1.06,1.,Navy);
    Type(M,{202.5,113.,178.},U"ЛЕСОСКЛАД",8.3,Porcelain,false);
    for (int I=0;I<6;++I)
        Tube(M,I<4 ? Nickel:Trim,1.85,8,0.,{{205.,67.,26.+I*31.},{205.,67.,34.+I*31.}});
    Yaw(M,Start,{},180.);
}

inline void Window(Mesh& M)
{
    const auto A=M.Vertices.size();
    Stroke(M,{0.,0.,0.},5.,184.,123.,Trim);
    for (int J=-1;J<=1;++J) for (double S:{-1.,1.})
    {
        const double Y=58.*J,Z=S*27.5;
        Stroke(M,{-3.,Y,Z},1.5,54.,51.,Shade(Navy,.72+.08*J+.22*S));
        for (int I=-2;I<=2;++I)
            Stroke(M,{-3.99,Y+I*9.3,Z},.62,1.,52.,Casing);
        for (int I=0;I<3;++I)
        {
            const double U=Y+12.7-I*9.;
            Nib{M,{-4.37,U,Z}}.Line(.38,J==0 ? Cold:Trim,{{-4.,22.},{6.,22.},{12.,17.}});
        }
    }
    for (double Y:{-89.,-29.,29.,89.}) Stroke(M,{-4.,Y,0.},4.,4.,117.,Panel);
    for (double Z:{-57.,0.,57.}) Stroke(M,{-4.,0.,Z},6.,177.,3.,Casing);
    Stroke(M,{-7.,0.,-61.},18.,187.,3.,Steel);
    Yaw(M,A,{-36.,-239.,165.},-90.);
}


// Кольцо накидного ключа полое. Через отверстие видно стальной крючок.
inline void Ring(Mesh& M,Point P,double R,double Gauge,Finish F)
{
    Drapery(M,18,8,[=](double U,double V)
    {
        const double A=U*Pi*2.,B=V*Pi*2.,D=R+Gauge*std::cos(B);
        return Plus(P,{-Gauge*std::sin(B),D*std::cos(A),D*std::sin(A)});
    },[=](double,double V){return Shade(F,.86+.13*std::cos(2.*Pi*V));});
}

inline void Spanners(Mesh& M)
{
    for (int I=0;I<7;++I)
    {
        const double Y=34.-10.6*I,K=.69+.079*I,R=2.17*K,H=26.*K;
        const double Z=175.-H;
        const auto F=I==2 ? Brass:Steel;
        Tube(M,Trim,.62,7,2.,{{204.,Y,176.},{197.,Y,176.},{197.,Y,178.}});
        Ring(M,{200.,Y,176.-R+.61},R,.64*K,F);
        Shell(M,{200.52,Y,.5*(175.-R+Z)},Axis::Face,2.16*K,175.-R-Z,1.03,.61*K,F,2,.21);
        Plaque(M,{199.57,Y,.5*(174.-R+Z)},1.33*K,H*.61,.25,.48*K,Nickel,2);
        Tube(M,F,.96*K,8,3.3,{{200.,Y-R*1.24,Z-2.29*R},{200.,Y-R*1.24,Z},
            {200.,Y,Z+.66*R},{200.,Y+R*1.24,Z},{200.,Y+R*1.24,Z-2.29*R}});
    }
    // Ряд отвёрток разной длины и две пустых ячейки.
    Stroke(M,{200.,-71.,147.},6.52,56.,2.5,Enamel);
    for (int I=0;I<9;++I)
    {
        const double Y=-47.-6.*I;
        if (I==1 || I==6)
        {
            M.Part({199.5,Y,148.16},Axis::Top,0.,0.,3,{{0.,1.52,0.,Wire},{.16,1.52,77.,Foam}});
            continue;
        }
        const auto F=I%2 ? Amber:Record;
        M.Part({199.5,Y,148.27},Axis::Top,0.,0.,3,{{-16.-I,.21,-78.,Steel},{-14.-I,.34,-7.,Nickel},
            {-.14,.34,0.,Steel},{0.,1.65,-81.,Trim},{.65,1.78,0.,Trim},{1.31,1.62,21.,F},
            {3.,1.38,0.,F},{6.,1.68,-11.,Wire},{9.,1.71,0.,Wire},{10.3,1.62,12.,F},{10.81,1.3,67.,F}});
    }
    Stroke(M,{200.,-69.,171.},6.,59.,10.,Panel);
    for (int I=0;I<12;++I)
    {
        const double R=1.07+.084*I,Y=-43.5-4.66*I;
        M.Part({197.1,Y,171.},Axis::Face,0.,0.,3,{{0.,R,0.,Steel},{3.,R,0.,Nickel},
            {3.31,R*.89,49.,Nickel},{3.37,R*.71,90.,Trim},{2.41,R*.56,148.,Panel}});
    }
}

inline void WallTools(Mesh& M)
{
    // Временная система координат обращена к −X для печатных знаков.
    const auto A=M.Vertices.size();
    Shell(M,{213.91,-62.,146.},Axis::Face,220.,93.,9.6,2.65,Enamel,3,.67);
    Plaque(M,{204.42,-62.,146.},215.,88.,1.31,1.84,Casing);
    for (int I=-7;I<=27;++I) for (int J=0;J<14;++J)
    {
        const double Y=-6.*I,Z=107.+6.*J;
        Nib{M,{203.04,Y,Z}}.Line(1.08,Foam,{{-.44,0.},{.44,0.}});
    }
    for (double Y:{-166.,42.}) for (double Z:{106.,186.})
        Disk(M,{203.28,Y,Z},1.14,1.15,Nickel,3);
    Spanners(M);
    Tube(M,Elm,1.23,8,0.,{{200.,-116.,128.},{200.,-116.,172.}});
    Shell(M,{202.,-116.,172.},Axis::Face,15.,5.3,5.82,.62,Wire);
    for (double D:{-1.,1.})
    {
        Tube(M,Trim,.64,7,1.54,{{204.,-116.+D*4.,169.},{196.,-116.+D*4.,169.},{196.,-116.+D*4.,172.}});
        Ring(M,{199.,-144.,157.},12.+2.*D,1.07,Rubber);
    }
    Tube(M,Casing,1.17,8,3.,{{203.21,-144.,171.},{192.,-144.,171.},{192.,-144.,175.}});
    Tube(M,Rubber,.74,7,8.,{{199.,-132.,157.},{198.,-131.,125.},{189.,-157.,115.}});
    Tube(M,Steel,1.44,9,0.,{{189.,-157.,115.},{187.2,-162.,113.}});
    Type(M,{202.99,-61.,114.},U"ХАРОВСК   35",6.6,Porcelain,false);
    // Номер бокса нанесён отдельно от клубного щита.
    Shell(M,{214.,-12.,222.},Axis::Face,124.,42.,7.,2.3,Brass,3,.91);
    Plaque(M,{207.2,-12.,222.},121.,39.,1.83,1.83,Navy);
    Type(M,{205.21,-25.,222.},U"БПА",26.,Form,false);
    Type(M,{205.21,24.9,222.},U"Н",26.,Scarlet,false);
    for (double D:{-1.,1.}) for (double S:{-1.,1.})
        Disk(M,{205.54,-12.+D*57.,222.+S*16.},.84,1.,Nickel,2);
    Yaw(M,A,{},180.);
}

inline void Bench(Mesh& M)
{
    // Металлическая тумба под инструмент, расходники и маслёнка с носиком.
    Shell(M,{-213.,64.,42.},Axis::Back,213.,84.,63.,2.,Enamel,3,.54);
    Shell(M,{-181.,64.,83.7},Axis::Top,216.,68.,5.,1.,Varnish,3,.28);
    for (int I=0;I<3;++I)
        for (int J=0;J<4;++J)
        {
            const double Y=-6.+70.*I,H=15.2+18.*J;
            const double X=-150.+(I==1 && J==2 ? 5.:0.);
            Shell(M,{-150.43,Y,H},Axis::Back,67.31,16.71,X+153.,1.21,Casing,2,.4);
            Tube(M,Steel,.74,7,2.12,{{X+2.,Y-8.,H},{X+5.,Y-8.,H},{X+5.,Y+8.,H},{X+2.,Y+8.,H}});
            Stroke(M,{X+2.68,Y+24.,H},.47,12.6,4.8,I==0 ? Porcelain:Trim);
        }
    for (int I=0;I<6;++I)
    {
        const double Y=104.+10.81*I,H=15.+(I%3)*2.9;
        M.Part({-175.,Y,88.61},Axis::Top,0.,0.,4,{{0.,4.34,-78.,Steel},{.68,4.54,-11.,Steel},
            {1.16,4.21,21.,Enamel},{3.45,4.21,0.,Enamel},{3.46,4.21,0.,Porcelain},
            {H-4.,4.21,0.,Porcelain},{H-3.94,4.21,0.,Enamel},{H-1.,4.21,0.,Casing},
            {H,4.46,18.,Nickel},{H+.11,4.,77.,Nickel},{H+.69,3.9,16.,I%2 ? Record:Trim}});
        Tube(M,Trim,.87,8,0.,{{-171.1,Y,95.},{-170.63,Y,95.}});
    }
    M.Part({-173.,-17.,88.61},Axis::Top,0.,0.,5,{{0.,6.,-87.,Wire},{1.,6.03,0.,Trim},
        {1.51,5.91,11.,Record},{12.,5.13,0.,Record},{14.,3.6,50.,Record},{14.77,2.81,57.,Steel},
        {16.,2.76,0.,Trim},{16.6,1.78,63.,Nickel}});
    Tube(M,Trim,.49,8,6.,{{-173.,-17.,104.6},{-173.,-19.,114.},{-171.,-30.,123.}});
    Tube(M,Steel,.76,8,4.,{{-173.,-13.,101.},{-173.,-5.,101.},{-173.,-6.,92.},{-173.,-12.,92.}});
}

inline void Lights(Mesh& M)
{
    // Двойная лампа над бумагами и холодный подвес над стеллажом.
    for (int I=0;I<2;++I)
    {
        const double X=I ? -132.:75.,Y=I ? 114.:0.,Z=I ? 220.:244.,L=I ? 53.:74.;
        Shell(M,{X,Y,Z+4.},Axis::Top,2.*L+6.,17.,7.,1.67,Casing,3,.64);
        Shell(M,{X,Y,Z+5.},Axis::Bottom,2.*L+3.,16.,1.38,.76,Nickel);
        for (double D:{-1.,1.})
        {
            Tube(M,Steel,.68,7,0.,{{X,Y+D*(L-11.),Z+10.},{X,Y+D*(L-11.),312.}});
            Tube(M,I ? Cold:Light,1.54,10,0.,{{X+4.*D,Y-L,Z+2.},{X+4.*D,Y+L,Z+2.}});
            for (double S:{-1.,1.})
                Tube(M,Trim,1.9,9,0.,{{X+4.*D,Y+(L-3.)*S,Z+2.},{X+4.*D,Y+(L+1.)*S,Z+2.}});
        }
        Tube(M,Wire,.87,8,11.,{{X,Y,Z+10.},{X,Y+17.,Z+41.},{X,Y+L-11.,278.},{X,221.,288.}});
    }
    M.Part({-215.,-113.,217.},Axis::Back,0.,0.,5,{{0.,11.,-69.,Casing},{7.,11.,0.,Casing},
        {10.,8.,37.,Steel},{14.,7.6,12.,Hot},{19.,5.,42.,Light},{21.,2.,76.,Light}});
    for (double D:{-3.,3.})
        Tube(M,Trim,.52,7,7.,{{-205.,-123.,217.+D},{-192.,-122.,217.+D},
            {-192.,-104.,217.+D},{-205.,-103.,217.+D}});
    Tube(M,Wire,1.33,8,14.,{{-209.,-113.,224.},{-209.,-113.,265.},{-209.,161.,265.},
        {-209.,192.,261.},{-209.,192.,91.}});
    for (int I=0;I<6;++I)
        Stroke(M,{-211.,-94.+I*47.,265.},9.,4.,5.3,Trim);
}

inline void Sawmill(Mesh& M)
{
    // Вдоль северной стены лежит остаток партии для настила и обрезки с корой.
    // На торцах видны следы пилы, разнотон древесины и приёмочные номера.
    Noise G{4942};
    for (double X:{-159.,-56.,54.,151.})
    {
        Stroke(M,{X,229.,113.},6.,9.,226.,Enamel);
        for (double Z:{21.,98.,175.})
        {
            Stroke(M,{X,216.,Z},6.,32.,4.,Casing);
            Tube(M,Trim,1.68,8,0.,{{X,225.,Z-14.},{X,204.,Z-1.}});
            Tube(M,Steel,.91,6,0.,{{X,218.,Z-8.},{X,222.,Z-8.}});
        }
    }
    for (int Level=0;Level<3;++Level)
    {
        const int Rows=Level==1 ? 6:4;
        for (int I=0;I<Rows;++I)
        {
            const double Z=23.04+Level*77.+I*7.04;
            const double X0=-172.-13.*G.Next(),X1=155.+19.*G.Next();
            for (double Side:{-1.,1.})
            {
                const double Y=212.6+Side*5.68;
                const auto F=Shade(Varnish,.78+.48*G.Next());
                Stroke(M,{(X0+X1)*.5,Y,Z+3.45},X1-X0,11.1,6.9,F);
                for (int J=0;J<5;++J)
                {
                    const double K=.31+.37*G.Next(),U=Y+3.*G.Next();
                    Nib{M,{X0-.047,U,Z+3.45}}.Line(.079,Shade(Elm,.77+K),
                        {{-3.16,-2.23+J},{-1.21,-1.81+J},{.67,-1.93+J},{2.17,-2.21+J}});
                }
                if (Side>0.) continue;
                for (int J=0;J<4;++J)
                {
                    const double X=-124.+J*65.+G.Next()*22.,V=Z+.81+G.Next()*5.;
                    Tube(M,J==1 ? Grain:Scratch,.07,4,0.,{{X,Y-5.57,V},{X+19.+G.Next()*32.,Y-5.57,V+.37}});
                }
            }
        }
        for (double X:{-139.,79.})
        {
            Stroke(M,{X,212.,23.02+Rows*7.04+77.*Level},4.6,23.81,.57,Trim);
            Stroke(M,{X,200.42,23.02+Rows*3.52+77.*Level},4.58,.66,Rows*7.04,Casing);
            Stroke(M,{X,199.86,23.02+Rows*3.52+77.*Level},6.1,.64,5.4,Steel);
        }
    }
    const auto A=M.Vertices.size();
    Plaque(M,{1.,0.,0.},76.,21.,2.5,1.6,Form);
    Type(M,{-1.72,0.,0.},U"СОСНА 04",8.51,Carbon,false);
    Yaw(M,A,{-26.,198.,120.},90.);
}

inline void Heater(Mesh& M)
{
    // Радиатор под боковым окном и запорный кран.
    for (int I=0;I<15;++I)
    {
        const double X=-101.+8.9*I;
        Shell(M,{X,-212.,19.},Axis::Top,15.4,7.24,61.,2.6,Shade(Sheet,.76+.12*std::sin(I*.74)),2,.89);
        Tube(M,Seam,1.94,7,0.,{{X,-204.84,25.},{X,-204.84,74.}});
        for (double Z:{25.,74.})
            Tube(M,Steel,2.53,7,0.,{{X+3.57,-212.,Z},{X+5.56,-212.,Z}});
    }
    for (double Z:{25.,74.})
    {
        Tube(M,Seam,2.33,8,7.,{{-105.,-212.,Z},{-147.,-212.,Z},{-154.,-235.,Z}});
        Tube(M,Brass,3.24,9,0.,{{-132.,-212.,Z},{-123.,-212.,Z}});
    }
    Tube(M,Steel,1.46,7,0.,{{-127.,-212.,77.},{-127.,-212.,83.}});
    M.Part({-127.,-212.,82.},Axis::Top,0.,0.,5,{{0.,5.4,-77.,Record},{1.,5.52,0.,Record},
        {1.4,5.,74.,Record},{1.4,1.4,90.,Trim},{2.1,1.2,63.,Nickel}});
}

inline void Wear(Mesh& M)
{
    // Осыпавшиеся края кирпичей у ворот и труб, мел на простенке.
    Noise N{4931};
    for (int I=0;I<134;++I)
    {
        const double Y=407.*N.Next()-203.5,Z=12.*(8+int(16.*N.Next()))+.54;
        if (std::abs(Y+113.)<52. && Z<211.) continue;
        const double X=-213.42;
        const auto A=Mesh::Index(M.Vertices.size());
        const auto F=Shade(Joint,.71+.26*N.Next());
        M.Add({X,Y,Z},{1.,0.,0.},F);
        M.Add({X,Y+2.7*N.Next(),Z+.48+N.Next()},{1.,0.,0.},F);
        M.Add({X,Y+1.+5.*N.Next(),Z},{1.,0.,0.},F);
        M.Indices.insert(M.Indices.end(),{A,A+1,A+2});
    }
    for (int I=0;I<39;++I)
    {
        const double X=-117.+N.Next()*49.,Y=71.+83.*N.Next();
        const double R=.8+std::pow(N.Next(),4.)*6.3;
        const auto F=Shade(Panel,.85+.42*N.Next());
        const auto A=Mesh::Index(M.Vertices.size());
        M.Add({X,Y,.026},{0.,0.,1.},F);
        for (int J=0;J<12;++J)
        {
            const double Angle=J*Pi/6.,D=R*(.68+.18*N.Next());
            M.Add({X+.86*D*std::cos(Angle),Y+D*std::sin(Angle),.026},{0.,0.,1.},F);
            M.Indices.insert(M.Indices.end(),{A,A+1+(J+1)%12,A+1+J});
        }
    }
}
}

inline Mesh Room()
{
    Mesh M;
    Detail::Building(M);
    Detail::Hatch(M);
    Detail::Window(M);
    Detail::WallTools(M);
    Detail::Bench(M);
    Detail::Lights(M);
    Detail::Sawmill(M);
    Detail::Heater(M);
    Detail::Wear(M);
    return M;
}
}
