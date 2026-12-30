// №25. Кафе мотеля над дорогой. Размеры UE в сантиметрах, вид на +X.
// Сам выпуск и подсветку экрана ведёт сцена, стойка и корпус в MI_1.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaBulletin::Cafe
{
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
constexpr Finish Obsidian{0x090a0b,.48f,.045f},Charcoal{0x17191c,.54f,.027f},
    Keycap{0x24262a,.67f,.015f},Marking{0xbfbdae,.63f,.01f},Aqua{0x26504b,.42f,.02f},
    Indigo{0x061327,.26f,.09f},Mist{0x546364,.86f,.03f},Iron{0x1b2326,.51f,.49f},
    Enamel{0x9ba291,.34f,.03f},Shade{0x84120a,.27f,.12f},Coffee{0x190904,.16f,.008f},
    Glaze{0xbed1c7,.27f,.025f},Chilli{0x5c0705,.39f,.015f},AmberGlass{0x3d1606,.19f,.084f},
    LCD{0x040608,.21f,.017f},Cherry{0x430808,.58f,.02f},BlueGlass{0x132633,.19f,.11f};

inline void Button(Mesh& M,double X,double Y,double W,double H,double R,Finish F)
{
    Plaque(M,{X,Y,1.79},W+.1,H+.1,.061,R+.05,Felt,3,Axis::Top);
    M.Part({X,Y,1.833},Axis::Top,.5*W-R,.5*H-R,3,{
        {0.,R,-60.,F},{.213,R,0.,F},{.274,R-.031,39.,F},{.31,R-.122,86.,F}});
}

inline void Numerals(Mesh& M)
{
    for (int I=0;I<3;++I)
    {
        for (int J=0;J<3;++J)
        {
            const double X=6.32-1.19*I,Y=1.38*(J-1);
            const char32_t Number[]={char32_t(U'1'+3*I+J),0};
            Button(M,X,Y,1.07,.89,.34,Keycap);
            if (Number[0]==U'9')
            {
                const auto K=M.Vertices.size();
                Pen{M,{0.,0.,2.155},true}.Text(U"6",.51,Marking);
                Yaw(M,K,{X,Y,0.},180.);
            }
            else Pen{M,{X,Y,2.155},true}.Text(Number,.51,Marking);
        }
    }
    Button(M,2.76,0.,1.07,.89,.34,Keycap);
    Pen{M,{2.76,0.,2.155},true}.Text(U"0",.51,Marking);
    for (double S:{-1.,1.})
    {
        const double Y=1.38*S;
        Button(M,2.76,Y,1.07,.89,.34,Keycap);
        Pen{M,{2.76,Y,2.155},true}.Line(.061,Marking,{{-.28,0.},{.28,0.}});
        if (S>0.) Pen{M,{2.76,Y,2.155},true}.Line(.061,Marking,{{0.,-.24},{0.,.24}});
    }
}

inline void Nav(Mesh& M)
{
    M.Part({0.,0.,1.79},Axis::Top,0.,0.,10,{
        {0.,1.91,-84.,Felt},{.14,1.87,21.,Iron},{.18,1.72,74.,Steel},
        {.22,1.69,28.,Keycap},{.29,1.51,76.,Keycap},{.19,.99,102.,Charcoal},
        {.135,.88,125.,Felt},{.205,.79,4.,Bakelite},{.312,.72,40.,Charcoal},
        {.331,.51,79.,Keycap}});
    Pen{M,{0.,0.,2.135},true}.Text(U"ОК",.44,Marking);
    for (int I=0;I<4;++I)
    {
        const auto K=M.Vertices.size();
        Pen{M,{1.377,0.,2.071},true}.Line(.069,Marking,{{-.228,-.121},{0.,.081},{.228,-.121}});
        Yaw(M,K,{},I*90.);
    }
    // Выделенная клавиша повтора, верх по центру 2,22 см.
    Plaque(M,{-5.8,0.,1.798},3.18,1.96,.079,.76,Rubber,5,Axis::Top);
    M.Part({-5.8,0.,0.},Axis::Top,.6,0.,6,{
        {1.851,.906,-75.,Maroon},{2.045,.904,14.,Chilli},{2.13,.832,46.,Chilli},
        {2.186,.72,67.,Vermilion},{2.22,.513,87.,Vermilion}});
    for (double S:{-1.,1.})
    {
        const auto K=M.Vertices.size();
        Pen P{M,{0.,0.,2.228},true};
        P.Line(.086,Porcelain,{{-.739,-.086},{-.739,.14},{-.663,.265},{-.53,.299},{.529,.299}});
        P.Line(.088,Porcelain,{{.317,.46},{.57,.299},{.317,.127}});
        Yaw(M,K,{-5.8,0.,0.},S>0. ? 0.:180.);
    }
}
}

