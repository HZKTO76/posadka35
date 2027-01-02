// №37. Вставка из салона, в см относительно корня посадки P35G.
// Ось и центр обода совпадают с хватом Читырки в PosadkaSteeringGrip.
#pragma once
#include "PosadkaStarletCraft.h"
#include "PosadkaDuetSet.h"
#include "PosadkaSteeringGrip.h"

namespace PosadkaWarm::Props
{
inline PosadkaStory::Handset::Mesh WatchInterior()
{
    using namespace PosadkaStarlet::Room::Craft;
    using PosadkaDuet::Set::Detail::Drapery;
    using PosadkaDuet::Set::Detail::Shade;
    using Wheel=PosadkaSteeringGrip::Grip;
    constexpr Finish Cloth{0x232932,.91f,.0f},Stitch{0x656162,.83f,.0f},
        Vinyl{0x101316,.48f,.016f},Pad{0x1b1c1e,.56f,.012f},Steel{0x656668,.29f,.85f},
        Seal{0x080909,.62f,.0f},Night{0x050a11,.88f,0.f},Orange{0x973410,.34f,.02f};
    PosadkaStory::Handset::Mesh M;
    // Кант и горизонтальные утяжки спинок, подголовники на двух прутках.
    for (double Y:{0.,64.})
    {
        Plaque(M,{-34.,Y,52.},47.,58.,13.,6.,Vinyl,10,Axis::Back);
        Plaque(M,{-22.,Y,54.},39.,50.,2.4,5.,Cloth,10,Axis::Back);
        for (double S:{-1.,1.})
        {
            Plaque(M,{-23.,Y+S*20.,53.},8.,50.,6.,3.5,Pad,8,Axis::Back);
            M.Part({-24.,Y+S*7.,78.},Axis::Top,0.,0.,8,
                {{0.,.69,0.,Steel},{15.,.69,0.,Steel}});
        }
        for (int J=0;J<7;++J)
        {
            Plaque(M,{-19.7,Y,38.+5.*J},31.,.47,.32,.21,Vinyl,4,Axis::Back);
            for (int I=-11;I<=11;++I)
                Plaque(M,{-19.41,Y+I*1.24,38.1+5.*J},.76,.09,.05,.041,Stitch,2,Axis::Back);
        }
        Plaque(M,{-31.,Y,95.},29.,20.,14.,6.,Pad,12,Axis::Back);
        Plaque(M,{-18.,Y,95.},25.,17.,2.,5.,Cloth,10,Axis::Back);
        Plaque(M,{-16.2,Y,94.},24.,.22,.4,.1,Vinyl,4,Axis::Back);
    }
    // Окно с двумя далёкими рядами огней станции за стойками.
    Plaque(M,{-138.,24.,81.},268.,121.,1.5,4.,Night,5,Axis::Back);
    Plaque(M,{-96.,24.,55.},148.,29.,6.,4.,Vinyl,6,Axis::Back);
    for (int I=-8;I<=10;++I)
    {
        const double Y=I*10.7+1.47*std::cos(2.*I);
        M.Part({-132.,Y,77.+std::sin(I*2.6)},Axis::Back,0.,0.,6,
            {{0.,.95,0.,Orange},{.5,.8,28.,Orange},{.7,.54,71.,Light}});
    }
    for (double Y:{-35.,96.})
    {
        const auto B=M.Vertices.size();
        Plaque(M,{},114.,39.,6.,5.,Vinyl,8,Axis::Back);
        Plaque(M,{1.,-26.,41.},11.,58.,4.,3.,Seal,6,Axis::Back);
        Plaque(M,{2.,22.,41.},5.,58.,2.,2.,Pad,6,Axis::Back);
        Plaque(M,{-5.,0.,45.},167.,63.,2.,3.,Night,6,Axis::Back);
        Yaw(M,B,{1.,Y,46.},Y<0. ? 90.:-90.);
    }
    Plaque(M,{-19.,24.,119.},147.,147.,5.,5.,Cloth,8,Axis::Top);
    // Профиль наружной кожи и шов на внутренней окружности.
    const auto Hoop=[&](bool Seam,Finish F)
    {
        Drapery(M,112,20,[=](double U,double V)
        {
            const double A=2.*Pi*U,B=2.*Pi*V;
            // Восемь приливов по тому же профилю, что и у хвата.
            // Стежок утоплен в кожу на 0,2 мм у внутренней кромки.
            const double Leather=1.53+.105*Wheel::Ramp(float(std::abs(std::cos(4.*A))),.65f,1.f);
            const double Radius=Wheel::Radius-(Seam ? Leather-.02:0.);
            const double Width=Seam ? .052:Leather;
            const double R=Radius+Width*std::cos(B),Z=R*std::cos(A),X=Width*std::sin(B);
            return Point{Wheel::Centre.X+Z*Wheel::Up.X+X*Wheel::Axis.X,R*std::sin(A),
                         Wheel::Centre.Z+Z*Wheel::Up.Z+X*Wheel::Axis.Z};
        },[=](double U,double V){return Shade(F,.93+.043*std::cos(U*91.)+.052*std::sin(2.*Pi*V));});
    };
    Hoop(false,Vinyl);
    Hoop(true,Stitch);
    Plaque(M,{42.,0.,63.},35.,4.,3.,1.8,Vinyl,9);
    Plaque(M,{41.,0.,63.},15.,11.,6.,3.4,Pad,10);
    Plaque(M,{35.2,0.,63.},13.,9.,1.,2.7,Vinyl,10);
    return M;
}
}
