// №70 «Заявки до полуночи». В бокс возвращаются стойка №68 и пачки
// из кассы №59. Экран, плёнка, металл и бумага используют каналы MI_1.
#pragma once
#include "PosadkaMidnightProps.h"
#include "PosadkaLeftSet.h"
#include "PosadkaFundSet.h"

namespace PosadkaMidnight::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStudio::Set::Detail;
using PosadkaAdvance::Set::Detail::Rim;
constexpr Finish InkBlue{0x102b57,.78f,.003f},BodyGlass{0x030813,.53f,.021f},
    GoldInk{0xce8449,.57f,.14f},Cool{0x62dcfc,.45f,.028f},Line{0x73a5a5,.93f,.003f};

inline void Board(Mesh& M)
{
    // Корпус на резиновых ножках, две входные линии с ребристыми
    // регуляторами, предохранительная скоба над кнопкой и индикатор.
    for (double S:{-1.,1.}) for (double X:{44.,74.})
        Plaque(M,{X,-34.+10.*S,92.},3.,3.,.72,1.49,Rubber,6,Axis::Top);
    Shell(M,{59.,-34.,92.57},Axis::Top,27.,37.,3.52,1.54,Panel,5,.46);
    Shell(M,{59.,-34.,95.93},Axis::Top,27.15,37.12,.61,1.54,Nickel,5,.21);
    Shell(M,{59.,-34.,96.43},Axis::Top,26.74,36.54,.51,1.43,Trim,5,.18);
    for (double S:{-1.,1.})
    {
        for (double X:{42.67,75.33}) Crosshead(M,{X,-34.+11.47*S,96.94});
        Tube(M,Nickel,.36,7,1.25,{{45.,-34.+6.9*S,96.83},{45.,-34.+6.9*S,99.35},
            {53.,-34.+6.9*S,99.35},{53.,-34.+6.9*S,96.83}});
        const double Y=-34.+8.32*S;
        M.Part({68.,Y,96.94},Axis::Top,0.,0.,9,{{0.,2.61,0.,Steel},{.56,2.61,0.,Steel},
            {.69,2.24,62.,Foil},{3.88,2.24,0.,Rubber},{4.11,2.01,45.,Nickel}});
        for (int K=0;K<26;++K)
        {
            const double A=K*Pi/13.,U=std::cos(A),V=std::sin(A);
            Tube(M,Panel,.13,5,0.,{{68.+2.21*U,Y+2.21*V,97.69},{68.+2.21*U,Y+2.21*V,100.67}});
            if (U>-.67) Stroke(M,{68.+3.21*U,Y+3.21*V,96.98},.21,.21,.08,Cream);
        }
        Pen{M,{68.,Y,101.07},true}.Line(.23,Bank,{{0.,0.},{1.47*S,.74}});
        Tube(M,Wire,.29,8,2.45,{{77.36,Y,94.61},{84.,Y,94.61},{91.,Y+S*3.,92.38},
            {109.,Y+S*7.,92.38},{124.,Y+S*7.,92.38},{124.,Y+S*7.,61.}});
        for (int K=0;K<6;++K)
            Disk(M,{78.06+.66*K,Y,94.61},K<2 ? 1.02:.71,.64,K==0 ? Nickel:Rubber,6);
    }
    Plaque(M,{68.,-34.,96.94},7.51,13.61,.24,.61,BodyGlass,4,Axis::Top);
    for (int J=0;J<10;++J)
        for (double S:{-1.,1.})
            Stroke(M,{63.11+J*1.08,-34.+1.67*S,97.23},.63,2.18,.11,
                J<5 ? Aquamarine:J<8 ? GoldInk:Carmine);
    Plaque(M,{58.,-34.,96.93},17.5,4.68,.16,.43,Carmine,4,Axis::Top);
    const Pen Sign{M,{58.,-39.1,97.12},true};
    Sign.Line(.49,WarmWhite,{{-1.06,.95},{-.59,1.55},{.54,1.55},{1.,.99},{1.,-1.},
        {.39,-1.55},{-.56,-1.55},{-1.05,-.97}});
    Sign.Line(.49,WarmWhite,{{-.47,0.},{1.,0.}});
    Type(M,{58.,-32.31,97.12},U"ФИР",3.17,WarmWhite);
    Rim(M,{49.,-34.,96.96},4.91,.37,Nickel,64);
    Rim(M,{49.,-34.,97.09},4.27,.26,Rubber,56);
    Type(M,{49.,-44.,96.97},U"1",2.48,Foil);
    Type(M,{49.,-24.,96.97},U"2",2.48,Foil);
}