inline Mesh Remote()
{
    using namespace Detail;
    Mesh M;
    M.Part({},Axis::Top,1.35,8.3,7,{
        {.112,.59,-90.,Charcoal},{.18,.783,-57.,Charcoal},{.36,.958,-33.,Charcoal},
        {.72,1.072,-14.,Charcoal},{.89,1.083,4.,Obsidian},{.955,1.015,63.,Felt},
        {1.038,1.022,-7.,Felt},{1.082,1.1,-41.,Keycap},{1.326,1.098,4.,Keycap},
        {1.58,1.021,31.,Charcoal},{1.747,.823,64.,Obsidian},{1.813,.57,85.,Obsidian}});
    for (double X:{-7.6,7.6})
        Shell(M,{X,0.,0.},Axis::Top,3.8,.61,.173,.305,Rubber,3);
    Plaque(M,{9.21,0.,1.08},2.94,.86,.328,.41,Glass,5,Axis::Back);
    Plaque(M,{9.49,0.,1.08},1.28,.58,.093,.29,AmberGlass,4,Axis::Back);
    Button(M,7.89,-1.29,1.08,1.08,.54,Vermilion);
    const Pen Power{M,{7.89,-1.29,2.154},true};
    Power.Line(.066,Marking,{{-.14,.18},{-.235,.055},{-.199,-.155},{0.,-.24},{.199,-.155},{.235,.055},{.14,.18}});
    Power.Line(.065,Marking,{{0.,.29},{0.,.026}});
    Plaque(M,{7.89,1.29,1.799},.37,.37,.092,.185,Chilli,4,Axis::Top);
    Numerals(M);
    Nav(M);
    for (int I=0;I<4;++I)
    {
        constexpr Finish Colours[]{Chilli,Aqua,Amber,BlueGlass};
        Button(M,-2.66,(I-1.5)*1.01,.78,.69,.29,Colours[I]);
    }
    for (int I=-1;I<=1;++I)
    {
        const double Y=I*1.31;
        Button(M,-3.86,Y,1.04,.88,.29,Keycap);
        if (!I)
        {
            Stroke(M,{-3.86,Y,2.153},.38,.38,.024,Marking);
            continue;
        }
        for (int J:{-1,1})
            Pen{M,{-3.86,Y+.162*J,2.155},true}.Line(.073,Marking,
                {{-.081*I,-.186},{.12*I,0.},{-.081*I,.186}});
    }
    Pen{M,{-7.96,0.,1.825},true}.Text(U"СТАРЛЕТ",.426,Steel,.18);
    return M;
}

