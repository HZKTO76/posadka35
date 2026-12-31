// №68. Переносной приёмник у левого края консоли, микрофон на стойке,
// старая памятка с детским сигналом. Координаты площадки в сантиметрах.
#pragma once
#include "PosadkaLeftProps.h"
#include "PosadkaStudioSet.h"

namespace PosadkaLeft::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStudio::Set::Detail;
constexpr Finish BlackGlass{0x010811,.64f,.008f},Violet{0xb892ff,.49f,.01f},
    Crush{0x040817,.68f,.046f},Warm{0xff7433,.5f,.07f},
    Return{0xb8ff88,.22f,.045f},Lead{0x102844,.34f,.031f},Pencil{0x353344,.8f,.056f};

inline void Channels(Mesh& M)
{
    // Стрим приходит на портативный трекер. Три ряда на экране идут сверху вниз,
    // цифры совпадают с клавишами. Курсор проходит всю строку за две реплики.
    Shell(M,{55.,-51.,100.},Axis::Top,27.6,25.,1.78,1.53,Panel,5,.41);
    Shell(M,{55.,-51.,101.66},Axis::Top,27.7,24.93,.41,1.49,Nickel,5,.16);
    Shell(M,{55.,-51.,102.03},Axis::Top,27.4,24.6,.31,1.37,Crush,6,.12);
    Plaque(M,{55.,-51.,102.33},25.,19.52,.15,.73,BlackGlass,4,Axis::Top);
    const Finish Trace[]{Ice,Warm,Violet};
    Noise Rand{68351};
    for (int K=0;K<3;++K)
    {
        const auto P=Controls::TrackPos(K+1);
        Type(M,{P.X,-61.,102.507},K==0 ? U"1":K==1 ? U"2":U"3",2.31,Trace[K]);
        Plaque(M,{P.X,P.Y,102.49},2.51,2.51,.045,1.24,Weave,6,Axis::Top);
        for (int I=0;I<49;++I)
        {
            const double A=.08+.9*std::pow(std::abs(std::sin(.196*I+K*2.73)),1.78);
            const double H=.13+A*(.69+2.89*Rand.Next());
            Stroke(M,{P.X,-54.+14.*I/48.,102.517},H,.179,.046,Trace[K]);
        }
        if (K<2) Stroke(M,{P.X-3.,-51.,102.506},.05,23.,.03,Panel);
    }
    Type(M,{65.86,-52.,102.36},U"ХАРОВСК   35",1.06,Cream);
    for (double S:{-1.,1.})
    {
        Crosshead(M,{65.87,-51.+11.73*S,102.34});
        Crosshead(M,{44.13,-51.+11.73*S,102.34});
    }
    // Два кабеля у задней стенки и рифлёные кожухи разъёмов.
    for (double K:{0.,4.})
    {
        const double Y=-60.+K;
        Tube(M,Wire,.31,8,2.,{{67.,Y,100.86},{72.,Y,100.86},{83.+K,Y-5.,100.44},
            {109.,Y-6.,100.44},{114.,Y-6.,100.44},{114.,Y-6.,69.}});
        for (int J=0;J<6;++J)
            Disk(M,{68.+.44*J,Y,100.86},J==0 ? .78:.64,.36,J==1 ? Nickel:Rubber,5);
    }
    // Студийная переговорная панель показывает адресата вместо памяти №51.
    Plaque(M,{77.,0.,101.623},12.58,5.48,.07,.37,BlackGlass,4,Axis::Top);
    Type(M,{77.,0.,101.72},U"УТЮГ",2.3,Ice);
    // Уровень линии при отправке знака и при получении ответа.
    Shell(M,{93.,-46.,100.},Axis::Top,17.,10.,1.58,1.12,Leather,5,.37);
    Plaque(M,{93.,-46.,101.56},15.99,9.,.1,.79,BlackGlass,4,Axis::Top);
    Type(M,{95.57,-46.,101.684},U"ЛИНИЯ",1.35,PosadkaStudio::Set::Detail::Dial);
    for (int J=0;J<9;++J) Stroke(M,{93.,-49.88+J*.96,101.688},1.01,.7,.041,Weave);
    for (int J=0;J<8;++J) Stroke(M,{90.45,-49.36+J*.96,101.688},1.2,.4,.041,Panel);
}

