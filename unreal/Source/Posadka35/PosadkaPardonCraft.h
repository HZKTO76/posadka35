// №90. Перстень Гоши и накопитель из Дома судоходства. У сотрудника
// отдельные голова, рука и четыре звена ног. Оригинальная форма и экипировка.
#pragma once
#include "PosadkaPardonProps.h"
#include "PosadkaGraceScene.h"
#include "PosadkaRoccoCoat.h"

namespace PosadkaPardon::Workshop
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaWharf::Decor::Form;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaContract::Set::Detail::Type;
namespace Cut=PosadkaRocco::Dog::Coat;
namespace Old=PosadkaWharf::Decor;
constexpr Finish UniformBlue{0x0a1523,.81f,.008f},Seam{0x1a2430,.77f,.032f},
    Paddle{0x020409,.64f,.014f},Cloth{0x161a1f,.73f,.006f},Reflect{0xcacac0,.34f,.21f},
    EnamelRed{0x8a180f,.34f,.1f},Harness{0x080c11,.47f,.15f},Rim{0x43505b,.35f,.57f},
    Torch{0xffdea1,.17f,.11f},Plating{0xc68b41,.32f,.83f},Night{0x07101e,.83f,0.f},
    Backlit{0x89abb2,.18f,.04f},Signal{0x47ffa6,.23f,.031f};

inline Mesh HostHand()
{
    Mesh M;
    Old::Signet(M);
    // Перевод пальцев с лацкана в горизонтальный хват, сохраняя
    // крепление перстня и якорь из №83. Подушечки ложатся на крышку HDD.
    for (auto& V:M.Vertices)
    {
        auto* P=V.Position;auto* N=V.Normal;
        const float X=P[0],A=N[0];
        P[0]=138.f-P[2];P[1]=117.f-P[1];P[2]=228.38f-X;
        N[0]=-N[2];N[1]=-N[1];N[2]=-A;
        // Большой палец отведён вдоль ребра накопителя.
        if (P[1]<-3.3f)
        {
            const float S=-P[1]-3.3f;
            P[2]+=.104f*S*S;
            N[1]+=.208f*S*N[2];
            const float W=1.f/std::hypot(N[0],N[1],N[2]);
            for (int J=0;J<3;++J) N[J]*=W;
        }
    }
    Cut::Loft(M,1.,42,6,{{16.,4.93,2.54,2.32},{19.,5.57,3.96,3.18},
        {22.,5.64,4.17,3.8},{29.,5.62,4.6,4.28},{41.,6.04,5.65,5.24},
        {58.,6.84,6.27,5.66}},[](Point P){return P.X<18.97 ? Old::Flesh:P.X<25. ? Old::Linen:Old::Wool;});
    Tube(M,Old::Fold,5.21,30,0.,{{25.,1.,5.7},{26.1,1.,5.7}});
    for (int J=0;J<3;++J) Tube(M,Old::Gold,.69,14,0.,{{27.+J*2.,-3.86,5.18},{27.+J*2.,-3.13,5.18}});
    Tube(M,Harness,4.44,32,0.,{{19.9,1.,5.59},{22.2,1.,5.59}});
    M.Part({21.,.85,9.44},Axis::Top,0.,0.,18,{{0.,1.96,-19.,Rim},{.36,2.14,0.,Steel},
        {1.04,2.1,11.,Plating},{1.22,1.93,42.,Plating},{1.11,1.78,109.,Night}});
    for (int I=0;I<12;++I)
    {
        const auto At=[&](double R){return Point{21.+R*std::cos(I*Pi/6.),.85+R*std::sin(I*Pi/6.),10.61};};
        Tube(M,Plating,.045,6,0.,{At(1.34),At(1.69)});
    }
    Tube(M,Reflect,.074,8,0.,{{21.,.85,10.66},{21.78,1.59,10.66}});
    Tube(M,Reflect,.051,8,0.,{{21.,.85,10.73},{19.76,.31,10.73}});
    return M;
}