namespace Detail
{
// Настенный ЖК с отдельным кронштейном, рамкой, ИК-приёмником и
// парой проводов в снижающемся кабель-канале. Активная поверхность
// задана двумя треугольниками, без скругления или ступеньки по углам.
inline void Television(Mesh& M)
{
    Shell(M,{189.,0.,174.},Axis::Face,54.,29.,9.97,1.8,Iron,3,.76);
    Shell(M,{180.,0.,174.},Axis::Face,81.,48.,6.46,3.,Obsidian,4,1.52);
    Shell(M,{175.,0.,174.},Axis::Face,107.8,62.43,4.77,1.84,Bakelite,5,.91);
    for (double S:{-1.,1.})
    {
        const double Y=S*53.052;
        Plaque(M,{170.61,Y,174.},1.879,61.43,1.074,.64,Obsidian);
        Stroke(M,{169.55,S*53.57,174.},.148,.128,59.34,Charcoal);
        Plaque(M,{170.64,0.,174.+30.13*S},105.4,1.71,1.031,.54,Obsidian);
        Stroke(M,{170.121,S*52.067,174.},.384,.062,58.57,Glass);
    }
    Plaque(M,{170.52,0.,142.85},105.61,2.61,.867,.72,Charcoal,4);
    Plaque(M,{169.76,0.,141.79},7.2,1.29,.56,.51,Obsidian);
    Disk(M,{169.31,2.44,141.79},.215,.184,Record,4);
    Plaque(M,{169.31,-.9,141.79},1.86,.64,.182,.24,Glass);
    for (double S:{-1.,1.}) for (int I=0;I<37;++I)
        Stroke(M,{169.629,S*(13.+I*.91),142.67},.071,.47,.65,Felt);
    for (int J=0;J<2;++J)
    {
        const double X=179.2+1.14*J,Y=28.-12.*J;
        Tube(M,J ? Wire:Rubber,J ? .36:.48,7,4.,
            {{X,Y,161.},{X,Y+2.,137.},{183.,Y-3.,131.},{187.2,19.-J,128.},{187.,19.-J,112.}});
    }
    Plaque(M,{188.7,18.6,109.},4.71,36.3,3.24,1.12,Enamel);
    const auto K=Mesh::Index(M.Vertices.size());
    for (double Z:{144.75,203.25}) for (double Y:{-52.,52.})
        M.Add({170.,Y,Z},{-1.,0.,0.},LCD);
    M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K+2,K+1,K+3});
}

inline void Lamp(Mesh& M,double Y)
{
    // Опаловая тарелка держится в прокатываемом ободе.
    M.Part({22.,Y,0.},Axis::Top,0.,0.,9,{
        {205.4,2.6,-90.,Light},{205.9,8.34,-83.,Light},{207.,13.7,-68.,Light},
        {207.31,14.6,-62.,Glaze},{207.65,15.2,-29.,Nickel},{208.48,15.2,10.,Nickel},
        {208.74,14.61,57.,Shade},{210.26,14.42,15.,Shade},{213.,13.6,23.,Shade},
        {216.5,11.81,35.,Shade},{219.4,9.06,52.,Shade},{221.,6.02,67.,Shade},
        {221.81,3.94,74.,Shade},{222.4,3.7,32.,Brass},{225.,3.43,8.,Dull},
        {225.57,2.63,73.,Brass},{229.,2.46,12.,Bakelite},{229.77,1.74,54.,Iron}});
    Tube(M,Wire,.43,8,0.,{{22.,Y,229.},{22.,Y,266.}});
    Shell(M,{22.,Y,266.},Axis::Bottom,12.,12.,3.23,6.,Iron,6,.87);
}

inline void Cup(Mesh& M,Point P)
{
    const auto Start=M.Vertices.size();
    M.Part({},Axis::Top,0.,0.,8,{
        {0.,4.49,-90.,Enamel},{.28,4.69,-22.,Enamel},{.75,6.76,-65.,Glaze},
        {1.16,7.23,-36.,Glaze},{1.4,7.26,29.,Maroon},{1.58,7.01,56.,Glaze},
        {.99,4.65,108.,Glaze},{.76,3.09,86.,Glaze}});
    M.Part({},Axis::Top,0.,0.,10,{
        {.74,2.76,-85.,Paper},{1.23,2.78,-6.,Enamel},{1.63,3.13,-41.,Enamel},
        {2.24,3.62,-28.,Glaze},{3.04,3.87,-7.,Glaze},{6.72,3.88,0.,Glaze},
        {7.21,3.91,-13.,Aqua},{7.56,4.,-7.,Aqua},{7.64,4.,13.,Jade},
        {8.54,4.05,-8.,Glaze},{8.81,3.95,34.,Glaze},{8.86,3.81,87.,Glaze},
        {8.65,3.67,129.,Glaze},{7.41,3.59,176.,Enamel},{7.13,3.57,172.,Coffee},
        {7.06,3.3,95.,Patina},{7.045,3.,89.,Coffee}});
    Tube(M,Glaze,.637,9,1.26,{{0.,3.45,7.16},{0.,6.81,7.26},{0.,6.73,4.73},{0.,3.45,2.62}});
    const auto TextStart=M.Vertices.size();
    Pen{M,{0.,0.,4.86}}.Text(U"35",1.91,Shade,.06);
    for (auto K=TextStart;K<M.Vertices.size();++K)
    {
        auto& V=M.Vertices[K];
        const double A=V.Position[1]/3.87;
        V.Normal[0]=float(-std::cos(A));V.Normal[1]=float(std::sin(A));
        V.Position[0]=3.942f*V.Normal[0];V.Position[1]=3.942f*V.Normal[1];
    }
    Yaw(M,Start,P,-13.);
}