inline void Stand(Mesh& M)
{
    // Тяжёлая опора, составная штанга, шарнир, корзина и ветрозащита.
    M.Part({54.,-77.,100.},Axis::Top,0.,0.,11,{{0.,7.04,-80.,Rubber},{.37,7.14,0.,Rubber},
        {.58,7.01,35.,Nickel},{1.24,6.36,47.,Panel},{1.62,3.2,72.,Trim},{1.89,1.5,78.,Steel}});
    Tube(M,Steel,.82,12,0.,{{54.,-77.,101.6},{54.,-77.,149.}});
    Tube(M,Trim,1.17,12,0.,{{54.,-77.,101.6},{54.,-77.,132.}});
    for (int J=0;J<7;++J)
        Tube(M,J%2 ? Nickel:Trim,1.42,12,0.,{{54.,-77.,129.+J*.58},{54.,-77.,129.52+J*.58}});
    Disk(M,{56.,-77.,149.},2.39,4.11,Panel,6);
    Disk(M,{52.,-77.,149.},1.4,1.67,Steel,6);
    Tube(M,Trim,.74,12,0.,{{60.,-81.,148.},{32.,-61.,152.}});
    Tube(M,Foil,.34,8,1.,{{36.,-63.,151.},{36.,-63.,145.},{32.,-63.,145.},{32.,-63.,152.}});
    M.Part({40.,-61.,152.},Axis::Face,0.,0.,11,{{0.,1.71,-75.,Trim},{.85,1.87,0.,Panel},
        {1.04,2.31,-51.,Steel},{7.87,2.39,-1.,Trim},{8.14,2.43,-9.,Nickel},{8.29,2.44,0.,Steel},
        {8.51,3.16,-71.,Trim},{10.26,3.74,-14.,Foam},{13.79,3.78,1.,Foam},
        {15.21,3.39,29.,Foam},{16.23,2.22,51.,Foam},{16.67,.47,77.,Foam}});
    for (int J=0;J<28;++J)
    {
        const double A=2.*Pi*J/28.;
        Tube(M,Panel,.093,5,0.,{{36.,-61.+2.38*std::sin(A),152.+2.38*std::cos(A)},
            {38.4,-61.+2.38*std::sin(A),152.+2.38*std::cos(A)}});
    }
    Tube(M,Wire,.39,8,4.,{{40.,-61.,152.},{47.,-61.,152.},{51.,-64.,142.},{53.,-76.,142.},
        {53.,-76.,120.},{44.,-71.,102.},{46.,-66.5,100.44},{70.,-68.,100.44},
        {113.,-72.,100.44},{115.,-72.,65.}});
}

inline void Memo(Mesh& M)
{
    const auto A=M.Vertices.size();
    Shell(M,{},Axis::Top,29.,20.,.27,.33,Lead,4,.051);
    Shell(M,{.11,0.,.23},Axis::Top,28.6,19.8,.34,.27,Cream,3,.079);
    for (int I=-5;I<=5;++I) Stroke(M,{I*1.63,0.,.593},.043,26.94,.021,Foil);
    for (int I=-7;I<=7;++I) Stroke(M,{0.,I*1.63,.59},17.39,.043,.021,Foil);
    Stroke(M,{0.,-11.12,.602},17.58,.095,.019,Carmine);
    Type(M,{4.06,.54,.64},U"ДВА СТУКА",2.43,Lead);
    Type(M,{-4.93,.61,.64},U"ЦЕЛ",3.16,Carmine);
    Pen{M,{0.,0.,.64},true}.Line(.19,Pencil,{{-10.,-.76},{-5.,-.76},{-4.,1.85},{-3.,-.76},
        {3.,-.76},{4.,1.85},{5.,-.76},{10.,-.76}});
    Yaw(M,A,{51.,55.,100.},-9.);
}
}

inline Mesh Piece(const Take&,int I)
{
    if (I==Booth) return PosadkaStudio::Set::Room();
    if (I==LeftKey || I==RightKey) return PosadkaStudio::Set::Slider();
    using namespace Detail;
    Mesh M;
    switch (I)
    {
    case Table:Trestles(M);Console(M);break;
    case Receiver:Channels(M);break;
    case Mike:Stand(M);break;
    case Notes:Memo(M);break;
    case TrackLamp:
        M.Part({},Axis::Top,0.,0.,7,{{0.,.96,0.,Lemon},{.13,.83,45.,WarmWhite}});
        break;
    case Cursor:Stroke(M,{0.,0.,.06},4.7,.14,.12,WarmWhite);break;
    case ReturnLamp:
        for (int J=0;J<8;++J) Stroke(M,{0.,-1.88+.96*J,.05},1.01,.7,.08,J>5 ? Lemon:Return);
        break;
    default:break;
    }
    return M;
}
}