inline Mesh Torso()
{
    Mesh M;
    Cut::Loft(M,0.,60,7,{{0.,-7.,16.,9.,90.},{0.,1.,20.,13.9,90.},{0.,17.,17.1,12.,90.},
        {1.,35.,20.,14.,90.},{1.,47.,22.6,15.1,90.},{0.,55.,22.11,13.21,90.},
        {0.,61.,11.,10.16,90.},{.4,64.3,8.2,8.91,90.}},
        [](Point P){return Shade(P.Z>14. ? Harness:UniformBlue,.91+.12*std::sin(P.Z*1.4+P.Y*.9));});
    M.Part({0.,0.,58.},Axis::Top,0.,0.,14,{{0.,11.1,-19.,Cloth},{2.,11.42,0.,Seam},{7.3,10.27,15.,Paddle}});
    for (double S:{-1.,1.})
    {
        Form(M,{0.,S*19.8,47.},9.43,8.92,11.77,UniformBlue,.24,-S*1.5,.024,32);
        Shell(M,{14.,S*7.27,38.},Axis::Back,14.04,30.,3.5,1.74,Cloth,5,.71);
        for (int K=0;K<4;++K)
            Shell(M,{17.33,S*7.41,25.+K*3.12},Axis::Back,13.65,2.56,.76,.43,Harness,4,.29);
        for (int K=0;K<2;++K)
        {
            Shell(M,{13.,S*(3.8+K*7.85),10.},Axis::Back,7.1,15.,5.,1.28,Seam,5,.39);
            Shell(M,{17.82,S*(3.8+K*7.85),15.},Axis::Back,7.1,5.8,.85,.53,Cloth,4,.29);
            Tube(M,Rim,.62,9,0.,{{18.39,S*(3.8+K*7.85),13.7},{18.92,S*(3.8+K*7.85),13.7}});
        }
        Tube(M,Seam,1.96,13,8.,{{11.,S*14.,49.},{4.,S*14.,59.},{-6.,S*14.,59.},{-13.,S*14.,41.}});
    }
    for (double X:{-15.8,18.2})
    {
        const auto K=M.Vertices.size();
        Plaque(M,{0.,0.,0.},28.,7.66,1.08,.54,Paddle);
        Plaque(M,{-1.04,0.,0.},27.5,7.15,.21,.36,Rim);
        Plaque(M,{-1.23,0.,0.},27.12,6.72,.24,.3,UniformBlue);
        Type(M,{-1.56,0.,0.},U"ПОЛИЦИЯ",3.55,Reflect,false);
        Yaw(M,K,{X,0.,43.},X<0. ? 0.:180.);
    }
    // Радиостанция на разгрузке. Витой кабель идёт под воротник.
    Shell(M,{13.6,14.2,50.},Axis::Back,6.8,10.,5.9,1.1,Paddle,6,.45);
    for (int K=0;K<5;++K) Stroke(M,{19.63,14.2,48.+K*.94},.56,4.85,.43,Seam);
    Tube(M,Cloth,.55,12,1.3,{{15.,15.,53.},{14.,16.,59.},{8.,18.,66.}});
    Tube(M,Paddle,.56,10,4.,{{16.,12.,46.},{17.,10.,55.},{8.,9.,61.},{0.,8.,62.}});
    // Прижатая к боку рука, большой палец лежит поверх пряжки.
    Form(M,{.65,23.,33.4},7.44,7.17,18.44,UniformBlue,-1.,.22,.036,34);
    Form(M,{8.1,22.,17.78},7.04,6.67,14.17,UniformBlue,-6.92,2.64,.027,32);
    Form(M,{15.7,18.5,5.35},5.02,4.2,7.06,Harness,-.28,1.8,.021);
    for (int J=0;J<4;++J)
        Form(M,{17.8,14.73+J*1.8,1.6},1.9,1.,4.8,Paddle,.98,.16,.008,16);
    Form(M,{14.7,14.7,6.7},1.9,1.7,4.7,Harness,-1.31,1.37,.014);
    return M;
}