inline void TableSet(Mesh& M)
{
    // Пара солонок на штампованном подносе, винтовые крышки с
    // перфорацией и настольный пружинный держатель салфеток.
    const auto Start=M.Vertices.size();
    Shell(M,{},Axis::Top,28.,16.,.83,3.81,Nickel,5,.35);
    Plaque(M,{0.,0.,.79},27.,15.,.24,3.61,Aqua,4,Axis::Top);
    for (double S:{-1.,1.})
    {
        const double Y=3.64*S-5.71;
        M.Part({1.,Y,1.02},Axis::Top,0.,0.,5,{
            {0.,2.34,-90.,Enamel},{.23,2.59,-12.,Glaze},{1.23,2.59,17.,Glaze},
            {6.33,2.35,4.,S>0 ? Porcelain:Grain},{7.,2.21,28.,Enamel},
            {7.58,1.78,32.,Enamel},{7.91,1.78,0.,Steel},{8.,2.13,-55.,Steel},
            {8.79,2.16,2.,Nickel},{8.91,2.,62.,Steel},{9.25,1.6,31.,Nickel},{9.68,.82,80.,Steel}});
        for (int I=0;I<6;++I)
        {
            const double A=I*Pi/3.;
            Plaque(M,{1.+.62*std::cos(A),Y+.62*std::sin(A),10.665},.25,.25,.065,.125,Felt,2,Axis::Top);
        }
    }
    Shell(M,{1.,7.45,1.01},Axis::Top,9.87,12.,9.81,1.74,Chilli,4,.55);
    Plaque(M,{-4.81,7.45,6.37},8.73,7.75,.62,1.35,Steel);
    Plaque(M,{-5.39,7.45,6.37},7.71,3.96,.41,1.8,Felt);
    for (int I=0;I<6;++I)
    {
        const auto K=M.Vertices.size();
        for (unsigned J=0;J<=8;++J)
        {
            const double U=J*.125;
            const double Z=6.3+1.24*std::sin(U*4.)-.21*I+.061*U;
            const double X=-5.38-3.67*U;
            const double Slope=4.96*std::cos(U*4.)+.061;
            for (double Side:{-1.,1.})
                M.Add({X,7.45+Side*(3.15+U*.33),Z},Unit({Slope,0.,3.67}),I%2 ? Lace:Paper);
            const auto L=Mesh::Index(K+J*2);
            if (J) M.Indices.insert(M.Indices.end(),{L-2,L,L-1,L-1,L,L+1});
        }
    }
    Yaw(M,Start,{24.,-77.,105.},12.);
}

