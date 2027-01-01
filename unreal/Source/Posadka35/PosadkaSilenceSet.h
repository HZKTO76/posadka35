// №76 «Тишина в эфире». Знакомый бокс клуба и переносной пульт.
// Отдельно двигаются обе клавиши, указатели, фейдер, штекер с проводом.
#pragma once
#include "PosadkaSilenceProps.h"
#include "PosadkaAdvanceSet.h"
#include "PosadkaApronSet.h"
#include "PosadkaLatchSet.h"

namespace PosadkaSilence::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStudio::Set::Detail;
using PosadkaAdvance::Set::Detail::Rim;
constexpr Finish Graphite{0x181c23,.45f,.23f},Tape{0xedcb80,.71f,.004f},
    Coral{0xe42812,.35f,.06f},Teal{0x167882,.36f,.04f},Jack{0x725428,.26f,.67f};

inline void Console76(Mesh& M)
{
    Trestles(M);
    // Откидной блок на четырёх ножках. Три линии развязаны на корпусе.
    for (double Y:{-29.,29.}) for (double X:{42.,86.})
        Plaque(M,{X,Y,100.},4.,4.,.6,1.96,Rubber,6,Axis::Top);
    Shell(M,{64.,0.,100.51},Axis::Top,70.,56.,4.2,1.71,Panel,5,.43);
    Shell(M,{64.,0.,104.59},Axis::Top,69.4,55.47,.41,1.48,Graphite,6,.13);
    Shell(M,{79.,0.,104.87},Axis::Top,68.,26.,14.1,1.51,Aquamarine,5,.37);
    for (double S:{-1.,1.})
    {
        Shell(M,{64.,35.74*S,100.31},Axis::Top,1.87,56.12,6.26,.77,Lacquer,4,.31);
        const auto N=M.Vertices.size();
        Meter(M,17.*S);
        Yaw(M,N,{-22.5,0.,0.},0.);
        for (int J=0;J<15;++J)
            Stroke(M,{78.,S*(7.2+1.48*J),119.01},11.7,.66,.092,Ebony);
        for (double X:{69.,89.}) Crosshead(M,{X,S*28.,118.98});
        for (double X:{39.,62.}) Crosshead(M,{X,31.*S,105.});
        for (double Y:{24.,31.})
        {
            const auto A=M.Vertices.size();
            DialKnob(M,58.,S*Y,Y*.52+S,S<0. ? Teal:Coral);
            Yaw(M,A,{0.,0.,4.},0.);
        }
        // Под клавишей впаянная рамка и сменная полоса для подписей.
        const double Y=15.*S;
        Shell(M,{45.,Y,104.96},Axis::Top,11.,9.,.76,1.32,Steel,5,.23);
        Shell(M,{45.,Y,105.58},Axis::Top,10.23,8.22,.26,1.17,Ebony,5,.11);
        Plaque(M,{53.,Y,105.},9.56,2.04,.38,.55,Trim,5,Axis::Top);
        for (int I=-3;I<=3;++I)
            Stroke(M,{53.,Y+1.17*I,105.4},1.09,.86,.07,S<0. ? Aquamarine:Maroon);
        Plaque(M,{59.,Y,105.},10.7,4.37,.091,.15,Tape,3,Axis::Top);
        Type(M,{59.,Y,105.112},S<0 ? U"КАНАЛ 1":U"КАНАЛ 2",1.64,Bank);
        for (int J=0;J<9;++J)
            Stroke(M,{43.+.87*J,28.*S,105.045},.43,6.42,.09,Ebony);
    }
    Type(M,{65.92,0.,111.5},U"БПАН",2.35,Cream,false);
    Type(M,{65.9,0.,108.2},U"35",2.43,Lemon,false);
    Plaque(M,{50.5,0.,104.99},1.51,17.4,.13,.72,Steel,5,Axis::Top);
    Plaque(M,{50.5,0.,105.08},.89,16.88,.083,.425,Ebony,5,Axis::Top);
    for (int J=0;J<21;++J)
    {
        const double X=44.+.65*J;
        for (double S:{1.,-1.})
            Stroke(M,{X,S*3.7,105.024},J%5 ? .066:.14,J%5 ? 1.41:2.29,.047,J>17 ? Coral:Cream);
    }
    Type(M,{61.,0.,105.032},U"0",1.83,Cream);
    Type(M,{40.,0.,105.032},U"СТОП",1.39,Frost);
    // TRS на задней панели с контактной шайбой и тёмным каналом гнезда.
    M.Part({91.94,18.,112.},Axis::Back,0.,0.,9,{{0.,2.19,-35.,Trim},{.23,2.13,11.,Steel},
        {.42,1.79,54.,Nickel},{.43,.48,90.,Nickel},{.44,.39,85.,Ebony}});
    for (double S:{-1.,1.})
        M.Part({91.97,18.+S*3.3,112.},Axis::Back,0.,0.,6,{{0.,.47,-27.,Steel},{.21,.42,63.,Nickel}});
    Tube(M,Wire,.42,8,3.2,{{91.,-25.,108.},{98.,-25.,108.},{103.,-31.,100.53},
        {103.,-85.,100.53},{103.,-96.,100.53},{103.,-96.,.67},{191.,-96.,.67},{213.,-234.,.67}});
    for (int J=0;J<4;++J)
        M.Part({92.+.94*J,-25.,108.},Axis::Back,0.,0.,6,{{0.,1.32-.14*J,-33.,Trim},
            {.82,1.29-.14*J,25.,J ? Rubber:Steel}});
}

