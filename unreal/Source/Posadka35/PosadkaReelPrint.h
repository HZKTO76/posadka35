// №80. Изображение на полотне в плоскости YZ. Все печатные слои
// обращены к зрителю (-X) и используют тот же материал, что и зал.
#pragma once
#include "PosadkaContractSet.h"

namespace PosadkaReel::Set
{
using PosadkaStory::Handset::Mesh;
namespace Projection
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;
constexpr Finish Night{0x030912,.94f,.002f},Mist{0x214555,.93f,.002f},
    Sepia{0xbd7841,.92f,.002f},Fire{0xffb956,.91f,.002f},Dawn{0xffe5ac,.95f,.001f},
    Ice{0xd7f8ff,.93f,.003f},White{0xfff9ef,.97f,.001f},Red{0xb60908,.95f,.002f},
    Navy{0x03152f,.92f,.002f},Blue{0x0d3d61,.88f,.001f},Rain{0x53809c,.91f,.002f},
    Signal{0xff4021,.94f,.002f},Slate{0x0d1b22,.93f,.002f},River{0x214960,.97f,.002f};

inline Finish Mix(Finish A,Finish B,double T)
{
    const auto Blend=[&](int I)
    {
        const double Lo=(A.RGB>>I)&255u,Hi=(B.RGB>>I)&255u;
        return unsigned(std::clamp(Lo+T*(Hi-Lo)+.5,0.,255.))<<I;
    };
    return {Blend(16)|Blend(8)|Blend(0),A.Rough,A.Metal};
}

struct Slide
{
    Mesh& M;
    static Point At(double Y,double Z,double Depth){return {445.-Depth,Y,195.+Z};}