inline void Counter(Mesh& M)
{
    Shell(M,{28.,0.,0.},Axis::Top,322.,47.,10.,2.15,Iron,3,.52);
    Shell(M,{28.,0.,7.},Axis::Top,324.,48.,93.2,3.8,Elm,5,.47);
    for (int I=-9;I<=9;++I)
    {
        const double Y=I*16.61;
        Plaque(M,{4.3,Y,52.},16.31,78.,2.16,1.41,I%3 ? Bottle:Pine,3);
        Stroke(M,{2.14,Y-4.,52.},.32,.54,72.,Aqua);
    }
    for (double Z:{12.,91.})
        Shell(M,{4.,0.,Z},Axis::Face,319.,5.14,3.69,1.51,Elm,3,.56);
    Shell(M,{28.,0.,99.5},Axis::Top,332.,56.,5.5,4.7,Ash,7,1.32);
    for (double Z:{101.21,103.48})
        Stroke(M,{.08,0.,Z},.16,322.,.42,Brass);
    // Поверхность чистая под пультом. Потёртости на рабочем краю,
    // тёмный след от старой кружки и царапины справа.
    const Pen Draw{M,{0.,0.,105.024},true};
    Noise R{923};
    for (int I=0;I<166;++I)
    {
        const double X=1.7+52.4*R.Next(),Y=(R.Next()-.5)*290.;
        if (std::abs(Y)<33.) continue;
        const double L=.3+R.Next()*11.,V=.34*R.Next();
        Draw.Line(.067+.153*R.Next(),I%4 ? Elm:Scratch,{{Y-L,X},{Y,X+V},{Y+L,X+.53*V}});
    }
    for (int J=0;J<56;++J)
    {
        const double A=2.*J*Pi/56.,T=A+.109;
        if (R.Next()<.23) continue;
        Draw.Line(.21*R.Next()+.039,Grain,{{-33.+3.87*std::cos(A),9.3+3.87*std::sin(A)},
                                        {-33.+3.87*std::cos(T),9.3+3.87*std::sin(T)}});
    }
    Cup(M,{16.,36.,105.});
    TableSet(M);
}

inline void Boiler(Mesh& M)
{
    // Водогрейный бак с мерной трубкой и поворотным краном.
    const auto K=M.Vertices.size();
    M.Part({},Axis::Top,0.,0.,11,{
        {0.,15.47,-90.,Rubber},{.63,16.17,-36.,Bakelite},{5.81,16.13,5.,Obsidian},
        {6.36,15.42,58.,Nickel},{8.37,15.68,-11.,Iron},{9.19,16.03,-14.,Steel},
        {9.44,16.33,0.,Nickel},{9.79,16.13,28.,Steel},{44.,16.13,0.,Steel},
        {44.25,16.45,-32.,Nickel},{44.9,16.54,11.,Nickel},{46.,16.08,55.,Steel},
        {46.41,16.54,-24.,Iron},{47.72,16.61,6.,Obsidian},
        {48.34,16.04,51.,Bakelite},{49.,7.81,82.,Steel},{49.65,3.,86.,Iron},
        {52.36,3.17,-7.,Obsidian},{53.26,2.41,54.,Obsidian}});
    for (double S:{-1.,1.})
        Tube(M,Obsidian,1.43,8,2.69,{{0.,15.*S,42.},{0.,22.*S,42.},{0.,22.*S,32.},{0.,15.*S,32.}});
    Tube(M,Iron,1.2,10,2.8,{{-10.,7.,40.},{-17.,7.,40.},{-17.,7.,15.},{-10.,7.,15.}});
    Tube(M,Aqua,1.24,10,0.,{{-17.,7.,15.91},{-17.,7.,32.23}});
    for (int I=0;I<8;++I) Stroke(M,{-18.3,7.,18.+I*2.68},.23,I%2 ? 1.4:2.32,.21,Paper);
    Tube(M,Bakelite,1.59,10,3.31,{{-14.,0.,15.},{-24.,0.,15.},{-24.,0.,8.7}});
    Tube(M,Shade,1.16,10,2.34,{{-23.,0.,14.},{-23.,0.,20.},{-29.,0.,21.}});
    Disk(M,{-15.88,0.,3.7},1.19,.76,Record,4);
    Yaw(M,K,{156.,-111.,89.},-14.);
}