inline void Control(Mesh& M,bool First)
{
    Shell(M,{},Axis::Top,9.6,7.64,1.21,1.1,First ? Teal:Coral,6,.34);
    Shell(M,{0.,0.,1.17},Axis::Top,9.17,7.28,.19,.92,First ? Aquamarine:Carmine,5,.08);
    Type(M,{0.,0.,1.37},First ? U"1":U"2",4.72,WarmWhite);
    for (double S:{-1.,1.}) for (int J=-2;J<=2;++J)
        Stroke(M,{.73*J,3.48*S,1.385},.24,.86,.052,First ? Teal:Coral);
}
inline void LineOut(Mesh& M)
{
    // Два изолирующих пояса штекера и плетёный провод. Запас уходит
    // с края стола на пол. Конец подбирается вместе с разъёмом.
    M.Part({},Axis::Back,0.,0.,11,{
        {-3.12,.21,-52.,Jack},{-2.81,.35,-12.,Gilt},{-2.42,.28,19.,Jack},
        {-2.05,.32,-11.,Gilt},{-1.91,.32,0.,Rubber},{-1.33,.32,0.,Jack},
        {-1.15,.32,0.,Rubber},{.46,.32,0.,Gilt},{.47,1.38,-77.,Nickel},
        {.89,1.49,-12.,Steel},{1.22,1.47,4.,Nickel},{1.31,1.41,19.,Coral},
        {1.96,1.4,7.,Coral},{2.22,1.55,-31.,Trim},{7.68,1.54,0.,Trim},
        {8.28,1.08,42.,Nickel},{10.11,.64,28.,Rubber}});
    for (int J=0;J<15;++J)
        M.Part({},Axis::Back,0.,0.,7,{{2.28+.35*J,1.54,-28.,Panel},
            {2.39+.35*J,1.61,0.,Panel},{2.5+.35*J,1.54,32.,Panel}});
    Tube(M,Wire,.41,10,5.42,{{9.88,0.,0.},{13.,0.,0.},{15.,10.,-3.},{9.,23.,-11.47},
        {1.,43.,-11.47},{5.,68.,-11.47},{6.,79.,-11.47},{6.,80.,-111.37},
        {64.,104.,-111.37},{132.,86.,-111.37}});
    for (int J=0;J<4;++J)
        M.Part({},Axis::Back,0.,0.,6,{{8.5+.45*J,1.08-.09*J,-29.,Rubber},
            {8.69+.45*J,1.06-.09*J,28.,Panel}});
}

inline void Keyring(Mesh& M)
{
    Rim(M,{0.,0.,.54},1.48,.123,Steel,52);
    Rim(M,{0.,0.,.79},1.48,.12,Nickel,52);
    for (int J=0;J<2;++J) PosadkaLatch::Set::Metal::Key(M,J,J ? 131.:74.);
    // Брелок с тем же номером, что отлит на крышке телефона.
    Shell(M,{.1,-4.17,.04},Axis::Top,6.16,4.24,.63,1.13,Carmine,6,.22);
    Plaque(M,{.1,-4.36,.65},5.32,3.49,.14,1.28,Brass,6,Axis::Top);
    Plaque(M,{.1,-4.36,.78},5.06,3.18,.13,1.11,Maroon,6,Axis::Top);
    Type(M,{.1,-4.36,.945},U"35",2.34,WarmWhite);
    Tube(M,Nickel,.16,8,.38,{{.1,-1.14,.91},{.1,-1.75,1.05},{.1,-2.14,.48}});
}
inline void Drying(Mesh& M)
{
    // Мокрая стропа у щитка, подвешенная за стальной крюк.
    Tube(M,Nickel,.94,9,3.,{{112.,-242.,163.},{112.,-221.,163.},{112.,-221.,170.}});
    for (double Y:{-230.,-227.,-224.})
        Tube(M,Y<-227. ? Carmine:Coral,1.45,11,7.31,{{91.,Y,85.},{97.,Y,127.},
            {108.,Y,165.},{116.,Y,165.},{133.,Y,109.},{128.,Y,60.},{116.,Y,47.},
            {99.,Y,54.},{91.,Y,85.}});
    for (double Y:{-226.,-222.})
        Tube(M,Tape,.27,8,7.3,{{90.,Y,85.},{96.,Y,127.},{107.,Y,165.},
            {115.,Y,165.},{132.,Y,109.}});
    Tube(M,Steel,1.23,11,4.5,{{116.,-224.,47.},{113.,-224.,39.},{121.,-224.,34.},{125.,-224.,41.}});
}
}
inline Mesh Piece(const Take&,int I)
{
    using namespace Detail;
    Mesh M;
    switch (I)
    {
    case PosadkaSilence::Garage:return PosadkaAdvance::Set::Room();
    case PosadkaSilence::Desk:Console76(M);break;
    case Memorial:Keyring(M);break;
    case PosadkaSilence::Headset:PosadkaApron::Set::Detail::Headset(M);break;
    case Phone:return PosadkaStory::Handset::Build();
    case Tow:Drying(M);break;
    case KeyOne:case KeyTwo:Control(M,I==KeyOne);break;
    case LampOne:case LampTwo:
        for (int J=-3;J<=3;++J)
            Shell(M,{0.,1.17*J,.082},Axis::Top,.82,1.04,.15,.18,I==LampOne ? Ice:Lemon,4,.056);
        break;
    case Fader:return PosadkaStudio::Set::Slider();
    case Plug:LineOut(M);break;
    default:break;
    }
    return M;
}
}
