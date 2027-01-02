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
    // Профиль кресла относительно корня водительской посадки, в см.
    // Поясничный валик, утопленная спинка под лопатками и боковые упоры.
    const auto Bell=[](double X){return std::exp(-X*X);};
    const auto Back=[&](double Y,double Z)
    {
        const double Wing=Bell((std::abs(Y)-20.)/4.4);
        // Кардиган свободнее смокинга у пояса. Ткань уходит в стык
        // подушек, между лопатками идёт неглубокая центральная утяжка.
        const double Belt=2.45*Bell((Z-23.)/8.)+1.87*Bell((Z-36.)/9.);
        const double Channel=.55*Bell(Y/5.)*Bell((Z-64.)/9.);
        return -6.85-.234*Z-Belt-Channel+.4*Bell((Z-64.)/8.)+
               1.17*Bell((Z-38.)/8.)-1.55*Bell((Z-57.5)/8.)+
               Wing*(1.53+3.36*Bell((Z-37.)/13.));
    };
    const auto Seat=[&](double X,double Y)
    {
        const double Front=std::max(0.,X);
        return 13.36+.091*Bell((Front-4.6)/1.9)+.16*Front+.014*Front*Front+.014*std::min(X,0.)*std::min(X,0.)+
            1.05*(1.-Bell(Y/9.))+3.1*Bell((std::abs(Y)-20.5)/4.)-4.9*Bell((X-31.)/5.5);
    };
    // Скруглённый край уходит под кант без ступеньки в нормалях.
    const auto Roll=[](double K)
    {
        const double T=std::max(0.,1.-K);
        return T*T;
    };
    for (double Y:{0.,64.})
    {
        const auto Panel=[&](bool Upright,double U,double V)
        {
            const double Side=(.5-U)*46.,T=Upright ? 18.+62.*V:30.-43.*V;
            const double Edge=std::min(V,1.-V);
            const double Welt=std::abs(Side)-15.5;
            const double EdgeRoll=3.6*Roll((23.-std::abs(Side))*.28)+2.7*Roll(Edge*15.);
            const double Quilt=.22*Bell(Welt/.65)+.15*Bell(Side/17.)*std::pow(std::cos(Pi*V*8.),10.);
            const double D=EdgeRoll+Quilt;
            return Upright ? Point{Back(Side,T)-D,Y+Side,T}:Point{T,Y+Side,Seat(T,Side)-D};
        };
        for (bool Upright:{false,true})
        {
            // Сплошная ткань с утяжками. Виниловая полоса защищает
            // наружный край, по стыку проходит строчка светлой нитью.
            Drapery(M,32,Upright ? 48:40,[&](double U,double V){return Panel(Upright,U,V);},
                [&](double U,double V)
                {
                    const double S=std::abs(U-.5);
                    const double Grain=.035*std::cos(98.*U+6.*V)*std::sin(83.*V);
                    return Shade(S>.34 ? Pad:Cloth,1.+Grain-.18*std::pow(std::cos(Pi*8.*V),10.)-.24*Bell((S-.34)/.009));
                });
            // Заворот ткани внутрь каркаса по всему периметру.
            // Порядок обхода даёт наружную нормаль на всех четырёх торцах.
            for (int Edge=0;Edge<4;++Edge)
                Drapery(M,Edge%2 ? (Upright ? 48:40):32,2,[&](double U,double V)
                {
                    const double A=Edge==0 ? 1.-U:Edge==1 ? 0.:Edge==2 ? U:1.;
                    const double B=Edge==0 ? 0.:Edge==1 ? U:Edge==2 ? 1.:1.-U;
                    auto P=Panel(Upright,A,B);
                    const double Inset=V*V;
                    P.Y+=(Y-P.Y)*.11*Inset;
                    if (Upright)
                    {
                        P.X+=(-6.85-.234*P.Z-7.-P.X)*V;
                        P.Z+=(49.-P.Z)*.07*Inset;
                    }
                    else
                    {
                        P.Z+=(6.-P.Z)*V;
                        P.X+=(8.5-P.X)*.12*Inset;
                    }
                    return P;
                },[&](double,double V){return Shade(Vinyl,1.-.22*V);});
            for (double Sign:{-1.,1.})
            {
                const auto Run=[&](double U,double V)
                {
                    const double Side=Sign*15.45+.21*std::cos(2.*Pi*U);
                    auto P=Panel(Upright,.5-Side/46.,V);
                    const double Offset=.10+.21*std::sin(2.*Pi*U);
                    if (Upright) P.X+=Offset;
                    else P.Z+=Offset;
                    return P;
                };
                Drapery(M,6,40,Run,[&](double,double){return Vinyl;});
            }
        }
        // Каркас с наклоном спинки. Ось шарнира на уровне подушки.
        const auto Base=M.Vertices.size();
        Plaque(M,{-10.5,Y,48.},47.,64.,5.4,4.7,Vinyl,10,Axis::Back);
        for (auto K=Base;K<M.Vertices.size();++K)
        {
            auto& V=M.Vertices[K];
            V.Position[0]+=float(-6.85-.234*V.Position[2]);
            V.Normal[2]+=.234f*V.Normal[0];
            const float N=std::sqrt(V.Normal[0]*V.Normal[0]+V.Normal[1]*V.Normal[1]+V.Normal[2]*V.Normal[2]);
            for (auto& D:V.Normal) D/=N;
        }
        Plaque(M,{7.,Y,4.},46.,47.,7.,5.,Vinyl,10,Axis::Top);
        for (double S:{-1.,1.})
        {
            M.Part({-27.,Y+S*7.,78.},Axis::Top,0.,0.,12,
                {{0.,.62,0.,Steel},{15.,.62,0.,Steel}});
            M.Part({-27.,Y+S*7.,79.},Axis::Top,0.,0.,12,
                {{0.,1.56,0.,Seal},{1.6,1.56,0.,Seal},{1.95,1.28,68.,Pad}});
        }
        M.Part({-31.,Y,95.},Axis::Back,7.,3.45,14,{{0.,6.,-60.,Pad},{2.,7.,-12.,Vinyl},{9.,7.,0.,Vinyl},
            {10.,7.1,0.,Stitch},{10.16,7.1,10.,Stitch},{12.,6.7,26.,Pad},{14.,5.1,58.,Cloth},{14.9,3.,80.,Cloth}});
        Plaque(M,{-16.25,Y,94.},16.,.22,.4,.1,Vinyl,4,Axis::Back);
    }
    // Окно с двумя далёкими рядами огней станции за стойками.
    Plaque(M,{-138.,24.,81.},268.,121.,1.5,4.,Night,5,Axis::Back);
    // Спинка дивана с утопленным центром, полка у стекла и обивка пола.
    Plaque(M,{-96.,32.,41.},149.,58.,8.,6.,Pad,7,Axis::Back);
    Plaque(M,{-89.,32.,42.},91.,48.,3.,3.,Cloth,7,Axis::Back);
    Plaque(M,{-114.,32.,66.},147.,39.,3.,1.,Vinyl,5,Axis::Top);
    Plaque(M,{-20.,32.,0.},150.,198.,5.6,2.,Seal,5,Axis::Top);
    for (int I=-1;I<=1;I+=2)
    {
        const double Y=32.+I*36.;
        Plaque(M,{-95.,Y,69.},23.,16.,9.,5.,Vinyl,7,Axis::Back);
        Plaque(M,{-86.4,Y,70.},19.,11.,1.,3.,Cloth,6,Axis::Back);
        const auto Trim=M.Vertices.size();
        Plaque(M,{},95.,74.,6.,4.,Seal,5,Axis::Back);
        Yaw(M,Trim,{-64.,32.+I*78.,38.},I<0 ? 90.:-90.);
    }
    // Окна вокзала на разных высотах, с разрывами между корпусами.
    for (int I=-8;I<=10;++I)
    {
        if (I==-3 || I==1 || I==7) continue;
        const double Y=I*10.7+1.47*std::cos(2.*I);
        const double Z=80.+4.2*std::sin(I*2.6);
        const double R=.93+.3*std::sin(I*7.);
        M.Part({-132.,Y,Z},Axis::Back,0.,0.,6,
            {{0.,R,0.,Orange},{.5,R*.82,28.,Orange},{.7,R*.49,71.,Light}});
        if (I>=-1 && I<=4)
            Plaque(M,{-133.,Y,94.},4.,1.1,.8,.38,I==2 ? Steel:Orange,4,Axis::Back);
    }
    // Дорожки обогрева лежат ближе к камере, чем огни за стеклом.
    for (int J=0;J<7;++J)
        Plaque(M,{-121.,32.,72.5+J*5.5},148.,.098,.08,.04,Seal,3,Axis::Back);
    for (double Y:{-42.,106.})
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