inline void Kitchen(Mesh& M)
{
    Shell(M,{161.,0.,0.},Axis::Top,354.,49.,87.,1.35,Pine,3,.73);
    Shell(M,{159.5,0.,85.8},Axis::Top,358.,57.,3.2,2.62,Steel,4,.78);
    for (int I=-3;I<=3;++I)
    {
        const double Y=50.*I;
        Plaque(M,{137.,Y,46.},49.47,74.,2.19,1.62,Enamel);
        Tube(M,Steel,.72,8,1.53,{{135.,Y-8.,75.},{131.,Y-8.,75.},{131.,Y+8.,75.},{135.,Y+8.,75.}});
    }
    Boiler(M);
    for (int J=0;J<3;++J)
    {
        const double Y=-70.+13.*J;
        for (int I=0;I<4-J;++I)
        {
            const double H=89.+I*4.91;
            M.Part({150.,Y,H},Axis::Top,0.,0.,5,{
                {0.,3.19,-84.,Enamel},{.9,3.47,-28.,Enamel},{7.22,4.83,-8.,Glaze},
                {7.62,4.58,44.,Glaze},{7.29,4.14,111.,Glaze},{1.2,3.1,167.,Enamel}});
        }
    }
    for (int I=0;I<3;++I)
    {
        const double Y=82.+I*22.;
        M.Part({159.,Y,89.},Axis::Top,0.,0.,7,{
            {0.,7.,-89.,Pine},{.54,7.88,-16.,Pine},{22.,7.89,0.,I==1 ? Chilli:Bottle},
            {22.41,8.08,-25.,Brass},{24.,8.11,0.,Dull},{24.81,7.72,47.,Brass},
            {25.,2.12,84.,Dull},{27.,1.47,33.,Brass}});
        Plaque(M,{151.67,Y,101.},6.81,9.57,1.2,.79,Paper);
        Pen{M,{150.39,Y,101.}}.Star(2.64,I==1 ? Bottle:Chilli);
    }
}

inline void Menu(Mesh& M,double Y)
{
    // Гнутая вывеска при трассе и расписание кафе в багетной раме.
    Shell(M,{187.7,Y,177.},Axis::Face,91.,84.,5.31,3.44,Elm,4,.81);
    Plaque(M,{182.62,Y,177.},87.,80.,1.07,2.11,Brass);
    Plaque(M,{181.65,Y,177.},84.7,77.8,1.14,1.78,Pine);
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
        Disk(M,{180.58,Y+38.*S,177.+35.*D},.79,.68,Dull,3);
    if (Y>0.)
    {
        Plaque(M,{180.53,Y,178.},62.,49.,1.12,6.,Chilli,5);
        Plaque(M,{179.54,Y,178.},60.,47.,.54,5.6,Porcelain,5);
        Plaque(M,{179.12,Y,178.},57.,44.,.53,4.81,Chilli,5);
        Pen{M,{178.52,Y,178.}}.Text(U"35",28.,Light,.117,.151);
        Pen{M,{180.42,Y,207.9}}.Text(U"ХАРОВСК",6.75,Paper);
        Pen{M,{180.42,Y,147.3}}.Text(U"СТАРЛЕТ",6.48,Paper,.167);
    }
    else
    {
        Pen{M,{180.4,Y,204.}}.Text(U"СТАРЛЕТ",8.24,Light,.154);
        Pen{M,{180.4,Y,149.8}}.Text(U"00   24",6.56,Lace);
        Pen{M,{180.4,Y,149.8}}.Line(.76,Lace,{{-6.,0.},{6.,0.}});
        for (double S:{-1.,1.})
        {
            Pen{M,{180.46,Y,177.+S*17.3}}.Line(.73,Dull,{{-33.,0.},{33.,0.}});
            Pen{M,{180.45,Y+27.4*S,177.}}.Star(4.2,Dull);
        }
        // Пиктограмма над круглосуточной выдачей.
        const Pen P{M,{180.33,Y,174.}};
        P.Line(1.31,Paper,{{-16.,-7.},{16.,-7.}});
        P.Line(1.22,Paper,{{-10.,4.},{-9.,-1.},{-7.,-4.8},{6.4,-4.8},{8.94,-1.},{10.,4.},{-10.,4.}});
        P.Line(1.07,Paper,{{9.61,3.},{14.,3.},{14.71,1.72},{14.31,-.47},{8.85,-2.}});
        for (double J:{-4.,0.,4.}) P.Line(.87,Silk,{{J,7.},{J+.76,8.72},{J-.36,10.4},{J,12.6}});
    }
}

