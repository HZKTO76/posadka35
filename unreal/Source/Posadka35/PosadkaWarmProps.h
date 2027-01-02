// №37. Крупные планы. Термолента 80 мм, стакан 250 мл, диктофон из мотеля.
// Низ каждой детали на Z=0. Одинаковая геометрия в движке и в экспортёре.
#pragma once
#include "PosadkaBronze.h"
#include "PosadkaStarletCraft.h"
#include "PosadkaWarmStage.h"
#include "PosadkaWarmParcel.h"
#include "PosadkaWarmInterior.h"

namespace PosadkaWarm::Props
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
inline Mesh Slip(bool Drawing,bool Return)
{
    Mesh M;
    constexpr Finish Stock{0xece0c1,.86f,0.f},Print{0x393535,.83f,0.f},Ball{0x102877,.44f,.03f};
    Plaque(M,{},8.,15.,.037,.042,Stock,3,Axis::Top);
    Pen P{M,{0.,0.,.049},true};
    P.Line(.043,Print,{{-3.52,5.27},{3.52,5.27}});
    Pen{M,{6.22,0.,.049},true}.Text(U"КАССА 02",.74,Print);
    Pen{M,{4.38,0.,.049},true}.Text(Return ? U"37 214" : U"8 000",.95,Print);
    if (Return)
    {
        Pen{M,{1.67,0.,.049},true}.Text(U"ВО ВРАТ",.78,Maroon);
        P.Line(.104,Maroon,{{-1.01,1.92},{-.9,2.06},{-.6,2.06},{-.51,1.92},{-.57,1.74},{-.76,1.69}});
        P.Line(.104,Maroon,{{-.76,1.69},{-.53,1.61},{-.51,1.45},{-.62,1.28},{-.91,1.28},{-1.01,1.39}});
        Pen{M,{-.36,0.,.049},true}.Text(U"14 02",.66,Print);
        P.Line(.18,Maroon,{{-3.51,-2.6},{3.43,2.76}});
        P.Line(.18,Maroon,{{3.44,-2.22},{-3.65,2.67}});
    }
    else if (Drawing)
    {
        // Контур зимородка с вывески. Штриховка пера, волна и ветка.
        P.Line(.136,Ball,{{-3.43,1.51},{-1.46,2.02},{-.98,2.75},{-.25,3.01},{.68,2.66},
            {1.13,1.93},{.97,1.53},{1.54,.54},{1.74,-.45},{2.93,-2.14},{1.84,-1.82}});
        P.Line(.13,Ball,{{-3.42,1.52},{-1.14,1.59},{-1.47,.54},{-1.26,-.66},{-.53,-1.37},{.52,-1.48},{1.32,-1.23}});
        P.Line(.117,Ball,{{1.86,-1.88},{1.26,-1.18},{.38,-.59},{-.39,.46},{-.27,1.04},{.32,1.13},{1.15,.43}});
        P.Line(.21,Ball,{{-.78,2.25},{-.48,2.31}});
        for (int I=0;I<3;++I) P.Line(.092,Ball,{{.07+.27*I,.75},{1.25+.24*I,-.89}});
        for (double U:{-.35,.27}) P.Line(.14,Ball,{{U,-1.4},{U-.15,-1.94},{U-.52,-2.23}});
        P.Line(.15,Ball,{{-2.71,-2.32},{-.55,-2.12},{2.38,-2.47}});
        P.Line(.11,Ball,{{-3.24,-3.61},{-2.17,-3.33},{-.27,-3.7},{1.16,-3.25},{2.11,-3.58},{3.34,-3.28}});
    }
    for (int I=0;I<48;++I)
    {
        const double Y=-3.34+I*.142;
        P.Line(.029+.022*((I*17+I/7)%5),Print,{{Y,-6.64},{Y,-5.27}});
    }
    P.Line(.052,Print,{{-3.4,-4.75},{3.4,-4.75}});
    if (!Return)
    {
        M.Part({-6.,5.54,.55},Axis::Back,0.,0.,8,{{0.,.09,-60.,Ink},{.93,.39,-13.,Silk},
            {1.,.43,0.,Ball},{9.6,.43,0.,Jade},{9.7,.55,-31.,Ball},{13.,.55,0.,Ball},{13.21,.35,73.,Ink}});
        Plaque(M,{4.9,5.54,1.02},.26,3.73,.19,.12,Ball,4,Axis::Top);
    }
    return M;
}
inline Mesh Glass()
{
    Mesh M;
    constexpr Finish Brew{0x5a1903,.14f,.045f},Leaf{0x92452a,.23f,.02f};
    M.Part({},Axis::Top,0.,0.,18,{{0.,2.74,-77.,Paper},{.18,2.95,0.,Lace},{.55,2.95,1.,Paper},
        {1.15,3.05,-7.,Pine},{7.96,3.83,-7.,Jade},{8.41,3.88,-7.,Bottle},{9.78,4.01,-5.,Paper},
        {9.84,4.15,-40.,Porcelain},{10.07,4.17,22.,Porcelain},{10.2,4.01,88.,Lace},
        {10.09,3.89,136.,Paper},{9.21,3.77,175.,Paper},{9.14,3.72,114.,Leaf},{9.05,3.52,90.,Brew}});
    for (int I=0;I<36;++I)
    {
        const double A=1.6+I*.065,R=3.29+.16*std::sin(I*3.3);
        M.Part({R*std::cos(A),R*std::sin(A),9.03},Axis::Top,0.,0.,4,
            {{0.,.05+.031*(I%4),0.,Leaf},{.065,.05,76.,Silk}});
    }
    return M;
}
inline Mesh Roll()
{
    Mesh M;
    constexpr Finish Bread{0xc88847,.77f,.003f},Brown{0x773313,.68f,.006f},Green{0x579220,.64f,.003f},
        Mayo{0xf8dba2,.49f,.003f},Tomato{0xb0260c,.46f,.007f};
    M.Part({0.,0.,3.84},Axis::Back,0.,0.,16,{{-10.,3.26,-82.,Brown},{-9.86,3.55,-34.,Bread},
        {-8.67,3.64,-3.,Lace},{-.27,3.73,1.,Bread},{9.25,3.44,3.,Paper},{9.7,2.74,84.,Lace}});
    M.Part({0.,0.,3.84},Axis::Back,0.,0.,16,{{-1.81,3.75,-43.,Lace},{-1.51,3.84,-4.,Paper},
        {-.91,3.84,0.,Porcelain},{1.,3.83,0.,Vermilion},{8.25,3.76,1.,Paper},{9.54,3.68,14.,Porcelain},
        {10.12,3.02,69.,Lace},{10.24,1.41,91.,Paper}});
    for (int I=0;I<49;++I)
    {
        const double R=.4*std::sqrt(I),A=I*2.4;
        const Finish F=I%7<3 ? Green:I%7==4 ? Tomato:I%7==5 ? Mayo:Brown;
        M.Part({-9.89,R*std::cos(A),3.84+R*std::sin(A)},Axis::Face,.14,.01,4,
            {{-.17,.41,-64.,F},{.28+.32*std::sin(A),.39,14.,F},{.76+.27*std::sin(A),.19,62.,F}});
    }
    for (int I=0;I<6;++I)
    {
        const double X=-8.98+1.21*I;
        M.Part({X,0.,3.84},Axis::Back,0.,0.,15,{{0.,3.655+I*.018,-25.,Bread},{.112,3.675+I*.018,1.,Brown},
            {.25,3.651+I*.018,32.,Bread}});
    }
    return M;
}
inline Mesh Deck()
{
    Mesh M=PosadkaStarlet::Find::Recorder();
    // Диктофон лежит экраном вверх, капсюлями к Касперу.
    for (auto& V:M.Vertices)
    {
        for (auto* P:{V.Position,V.Normal})
        {
            const auto X=P[0];
            P[0]=-P[1];P[1]=P[2];P[2]=-X;
        }
        V.Position[1]-=5.4f;V.Position[2]+=1.049f;
    }
    return M;
}
inline std::array<Mesh,Total-1> Objects()
{
    return {PosadkaStarlet::Find::Statuette(),Slip(false,false),Slip(true,false),
            Roll(),Glass(),Slip(false,true),Deck(),Parcel::Oven(),Parcel::Tray(Roll()),
            Parcel::Call(),Parcel::Bouquet(),WatchInterior(),Parcel::KeyFob(),Parcel::KeyBlade()};
}
}