    void Box(double Y,double Z,double W,double H,double D,Finish F) const
    {
        Pen{M,At(Y,Z,D)}.Line(H,F,{{-.5*W,0.},{.5*W,0.}});
    }
    void Spot(double Y,double Z,double R,double D,Finish F,int N=24) const
    {
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(At(Y,Z,D),{-1.,0.,0.},F);
        for (int I=0;I<N;++I)
        {
            const double A=I*2.*Pi/N;
            M.Add(At(Y+R*std::cos(A),Z+R*std::sin(A),D),{-1.,0.,0.},F);
            M.Indices.insert(M.Indices.end(),{K,K+1+unsigned(I),K+1+unsigned((I+1)%N)});
        }
    }
    void Ring(double Y,double Z,double R,double W,double D,Finish F) const
    {
        Drapery(M,88,1,[&](double U,double V)
        {
            const double A=-U*2.*Pi,L=R-W*.5+V*W;
            return At(Y+L*std::cos(A),Z+L*std::sin(A),D);
        },[&](double,double){return F;});
    }
    // Нормируем ширину строки отдельно от высоты. «Ё», «Й» и нижние
    // выносные элементы сохраняют запас над и под базовой линией.
    void Row(std::u32string_view Text,double Y,double Z,double W,double H,double D,Finish F) const
    {
        const auto Begin=M.Vertices.size();
        Type(M,At(0.,0.,D),Text,1.,F,false);
        const double Top=Text.find_first_of(U"ЁЙ")==Text.npos ? .579:.76;
        for (auto I=Begin;I<M.Vertices.size();++I)
        {
            auto* P=M.Vertices[I].Position;
            P[1]=float(Y+P[1]*W/(.959*Text.size()-.21));
            P[2]=float(195.+Z+H*std::clamp(P[2]-195.,-.68,Top));
        }
    }
    void Clock(double Y,double Z,double H) const
    {
        Row(U"22",Y-H*1.15,Z,1.68*H,H,.76,White);
        Row(U"14",Y+H*1.15,Z,1.68*H,H,.76,White);
        for (double S:{-1.,1.}) Spot(Y,Z+.24*H*S,.097*H,.76,White,18);
    }
    void Ground(Finish Top,Finish Bottom) const
    {
        Noise GrainNoise{8041};
        Drapery(M,93,43,[](double U,double V){return At((U-.5)*550.,(V-.5)*225.,.09);},
        [&](double U,double V)
        {
            const double Fade=1.-.23*std::pow(2.*U-1.,4)-.14*std::pow(2.*V-1.,4);
            return Shade(Mix(Bottom,Top,V),Fade*(.95+.097*GrainNoise.Next()));
        });
    }
};

inline void Panorama(Slide P)
{
    // Рассеянный свет над рекой, тёмные крыши и огни железнодорожного
    // моста. Печатный рисунок титра остаётся под строкой с названием.
    P.Ground(Night,Mist);
    Noise City{8021};
    for (int I=0;I<154;++I)
    {
        const double Y=(City.Next()-.5)*536.,Z=11.+94.*City.Next();
        P.Spot(Y,Z,.146+.47*City.Next(),.116,I%7 ? Rain:Dawn,7);
    }
    P.Ring(-209.,61.,30.7,.66,.128,Sepia);
    P.Spot(-209.,61.,25.7,.145,Fire,84);
    for (int K=0;K<10;++K)
    {
        const double Z=40.+1.52*K,W=58.-2.64*K;
        P.Box(-209.,Z,W,2.11-K*.205,.153,Shade(Night,1.79));
    }
    for (int K=0;K<2;++K)
    {
        const auto F=K ? Night:Shade(Mist,.48);
        const double Base=-86.-K*3.1,D=.19+.049*K;
        for (int I=0;I<39;++I)
        {
            const double U=(I-19)*14.,H=3.+City.Next()*12.+K*1.8;
            P.Box(U,Base+.5*H,14.1,H,D,F);
            Pen{P.M,P.At(U,Base+H,D+.003)}.Line(3.41,F,{{-5.93,-1.42},{0.,.82},{6.13,-1.42}});
            for (int J=-1;J<=1;++J)
                if (City.Next()>.48) P.Box(U+J*3.14,Base+H-2.18,1.37,1.82,D+.014,I%2 ? Fire:Sepia);
        }
    }
    for (int I=0;I<188;++I)
    {
        const double Y=-259.+518.*City.Next(),Z=-91.-18.*City.Next();
        P.Box(Y,Z,.78+11.*City.Next(),.24+.45*City.Next(),.28,I%11 ? Shade(Night,1.62):Sepia);
    }
    P.Box(0.,-84.8,544.,3.94,.32,Night);
    for (int I=-5;I<=5;++I)
    {
        const double Y=I*49.;
        P.Box(Y,-87.7,3.69,10.75,.327,Night);
        P.Box(Y,-78.,.64,13.66,.33,Night);
        P.Spot(Y,-71.4,1.12,.36,Fire,14);
        for (int K=0;K<4;++K)
            P.Box(Y,-93.-2.9*K,6.5-K*1.75,.57,.38,Shade(Fire,.84-.14*K));
    }
}

inline void Header(Slide P,bool Warning)
{
    P.Box(0.,70.,550.,61.,.32,Warning ? Red:Blue);
    P.Box(0.,38.,550.,2.43,.33,Warning ? Signal:Fire);
    P.Box(188.,70.,133.,61.,.35,Night);
    P.Clock(188.,70.,20.);
    if (Warning)
    {
        Pen{P.M,P.At(-224.,68.,.6)}.Line(3.48,White,{{-24.,-18.},{0.,22.},{24.,-18.},{-25.,-18.}});
        P.Box(-224.,69.,4.26,13.3,.63,White);
        P.Spot(-224.,56.,2.26,.63,White,22);
        P.Row(U"РОЗЫСК",-40.,70.,260.,39.,.64,White);
    }
    else
    {
        P.Row(U"РАСПОРЯЖЕНИЕ",-82.,70.,308.,26.,.69,White);
        for (int I=0;I<4;++I) P.Box(90.+I*5.,70.,2.52,29.,.61,Fire);
    }
}
}