inline void Glazing(Mesh& M)
{
    const auto K=M.Vertices.size();
    Shell(M,{},Axis::Face,278.,175.,6.,1.68,Elm,4,.48);
    Plaque(M,{-5.82,0.,0.},272.,169.,1.04,1.54,Iron);
    Plaque(M,{-6.77,0.,0.},268.,164.,1.31,1.04,BlueGlass);
    // Синие полосы сумерек за нижним переплётом. Блики вдалеке.
    Stroke(M,{-8.135,0.,-31.},.21,266.,97.,Indigo);
    for (int I=-4;I<=4;++I)
    {
        const double U=29.13*I;
        Stroke(M,{-8.27,U,-47.},.19,28.36,55.+19.*std::sin(I*1.84),Glass);
        for (int J=0;J<3;++J)
            if ((I+J)%3!=0) Stroke(M,{-8.43,U+6.47*(J-1),-44.},.23,3.6,6.1,I%3 ? Silk:Mist);
    }
    for (int I=-2;I<=2;++I)
    {
        const double U=I*66.;
        Plaque(M,{-8.43,U,0.},6.,166.,6.,1.14,Enamel);
        Stroke(M,{-14.44,U,0.},.26,.49,164.,Mist);
        if (I%2)
            Tube(M,Iron,.94,8,1.71,{{-14.,U,-11.},{-19.,U,-11.},{-19.,U,-22.}});
    }
    for (double H:{-81.,25.,81.})
        Plaque(M,{-8.43,0.,H},272.,6.44,6.06,1.12,Enamel);
    Shell(M,{-9.,0.,-91.},Axis::Top,283.,19.,5.,1.14,Ash,4,.43);
    Shell(M,{-16.,0.,78.},Axis::Face,273.,9.87,6.43,1.23,Steel,3,.73);
    for (int J=0;J<11;++J)
    {
        const double H=72.6-3.04*J;
        Plaque(M,{-16.,0.,H},268.,.93,4.72,.44,J%2 ? Mist:Enamel,2);
    }
    for (double U:{-118.,-46.,48.,118.})
        Tube(M,Wire,.19,5,0.,{{-21.,U,76.},{-21.,U,42.}});
    Tube(M,Bakelite,.27,6,1.23,{{-19.,130.,77.},{-19.,130.,11.},{-19.,133.,11.},{-19.,133.,77.}});
    Yaw(M,K,{-81.,222.,162.},90.);
}

inline void Booth(Mesh& M,double Y)
{
    // Диван из бордовой винилискожи на металлической раме.
    Shell(M,{-196.,Y,1.8},Axis::Top,98.,58.,32.,2.64,Iron,4,.86);
    Shell(M,{-195.5,Y,32.},Axis::Top,102.,64.,13.,5.81,Cherry,5,4.21);
    Shell(M,{-195.5,Y,40.},Axis::Top,102.6,64.6,1.65,6.1,Shade,5,.66);
    Shell(M,{-229.,Y,75.},Axis::Back,102.,84.,14.,6.19,Lacquer,5,3.2);
    for (int J=-3;J<=3;++J)
        Shell(M,{-218.,Y+14.3*J,78.},Axis::Back,14.18,73.,7.3,4.74,Cherry,4,2.87);
    for (double S:{-1.,1.})
        Tube(M,Steel,1.56,10,6.1,{{-219.,Y+S*46.,17.},{-219.,Y+S*46.,1.58},{-174.,Y+S*46.,1.58},{-174.,Y+S*46.,19.}});
    M.Part({-137.,Y,0.},Axis::Top,0.,0.,8,{
        {0.,22.,-90.,Bakelite},{2.,21.7,19.,Iron},{5.,8.74,81.,Iron},
        {8.,4.67,51.,Steel},{69.,4.67,0.,Steel},{71.,7.91,-53.,Iron},{71.71,7.91,5.,Iron}});
    Shell(M,{-137.,Y,70.8},Axis::Top,89.,59.,4.48,5.21,Elm,4,.56);
    Shell(M,{-137.,Y,72.3},Axis::Top,89.4,59.4,.71,5.41,Enamel,4,.24);
    Cup(M,{-146.,Y+16.,75.28});
}

