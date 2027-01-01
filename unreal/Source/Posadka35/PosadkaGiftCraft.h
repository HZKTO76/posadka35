// №82. Кофейное окно «Привала». Все детали используют вершинную MI_1.
#pragma once
#include "PosadkaGiftProps.h"
#include "PosadkaGiftSet.h"

namespace PosadkaGift
{
namespace Set::Detail
{
inline void Cage(Mesh& M)
{
    Shell(M,{119.,185.,231.},Axis::Face,26.,18.,3.3,5.4,Hinge,5,.68);
    M.Part({116.,185.,231.},Axis::Face,2.5,0.,10,{{0.,8.,-56.,Steel},{2.,7.97,0.,Steel},
        {2.42,7.,46.,Hinge},{4.,6.2,19.,Butter},{8.,5.1,28.,Butter},{10.,2.6,56.,Butter},{10.22,1.,81.,Butter}});
    for (int I=-2;I<=2;++I)
        Tube(M,Brass,.28,8,4.,{{113.,176.,231.+I*2.45},{105.,177.,231.+I*2.45},
            {105.,193.,231.+I*2.45},{113.,194.,231.+I*2.45}});
    Tube(M,Hinge,.93,9,5.,{{116.,185.,239.},{116.,185.,247.},{116.,28.,247.},{116.,28.,232.},{85.,28.,232.},{85.,28.,221.}});
    for (double Y:{-63.,63.})
    {
        Tube(M,Steel,1.41,10,0.,{{85.,Y,221.},{85.,Y,255.}});
        Shell(M,{85.,Y,220.},Axis::Top,9.,17.,3.07,1.27,Hinge);
    }
    Shell(M,{85.,0.,220.},Axis::Bottom,154.,24.,3.4,1.32,Steel,4,.78);
    Shell(M,{85.,0.,216.6},Axis::Bottom,147.,19.,4.11,3.59,Butter,7,1.77);
    for (double S:{-1.,1.}) for (double Y:{28.,70.})
        Shell(M,{85.,S*Y,217.},Axis::Bottom,1.42,20.,4.8,.68,Nickel,3,.39);
}

inline Mesh Fittings()
{
    Mesh M;
    for (double Y:{130.,238.})
        Shell(M,{119.,Y,110.},Axis::Face,8.,220.,3.,.63,Hinge);
    Shell(M,{118.1,184.,110.},Axis::Face,101.,220.,1.55,.94,Wash);
    Shell(M,{116.6,184.,156.},Axis::Face,89.,94.,1.2,.51,Tar);
    for (double S:{-1.,1.})
    {
        Stroke(M,{115.11,184.+21.*S,156.},.71,39.,87.,Navy);
        Stroke(M,{114.32,184.+21.*S,164.},1.6,43.,2.5,Trim);
        for (int I=-1;I<=1;++I)
            Stroke(M,{114.,184.+21.*S,187.+3.*I},.36,38.,.48,Hinge);
    }
    Plaque(M,{116.54,184.,16.},95.,26.,1.78,1.47,Trim);
    for (double Z:{42.,168.,203.})
        Tube(M,Hinge,1.43,12,0.,{{114.,134.,Z-4.},{114.,134.,Z+4.}});
    Plaque(M,{116.51,192.,96.},7.,19.,1.37,1.04,Brass);
    Disk(M,{115.,192.,92.},1.9,.51,Steel,6);
    Stroke(M,{114.46,192.,92.},.16,.54,2.14,Ebony);
    Tube(M,Nickel,1.07,15,3.,{{115.,192.,100.},{108.2,192.,100.},{108.2,178.,100.}});
    Plaque(M,{116.53,180.,67.},64.,46.,1.22,2.41,Spruce);
    Plaque(M,{115.24,180.,67.},58.,40.,.8,1.96,Wash);
    Plaque(M,{114.61,184.,154.},51.,14.,1.26,1.22,Glaze);
    Type(M,{113.23,184.,154.},U"НА СЕБЯ",5.92,Spruce,false);
    Cage(M);
    return M;
}

inline void Tea(Mesh& M,double S)
{
    const Point P{88.,43.*S,104.};
    M.Part(P,Axis::Top,0.,0.,16,{{0.,3.7,-66.,Steel},{.14,3.97,-22.,Steel},
        {.43,3.97,16.,Nickel},{.72,3.56,33.,Hinge},{1.4,3.42,-3.,Steel},
        {1.54,3.58,-23.,Nickel},{1.77,3.61,9.,Nickel},{2.1,3.44,32.,Brass},
        {6.44,3.51,-1.,Brass},{6.59,3.65,-24.,Nickel},{6.97,3.65,16.,Nickel},
        {7.19,3.48,55.,Steel},{7.23,3.31,76.,Steel},
        {7.28,3.3,-3.,Clay},{9.38,3.53,-5.,Clay},{9.55,3.58,-19.,Glaze},
        {10.64,3.62,-2.,Glaze},{10.87,3.57,41.,Porcelain},{10.91,3.48,90.,Porcelain},
        {10.86,3.31,126.,Glaze},{9.63,3.19,177.,Glaze},{9.51,3.12,111.,Lacquer},
        {9.49,2.89,90.,Finish{0x581e04,.14f,.012f}}});
    for (int K=0;K<22;++K)
    {
        const double A=K*Pi/11.;
        Tube(M,K%2 ? Gilt:Nickel,.121,7,0.,{{88.+3.44*std::cos(A),43.*S+3.44*std::sin(A),106.},
            {88.+3.51*std::cos(A),43.*S+3.51*std::sin(A),110.5}});
    }
    Tube(M,Nickel,.368,12,.99,{{88.,46.42*S,106.},{88.,48.*S,106.6},
        {88.,49.6*S,111.},{88.,48.85*S,112.35},{88.,46.4*S,110.6}});
    Plaque(M,{84.66,43.*S,108.4},4.72,3.65,.54,1.66,Brass);
    Pen{M,{84.08,43.*S,108.4}}.Star(1.42,Glaze);
}

inline void Key(Mesh& M,double D)
{
    const auto A=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Top,3.52,6.3,.49,1.74,D>0. ? Vermilion:Wash,8,.19);
    Shell(M,{-.37,0.,.488},Axis::Top,2.92,4.85,.08,1.41,Glaze,7);
    Pen{M,{-.39,0.,.595},true}.Text(D>0. ? U"3":U"2",2.44,Ink);
    Shell(M,{2.46,0.,.51},Axis::Top,.66,.66,.063,.33,Brass);
    Tube(M,Nickel,.089,8,.39,{{2.46,0.,.54},{2.46,0.,.83},{3.96,0.,.83},{3.96,0.,.23}});
    Shell(M,{4.7,0.,.04},Axis::Top,2.11,2.78,.35,.84,Brass,7,.11);
    Shell(M,{7.21,0.,.054},Axis::Top,.81,3.64,.27,.14,Brass);
    Stroke(M,{7.3,.19,.336},2.76,.16,.04,GoldLeaf);
    for (int I=0;I<4;++I) Stroke(M,{6.31+.65*I,-.48,.21},.34,.47+.15*std::sin(I*5.),.22,Gilt);
    Yaw(M,A,{76.,2.72*D,104.01},D*13.);
}

inline Mesh Table()
{
    Mesh M;
    Tea(M,-1.);Tea(M,1.);
    Key(M,-1.);Key(M,1.);
    // Кромка блюдца нависает над кончиками ключей, номера на виду.
    M.Part({88.5,2.,104.},Axis::Top,0.,0.,18,{{0.,3.,-90.,Glaze},
        {.14,3.21,-9.,Glaze},{.4,3.42,-40.,Porcelain},{1.21,6.9,-62.,Porcelain},
        {1.38,7.14,-22.,Porcelain},{1.57,7.17,29.,Porcelain},{1.69,7.01,72.,Wash},
        {1.63,6.81,117.,Glaze},{.82,3.36,107.,Glaze},{.76,3.14,91.,Porcelain}});
    M.Part({96.,76.,104.},Axis::Top,0.,0.,11,{{0.,5.,-60.,Rubber},{.35,5.39,-26.,Rubber},
        {2.,5.39,0.,Rubber},{2.4,5.17,37.,Steel},{21.,5.17,0.,Wash},
        {23.,4.86,21.,Steel},{24.,4.37,34.,Steel},{24.1,4.1,72.,Tar},
        {25.,4.09,0.,Tar},{25.22,4.78,-42.,Nickel},{31.,4.78,0.,Trim},
        {31.5,4.31,60.,Nickel}});
    Tube(M,Tar,.94,12,2.12,{{96.,81.,109.},{96.,85.14,109.},
        {96.,86.2,125.},{96.,81.,125.}});
    return M;
}

// Маленькая наклейка на опущенной секции. Слова и рисунок кота
// на оконной ленте, у пролитого кофе — обведённая кружка.
inline void Sticker(Mesh& M)
{
    const auto Begin=M.Vertices.size();
    Shell(M,{},Axis::Face,32.,15.1,.053,1.47,Glaze,5,.022);
    Plaque(M,{-.054,0.,0.},31.4,14.5,.036,1.18,Spruce);
    Plaque(M,{-.096,0.,0.},30.84,13.96,.038,1.02,Glaze);
    Type(M,{-.156,4.93,3.54},U"НАТАШ",2.63,Spruce,false);
    Type(M,{-.156,4.93,.03},U"МЫ ВСЁ",1.82,Ink,false);
    Type(M,{-.156,4.93,-3.65},U"УРОНИЛИ",2.42,Vermilion,false);
    const Pen Cat{M,{-.157,-9.82,1.2}};
    Cat.Line(.4,Ink,{{-4.,-.3},{-3.44,4.52},{-1.5,2.84},{1.4,2.84},{3.2,4.68},
        {4.,.1},{3.61,-1.66},{1.83,-2.5},{-.64,-2.71},{-3.34,-1.81},{-4.,-.25}});
    Cat.Line(.35,Ink,{{-.46,-.82},{.1,-1.32},{.66,-.82}});
    for (double S:{-1.,1.})
    {
        Disk(M,{-.16,-9.82+S*1.62,1.47},.68,.023,GoldLeaf,5);
        Disk(M,{-.19,-9.82+S*1.62,1.47},.42,.023,Ink,4);
        for (double Z:{-.78,-1.37})
            Cat.Line(.19,Ink,{{S*2.49,Z},{S*4.85,Z-.38}});
    }
    Cat.Line(.42,Ink,{{-1.1,-3.13},{-.1,-6.11},{3.6,-5.11},{2.6,-2.87},{-1.24,-3.11}});
    Cat.Line(.26,Ink,{{.8,-3.04},{1.1,-2.32},{1.9,-2.25},{2.2,-2.95}});
    Cat.Line(.53,Ash,{{-.3,-5.37},{-1.7,-6.17},{-4.1,-6.15}});
    // Неровно наклеена поверх шторки, повернута вокруг своей нормали.
    for (auto J=Begin;J<M.Vertices.size();++J)
    {
        auto& V=M.Vertices[J];
        for (float* P:{V.Position,V.Normal})
        {
            const double Y=P[1],Z=P[2];
            P[1]=float(Y*std::cos(.076)-Z*std::sin(.076));
            P[2]=float(Z*std::cos(.076)+Y*std::sin(.076));
        }
    }
    Yaw(M,Begin,{113.26,-51.,146.},0.);
}

inline Mesh Signs()
{
    Mesh M;
    Shell(M,{-46.,0.,259.},Axis::Face,315.,44.,6.5,2.84,GoldLeaf,6,.94);
    Shell(M,{-52.4,0.,259.},Axis::Face,311.,40.,1.2,1.38,Spruce,5,.53);
    for (double S:{-1.,1.})
    {
        Tube(M,Brass,.46,8,1.77,{{-54.2,-150.,17.6*S+259.},{-54.2,150.,17.6*S+259.}});
        for (double Z:{245.,273.}) Bolt(M,-53.66,S*149.,Z);
    }
    Type(M,{-53.92,-98.,259.},U"КАФЕ",18.4,Glaze,false);
    Type(M,{-53.92,47.,259.},U"ПРИВАЛ",27.4,Butter,false);
    Disk(M,{-53.94,-47.,259.},2.43,.78,Clay,7);
    Shell(M,{118.12,0.,233.},Axis::Face,193.,30.,10.8,2.94,Spruce,6,.88);
    Shell(M,{107.28,0.,233.},Axis::Face,189.,26.,1.12,2.51,GoldLeaf,5,.42);
    Shell(M,{106.13,0.,233.},Axis::Face,187.,24.,.78,1.93,Spruce,4,.26);
    Type(M,{105.14,0.,233.},U"ПРИВАЛ",16.,Glaze,false);
    for (double S:{-1.,1.})
    {
        for (int I=-1;I<=1;++I)
            Tube(M,GoldLeaf,.49,10,0.,{{104.98,55.*S,233.+I*4.},{104.98,(84.-6.*std::abs(I))*S,233.+I*4.}});
        for (double Z:{226.,240.}) Bolt(M,105.28,S*89.,Z);
    }
    // Расписание с двумя сменами, скобы бумажного пакета и столбик цен.
    Shell(M,{118.,-170.,137.},Axis::Face,62.,77.,3.14,3.1,Elm,5,.53);
    Shell(M,{114.82,-170.,137.},Axis::Face,58.,73.,.51,1.18,Tar,4);
    Type(M,{114.24,-170.,164.},U"МЕНЮ",6.39,Glaze,false);
    Pen{M,{114.23,-170.,157.}}.Line(.38,Clay,{{-23.,0.},{23.,0.}});
    constexpr std::u32string_view Menu[]={U"ЧАЙ",U"КОФЕ",U"МОРС",U"ШАУРМА",U"ПИРОГ"};
    constexpr std::u32string_view Prices[]={U"25",U"45",U"35",U"120",U"55"};
    for (int I=0;I<5;++I)
    {
        const double Z=149.-I*8.;
        Type(M,{114.24,-193.+1.97*Menu[I].size(),Z},Menu[I],4.1,Glaze,false);
        Type(M,{114.24,-152.,Z},Prices[I],4.16,Butter,false);
        Stroke(M,{114.21,-159.,Z},.029,.57,.43,Clay);
    }
    Type(M,{114.24,-170.,108.},U"БЕЗ ВЫХОДНЫХ",3.25,Glaze,false);
    Sticker(M);
    return M;
}
}

inline Set::Mesh SetPiece(int I)
{
    using namespace Set::Detail;
    switch (I)
    {
    case Facade:return Walls();
    case Apron:return Porch();
    case Window:return Hatch();
    case Hardware:return Fittings();
    case Service:return Table();
    case Board:return Signs();
    case Shadow:return Frost();
    default:return {};
    }
}
}