inline Mesh Premiere()
{
    using namespace Projection;
    Mesh M;
    const Slide P{M};
    Panorama(P);
    P.Row(U"ЦАРЁВ",0.,64.,149.,21.,.57,Dawn);
    for (double S:{-1.,1.})
    {
        P.Box(113.*S,64.,51.,.81,.45,Sepia);
        P.Spot(144.*S,64.,2.36,.45,Fire);
    }
    P.Row(U"МЕСТО ДВА",1.2,-1.9,446.,44.,.52,Night);
    P.Row(U"МЕСТО ДВА",0.,0.,446.,44.,.65,Dawn);
    P.Row(U"БПАН",-66.,-48.,76.,13.,.65,White);
    P.Spot(-15.,-48.,2.2,.66,Fire);
    P.Row(U"ХАРОВСК",65.,-48.,132.,13.,.65,White);
    // Вторая катушка и отверстия, через которые проходит свет.
    for (double R:{17.7,22.}) P.Ring(208.,65.,R,1.6,.53,Fire);
    P.Spot(208.,65.,3.,.54,Dawn);
    for (int J=0;J<5;++J)
    {
        const double A=J*2.*Pi/5.+.34;
        P.Spot(208.+10.82*std::cos(A),65.+10.82*std::sin(A),4.37,.53,Fire);
    }
    Pen{M,P.At(0.,0.,.58)}.Line(1.19,Fire,{{208.,43.},{225.,43.},{236.,46.},{244.,46.}});
    return M;
}

inline Mesh Notice()
{
    using namespace Projection;
    Mesh M;
    const Slide P{M};
    P.Ground(Blue,Navy);
    Header(P,true);
    for (int K=-10;K<=10;++K) P.Box(K*26.,-35.,.42,136.,.22,Shade(Blue,.67));
    for (int K=-5;K<=0;++K) P.Box(0.,K*23.+15.,526.,.42,.22,Shade(Blue,.67));
    P.Row(U"ПО ВСЕЙ ОБЛАСТИ",0.,9.,356.,19.5,.59,Ice);
    P.Box(0.,-40.,508.,56.,.38,Night);
    P.Box(0.,-40.,1.63,38.,.47,Red);
    P.Row(U"ЦАРЁВ",-127.,-41.,153.,29.6,.67,White);
    P.Row(U"УТЮГ",127.,-41.,130.,29.6,.67,White);
    for (double S:{-1.,1.})
    {
        P.Box(S*253.,-40.,4.,56.,.61,Signal);
        P.Box(S*172.,-89.,171.,.81,.61,Rain);
        P.Box(S*215.,9.,54.,.82,.61,Rain);
    }
    P.Row(U"СВОДКА",0.,-89.,112.,12.3,.65,Ice);
    return M;
}

inline Mesh Frame()
{
    using namespace Projection;
    Mesh M;
    const Slide P{M};
    P.Ground(Slate,Night);
    Header(P,false);
    P.Row(U"ВЫЕЗД",-126.,-2.,185.,32.,.58,Fire);
    P.Row(U"КИНО",-126.,-55.,164.,37.,.58,White);
    P.Box(-126.,-91.,217.,1.64,.53,Rain);
    P.Box(131.,-34.,251.,124.,.26,Navy);
    // Схема на карточке дежурного. Подсвеченный съезд, направление
    // движения и время читаются одновременно на стоп-кадре.
    const Pen Streets{M,P.At(131.,-34.,.36)};
    for (int J=0;J<7;++J)
    {
        const double Y=-98.+J*32.;
        Streets.Line(1.91,River,{{Y-17.,-60.},{Y,-9.},{Y+17.,8.},{Y+17.,61.}});
    }
    for (int J=0;J<4;++J)
    {
        const double Z=J*28.-47.;
        Streets.Line(2.16,River,{{-124.,Z},{-43.,Z+12.},{44.,Z},{124.,Z-6.}});
    }
    Streets.Line(8.,Blue,{{-119.,61.},{-78.,33.},{-33.,34.},{3.,21.},{29.,-6.},{66.,-17.},{78.,-59.}});
    Pen{M,P.At(131.,-34.,.54)}.Line(4.68,Fire,{{-91.,-29.},{-51.,-22.},{-38.,4.},{-7.,8.},{33.,36.},{91.,36.}});
    Pen{M,P.At(131.,-34.,.57)}.Line(4.37,Fire,{{78.,47.},{92.,36.},{78.,25.}});
    P.Ring(40.,-63.,12.,2.82,.58,White);
    P.Spot(40.,-63.,7.7,.62,Signal);
    P.Box(182.,-71.,109.,28.,.62,Red);
    P.Row(U"ПОСТ 3",182.,-71.,77.,12.3,.73,White);
    return M;
}
}