inline void Shells(Mesh& M)
{
    // У входа нескользкая метлахская плитка, в рабочей зоне кафель.
    Stroke(M,{-25.,0.,-2.71},430.,444.,5.,Iron);
    for (int I=0;I<10;++I) for (int J=0;J<11;++J)
    {
        const double X=-218.5+43.*I,Y=-201.81818+J*(444./11.);
        Stroke(M,{X,Y,-.22},42.71,40.12,.44,(I+J)%2 ? Mist:Panel);
    }
    Stroke(M,{-25.,0.,269.},430.,444.,6.,Plaster);
    for (int I=0;I<4;++I)
    {
        const auto K=M.Vertices.size();
        const double W=I%2 ? 430.:444.;
        Stroke(M,{2.,0.,133.},4.,W,266.,I==0 ? Mist:Plaster);
        if (!I)
        {
            for (int A=-7;A<=7;++A) for (int J=0;J<10;++J)
            {
                const double Y=29.6*A,Z=100.3+16.6*J;
                const Finish F=J==0 || J==8 ? Aqua:(A+J*3)%9 ? Enamel:Glaze;
                Plaque(M,{.2,Y,Z},29.31,16.31,2.65,.54,F,1);
            }
        }
        else
        {
            Stroke(M,{-.42,0.,58.},1.12,W,116.,Bottle);
            for (int J=-10;J<=10;++J)
                Stroke(M,{-1.11,J*20.,57.},.28,1.71,111.,Pine);
            Shell(M,{0.,0.,117.},Axis::Face,W,6.62,4.42,1.12,Elm);
        }
        Shell(M,{0.,0.,5.},Axis::Face,W,10.,3.66,2.,Iron);
        Shell(M,{0.,0.,260.},Axis::Face,W,10.,4.53,2.,Elm);
        Yaw(M,K,I==0 ? Point{190.,0.,0.}:I==1 ? Point{-25.,222.,0.}:
            I==2 ? Point{-240.,0.,0.}:Point{-25.,-222.,0.},90.*I);
    }
    Glazing(M);
    for (double S:{-1.,1.})
    {
        Booth(M,149.*S);
        Lamp(M,116.*S);
        Menu(M,123.*S);
    }
    const auto Start=M.Vertices.size();
    // Обратный план на Утюга. Вход слева от вывески.
    Shell(M,{0.,-41.,108.},Axis::Face,102.,216.,6.1,1.64,Elm);
    Plaque(M,{-5.97,-41.,105.},94.,209.,1.82,1.2,Iron);
    Plaque(M,{-7.69,-41.,105.},91.,206.,1.46,.95,Aqua);
    Plaque(M,{-9.,-41.,152.},77.,93.,1.42,2.44,Steel);
    Stroke(M,{-11.01,-41.,152.},1.37,72.,88.,BlueGlass);
    for (double Z:{116.,120.})
        Stroke(M,{-11.731,-41.,Z},.092,71.94,1.67,Jade);
    Plaque(M,{-11.62,-66.,183.},13.72,10.84,.34,1.48,Chilli);
    Pen{M,{-12.04,-66.,183.}}.Text(U"24",5.21,Lace);
    for (double H:{95.,105.}) Disk(M,{-9.,-6.,H},1.91,3.17,Nickel,4);
    Tube(M,Steel,1.09,10,1.61,{{-11.,-6.,95.},{-15.,-6.,95.},{-15.,-6.,105.},{-11.,-6.,105.}});
    Shell(M,{0.,93.,177.},Axis::Face,156.,56.,6.1,4.12,Elm);
    Plaque(M,{-5.92,93.,177.},153.,53.,1.21,3.67,Brass);
    Plaque(M,{-7.,93.,177.},150.,50.,1.38,3.49,Bottle);
    Pen{M,{-8.54,93.,174.}}.Text(U"СТАРЛЕТ",18.35,Light,.157,.151);
    Pen{M,{-8.54,93.,193.}}.Text(U"МОТЕЛЬ",4.99,Gilt);
    for (double S:{-1.,1.})
        Pen{M,{-8.56,93.+S*50.,193.}}.Star(5.47,Gilt);
    Yaw(M,Start,{-240.,0.,0.},180.);
}
}

inline Mesh Room()
{
    Mesh M;
    Detail::Shells(M);
    Detail::Kitchen(M);
    Detail::Counter(M);
    Detail::Television(M);
    return M;
}
}