inline void Phones(Mesh& M,bool Inbox)
{
    // Стекло в бортике чехла. Первая заявка пришла со смены.
    const double Y=Inbox ? 32.:-9.,W=Inbox ? 16.4:8.44,H=Inbox ? 8.44:16.4;
    if (!Inbox)
    {
        // Царёв положил телефон на кошелёк, чтобы край пульта
        // не упирался в основание ладони при записи голосового.
        Shell(M,{52.,Y,89.},Axis::Top,11.72,19.77,.57,1.19,Leather,5,.24);
        Shell(M,{52.,Y,89.52},Axis::Top,11.43,19.32,1.54,1.13,Oxide,5,.31);
        Shell(M,{52.,Y,90.96},Axis::Top,11.77,19.81,1.58,1.19,Leather,5,.39);
        for (int J=0;J<28;++J) for (double S:{-1.,1.})
            Stroke(M,{44.17+.58*J,Y+S*5.54,92.54},.28,.049,.068,GoldInk);
    }
    else Shell(M,{52.,Y,92.},Axis::Top,W+2.64,H+2.64,.61,1.31,Weave,5,.16);
    Shell(M,{52.,Y,92.53},Axis::Top,W+.36,H+.36,1.13,1.29,Inbox ? Cobalt:Leather,6,.34);
    Shell(M,{52.,Y,93.51},Axis::Top,W,H,.36,1.19,Nickel,6,.16);
    Plaque(M,{52.,Y,93.84},W-.31,H-.31,.13,1.07,BodyGlass,6,Axis::Top);
    for (int K=0;K<6;++K)
        Stroke(M,{51.08+.36*K,Y-W*.5+1.,93.999},.16,.33,.057,Trim);
    for (double X:{52.,54.})
        Shell(M,{X,Y+W*.5,92.99},Axis::Top,.69,1.66,.43,.19,Steel,3,.085);
    if (Inbox)
    {
        Type(M,{54.23,Y,94.},U"ЗАЯВКИ",1.29,Cool);
        Stroke(M,{53.13,Y,94.},.054,12.11,.04,Aquamarine);
        Type(M,{52.,Y,94.},U"С ДОЧКОЙ",1.11,Cream);
        Type(M,{50.53,Y,94.},U"СО СМЕНЫ",.91,Frost);
        Stroke(M,{48.81,Y,94.},.16,4.11,.044,Foil);
    }
    else
    {
        Type(M,{57.,Y,94.},U"ЗАПИСЬ",.85,Cream);
        for (int J=0;J<21;++J)
            Stroke(M,{54.,Y+(J-10)*.25,94.},.39+1.56*std::abs(std::sin(J*2.78)),.149,.041,Cool);
        Rim(M,{49.,Y,94.},1.62,.125,Foil,32);
        Plaque(M,{49.,Y,93.99},2.21,2.21,.02,1.1,Carmine,6,Axis::Top);
    }
}

inline void Book(Mesh& M,bool Rental)
{
    Shell(M,{},Axis::Top,19.02,29.,.23,.43,Aquamarine,4,.085);
    Shell(M,{0.,.1,.21},Axis::Top,18.21,28.41,.81,.3,Cream,4,.071);
    Noise G{70351};
    for (int J=0;J<4;++J)
        Stroke(M,{0.,.09,.36+J*.135},28.44,18.22,.037,Shade(Cream,.53+.32*G.Next()));
    for (int J=0;J<12;++J)
    {
        const double X=-12.1+J*2.2;
        Tube(M,Steel,.108,6,.44,{{X,-9.55,.12},{X,-9.55,1.49},{X,-8.32,1.49},{X,-8.32,.22}});
    }
    for (int J=0;J<10;++J) Stroke(M,{-11.18+J*2.19,.5,1.04},.043,15.14,.031,Line);
    Stroke(M,{0.,-5.86,1.042},26.47,.059,.033,Carmine);
    Type(M,{11.36,.39,1.07},U"КАССА",2.32,InkBlue);
    Type(M,{7.39,.77,1.07},Rental ? U"АРЕНДА ДК":U"СВОЙ КЛУБ",1.42,InkBlue);
    Type(M,{3.42,.5,1.07},Rental ? U"50 000":U"0",2.04,Carmine);
    for (int J=0;J<3;++J)
    {
        const double X=-1.7-J*2.19;
        Pen{M,{X,.6,1.07},true}.Line(.085,InkBlue,
            {{-5.8,-.13},{-5.,.78},{-4.3,-.11},{-3.1,.61},{-3.,0.},{-.34+G.Next(),.22}});
        Stroke(M,{X,.53+G.Next()+4.,1.09},.12,3.+G.Next(),.054,InkBlue);
    }
}
}

inline Mesh Piece(const Take& V,int I)
{
    using namespace Detail;
    Mesh M;
    switch (I)
    {
    case Garage:return PosadkaAdvance::Set::Room();
    case Bench:PosadkaAdvance::Set::Detail::Surface(M);break;
    case Mike:PosadkaLeft::Set::Detail::Stand(M);break;
    case Console:Board(M);break;
    case Requests:
        Phones(M,true);
        for (int J=0;J<2;++J)
        {
            const auto A=M.Vertices.size();
            PosadkaFund::Set::Detail::Bundle(M,{0.,0.,7.54},J);
            Yaw(M,A,{69.+10.*J,32.+2.*J,90.98},J ? -6.:3.);
        }
        break;
    case Recorder:Phones(M,false);break;
    case Ledger:Book(M,V.Club==1);break;
    case Button:
        M.Part({},Axis::Top,0.,0.,11,{{-.82,3.87,0.,Trim},{1.11,3.85,0.,Carmine},
            {1.44,3.61,38.,Record},{1.68,3.21,62.,Rose}});
        break;
    case Lamp:Rim(M,{0.,0.,1.59},3.59,.192,WarmWhite,54);break;
    case RecordLamp:Plaque(M,{0.,0.,-.052},2.26,2.26,.066,1.121,Rose,6,Axis::Top);break;
    case Cursor:Stroke(M,{0.,5.96,.036},.71,.35,.072,Cool);break;
    default:break;
    }
    return M;
}
}