inline Mesh GuardHead()
{
    Mesh M;
    // Открыты лишь глазницы. Посадка забрала не перекрывает движение глаз.
    Form(M,{0.,0.,8.39},9.31,8.94,13.97,Cloth,-1.07,0.,.018,46);
    Form(M,{4.64,0.,6.1},6.85,7.2,9.22,Paddle,.92,0.,.013,34);
    Form(M,{9.35,0.,9.21},3.49,3.92,4.86,Harness,-.61);
    for (double S:{-1.,1.})
    {
        Form(M,{8.48,S*3.39,12.73},2.95,3.88,2.42,Old::Flesh,0.,.4*S);
        Form(M,{10.61,S*3.32,12.53},1.09,1.83,.77,Reflect,-.11);
        Form(M,{11.54,S*3.29,12.6},.22,.71,.72,{0x201305,.19f,0.f});
        Form(M,{11.74,S*3.29,12.6},.12,.41,.49,Glass);
        Form(M,{11.84,S*3.1,12.74},.072,.11,.09,Reflect,0.,0.,0.,12);
        Tube(M,Paddle,.37,12,1.48,{{11.66,S*.99,13.48},{11.76,S*3.4,14.21},{10.46,S*6.3,13.66}});
        Form(M,{10.85,S*3.04,11.52},1.36,2.84,.91,Harness,-.14);
        Form(M,{-.8,S*9.43,11.2},5.3,2.61,6.25,UniformBlue,-.5);
        Tube(M,Harness,.96,10,3.9,{{-.7,S*9.7,9.63},{3.,S*9.,4.17},{7.8,S*5.12,1.23}});
    }
    Form(M,{-.75,0.,19.34},12.81,11.62,9.54,UniformBlue,.19,0.,.006,48);
    M.Part({0.,0.,14.96},Axis::Top,0.,0.,22,{{0.,11.77,-45.,Paddle},{.65,12.5,0.,Harness},
        {2.3,12.4,0.,Seam},{3.11,12.,25.,UniformBlue}});
    Shell(M,{10.69,0.,20.11},Axis::Back,6.38,6.3,2.,.6,Cloth,4,.28);
    Shell(M,{12.5,0.,20.11},Axis::Back,4.1,4.78,1.1,.46,Rim,4,.23);
    for (double S:{-1.,1.})
        Tube(M,Paddle,.47,9,0.,{{13.,1.11*S,21.48},{13.73,1.11*S,21.48}});
    return M;
}

inline Mesh StopHand()
{
    Mesh M;
    Cut::Loft(M,0.,38,7,{{-.4,0.,6.2,6.8},{6.,.32,8.62,8.4},{17.,.94,7.83,7.38},
        {25.,1.14,6.87,6.33},{28.,1.14,6.96,6.53},{34.,2.42,6.61,6.71},
        {44.,3.8,5.6,5.84},{49.,4.92,4.94,5.11}},
        [](Point P){return Shade(P.X>46. ? Harness:UniformBlue,.89+.19*std::sin(P.X*1.26+P.Y*.36));});
    Tube(M,Rim,5.29,21,0.,{{46.,0.,4.55},{47.,0.,4.55}});
    Form(M,{53.12,0.,4.65},6.88,5.19,3.12,Harness,.52);
    for (int J=0;J<4;++J)
    {
        const double Y=(J-1.5)*2.11,X=57.3+std::sin(J*.97);
        Tube(M,Cloth,1.15,12,3.04,{{54.,Y,5.89},{X,Y,5.99},{X+2.,Y,3.11},{X+2.6,Y,.19}});
        Form(M,{X+2.6,Y,.22},1.19,1.14,1.61,Paddle,.11);
    }
    Tube(M,Harness,1.38,12,3.1,{{50.,3.28,3.2},{54.,6.,2.32},{56.68,6.18,-.17}});
    return M;
}

inline Mesh Leg(bool Shin,double S)
{
    Mesh M;
    if (!Shin)
    {
        Form(M,{0.,0.,-17.8},9.53,9.16,26.8,UniformBlue,1.32,-1.2*S,.034,35);
        Form(M,{2.,S*6.44,-23.},6.31,3.14,8.8,Seam,.84);
        Form(M,{4.,S*7.61,-19.31},5.14,2.84,4.,Harness,.57);
    }
    else
    {
        Form(M,{0.,0.,-17.3},7.94,7.45,24.,UniformBlue,-1.4,0.,.039,34);
        Form(M,{6.61,0.,-2.53},4.7,6.51,7.3,Harness,.62);
        Form(M,{1.84,0.,-33.7},8.43,7.4,10.86,Paddle,-.38);
        Form(M,{6.7,0.,-41.55},14.78,6.27,5.38,Harness,-1.69,0.,.009,31);
        Shell(M,{6.18,0.,-48.},Axis::Top,12.92,29.11,3.9,5.92,Paddle,8,.65);
        for (int K=0;K<4;++K)
            Tube(M,Seam,.44,8,0.,{{9.,-3.5,-31.-K*1.78},{9.,3.5,-31.-K*1.78}});
    }
    return M;
}
}
