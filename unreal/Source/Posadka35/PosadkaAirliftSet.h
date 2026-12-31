// №69. Вымышленный аэроклуб «Сосны». Все размеры в см UE.
#pragma once
#include "PosadkaAirliftProps.h"
#include "PosadkaProofSet.h"
#include "PosadkaStudioSet.h"
#include "PosadkaSpotSet.h"

namespace PosadkaAirlift::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStudio::Set::Detail;
using PosadkaStory::Handset::Point;
namespace Yard=PosadkaSpot::Set::Detail;
constexpr Finish Spruce{0x123730,.46f,.17f},Sage{0x54634e,.65f,.076f},Night{0x020813,.79f,.088f},
    Ochre{0xc48114,.56f,.067f},RedInk{0x8d180c,.77f,.014f},InkBlue{0x092369,.79f,.002f},
    Carbon{0x191833,.49f,.002f},Cold{0x76d7fc,.28f,.035f},Caution{0xff9a12,.32f,.031f},
    Pass{0x08ef90,.37f,.023f},Silver{0xacb5be,.31f,.64f};
inline void Doors(Mesh& M)
{
    // Две откатные створки. Путь, прижимные ролики, стопоры, кабели.
    const auto Start=M.Vertices.size();
    Stroke(M,{432.,0.,244.},18.,1780.,488.,Night);
    for (double S:{-1.,1.})
    {
        const double Y=S*210.;
        Shell(M,{418.,Y,192.},Axis::Face,419.,382.,9.,3.,Spruce,4,.68);
        Noise R{S<0. ? 6913u:6967u};
        for (int I=0;I<25;++I)
        {
            const double A=Y+16.*(I-12.);
            const Finish PanelTone=Yard::Tint(Spruce,.88+.27*R.Next());
            Stroke(M,{407.,A,191.},5.2,6.8,371.,PanelTone);
            for (double H:{32.,112.,322.}) Disk(M,{404.3,A,H},.61,.81,Steel,3);
        }
        for (double Z:{8.,118.,302.,378.})
            Stroke(M,{402.,Y,Z},9.,419.,8.,Yard::Tint(Sage,.7));
        for (double D:{-1.,1.})
        {
            const auto B=Y+194.*D;
            Stroke(M,{397.,B,190.},9.,8.,370.,Spruce);
            Disk(M,{397.,B,381.},11.,9.,Steel,8);
            Disk(M,{388.,B,381.},5.7,3.6,Nickel,6);
        }
        Tube(M,Trim,2.15,11,8.,{{386.,S*32.,137.},{374.,S*32.,136.},{374.,S*32.,83.},{386.,S*32.,83.}});
        for (int I=0;I<8;++I)
        {
            const double A=Y+46.*(I-3.5);
            Shell(M,{404.,A,245.},Axis::Face,46.,69.,7.,1.,Nickel,3,.45);
            Plaque(M,{396.83,A,245.},40.8,63.7,.42,1.5,I%3 ? Night:Weave);
            for (int J=0;J<7;++J) Stroke(M,{396.13,A+5.54*(J-3),245.},.45,.72,62.7,Panel);
            Stroke(M,{395.9,A,251.},1.4,46.,2.,Steel);
        }
        const double Post=S*449.;
        Stroke(M,{411.,Post,241.},38.,42.,482.,Sage);
        for (int I=0;I<10;++I) Stroke(M,{390.,Post,I*15.+7.5},5.,41.,14.9,I%2 ? Rubber:Ochre);
        Tube(M,Steel,3.61,11,6.,{{374.,Post,0.},{374.,Post,314.},{386.,Post,329.},{386.,Post,478.}});
        for (int I=0;I<4;++I) Stroke(M,{384.,Post,46.+I*74.},24.,10.,4.,Steel);
        Tube(M,Wire,1.12,8,18.,{{369.,Post,462.},{313.,Post,405.},{305.,Post,243.},{366.,Post,214.}});
        for (int I=0;I<27;++I)
            Stroke(M,{415.,Post+S*(36.+I*14.),227.},17.,8.,447.,Yard::Tint(Spruce,.78+.3*R.Next()));
    }
    Stroke(M,{384.,0.,398.},19.,942.,15.,Trim);
    Stroke(M,{387.,0.,2.},26.,916.,4.,Steel);
    for (double X:{377.,394.}) Stroke(M,{X,0.,4.1},3.,912.,1.,Rubber);
    Stroke(M,{384.,0.,465.},123.,1880.,11.,Spruce);
    Stroke(M,{321.,0.,465.},6.,1880.,23.,Steel);
    // Читается над плечом актёра между двух светильников.
    Shell(M,{397.,-184.,171.},Axis::Face,294.,65.,12.,4.,Silver,4,.8);
    Plaque(M,{384.8,-184.,171.},288.,59.,.52,3.,Bank);
    Type(M,{384.,-181.,181.},U"СОСНЫ  35",23.,WarmWhite,false);
    Type(M,{384.,-181.,153.},U"АВИАКЛУБ",12.6,Cold,false);
    for (double S:{-1.,1.})
    {
        Shell(M,{377.,S*198.,319.},Axis::Face,177.,22.,34.,1.67,Panel,4,.59);
        for (double H:{315.,322.}) Shell(M,{342.,S*198.,H},Axis::Face,167.,5.,4.,2.,Frost,4,.51);
        for (int I=-3;I<=3;++I) Stroke(M,{338.,S*198.+I*27.,319.},4.,1.2,21.,Nickel);
        Tube(M,Wire,1.41,8,11.,{{381.,S*445.,363.},{378.,S*305.,357.},{371.,S*267.,322.}});
    }
    Yaw(M,Start,{},180.);
}

inline void Apron(Mesh& M)
{
    const auto A=M.Vertices.size();
    Yard::Asphalt(M);
    Yaw(M,A,{},180.);
    Doors(M);
    // Стойка контроля и край рулёжной полосы за турникетом.
    for (double S:{-1.,1.})
    {
        for (int I=0;I<13;++I)
        {
            const double X=-330.+102.*I,Y=S*588.;
            Stroke(M,{X,Y,116.},7.,7.,232.,Steel);
            Stroke(M,{X+51.,Y,66.},99.,4.,5.,Steel);
            Stroke(M,{X+51.,Y,194.},99.,4.,4.,Steel);
            for (int J=1;J<7;++J) Stroke(M,{X+J*14.6,Y,117.},1.88,2.,175.,Trim);
            for (double Z:{212.,226.}) Stroke(M,{X+51.,Y,Z},101.,.66,.66,Wire);
            if (!(I%2))
            {
                M.Part({X,Y,230.},Axis::Top,0.,0.,7,{{0.,7.,-60.,Panel},{7.,6.,17.,Steel},
                    {8.,4.6,63.,Nickel},{14.,4.,5.,S<0. ? Rose:Cold},{16.,1.7,63.,WarmWhite}});
            }
        }
        Stroke(M,{171.,S*321.,47.},16.,19.,94.,Spruce);
        Stroke(M,{171.,S*321.,95.},29.,29.,39.,Sage);
        Disk(M,{156.,S*321.,94.},10.2,4.,Steel,6);
        for (int I=0;I<13;++I) Stroke(M,{162.,S*(143.+I*17.),110.},6.,16.97,12.,I%2 ? RedInk:Cream);
    }
    // Прожектор и раструб громкоговорителя на общей мачте.
    Tube(M,Steel,5.,12,0.,{{-94.,-163.,0.},{-94.,-163.,285.}});
    Tube(M,Nickel,2.54,9,4.,{{-94.,-163.,259.},{-94.,-118.,259.},{-94.,-118.,278.}});
    Tube(M,Wire,1.26,9,5.,{{-101.,-162.,0.},{-101.,-162.,248.},{-106.,-120.,245.},{-103.,-118.,278.}});
    Yard::Projector(M,{-94.,-118.,278.},-134.,36.,WarmWhite);
    const auto K=M.Vertices.size();
    M.Part({},Axis::Face,0.,0.,12,{{0.,6.,-59.,Weave},{11.,7.,-6.,Panel},
        {27.,13.,-21.,Sage},{36.,21.,-39.,Foil},{38.,22.,11.,Silver},{39.,21.,62.,Silver},
        {36.,20.,134.,Bank},{14.,5.,146.,Panel}});
    Disk(M,{-19.,0.,0.},4.,6.,Trim,5);
    Yaw(M,K,{-94.,-163.,213.},-129.);
    for (double Z:{42.,139.,226.}) Tube(M,Panel,7.2,11,0.,{{-94.,-163.,Z},{-94.,-163.,Z+4.}});
}


inline void Machine(Mesh& M)
{
    // Рельс с разрезом под ленту, латунные ролики и три окна контроля.
    Shell(M,{77.,-22.,100.},Axis::Top,39.,20.,6.83,2.1,Spruce,5,.62);
    Plaque(M,{77.,-22.,106.81},37.8,18.82,.23,1.52,Silver,5,Axis::Top);
    Plaque(M,{77.,-22.,107.01},35.,17.6,.079,.96,Bank,5,Axis::Top);
    Type(M,{83.5,-22.,107.12},U"КОНТРОЛЬ",1.36,Frost);
    for (int K=1;K<=3;++K)
    {
        const double Y=Slot(K);
        Type(M,{74.3,Y,107.13},K==1 ? U"1":K==2 ? U"2":U"3",2.91,Cream);
        Plaque(M,{77.8,Y,107.10},6.6,2.33,.019,.58,Weave,4,Axis::Top);
        for (double D:{-2.78,2.78}) Stroke(M,{77.8,Y+D,107.14},1.67,.17,.05,Panel);
        if (K<3) Stroke(M,{76.,Y+5.,107.16},11.,.088,.034,Panel);
    }
    for (double D:{-1.,1.})
    {
        for (double X:{69.,85.}) Crosshead(M,{X,-22.+D*18.,107.07});
        Tube(M,Nickel,.84,11,0.,{{51.,-22.+D*9.,101.},{51.,-22.+D*9.,107.7}});
        // Поперечные скобы опираются на боковые полозья, под ними
        // свободно проходит бланк даже вместе с оттиском.
        Tube(M,Trim,1.05,11,0.,{{42.5,-22.+D*9.,101.42},{59.5,-22.+D*9.,101.42}});
        Stroke(M,{51.+D*8.5,-28.,100.39},.8,69.,.78,Foil);
    }
    // Подпружиненная матрица, зазор над синей копировальной бумагой.
    Shell(M,{51.,-22.,105.14},Axis::Top,23.,5.8,1.82,1.14,Sage,4,.27);
    Tube(M,Steel,2.,14,0.,{{51.,-22.,103.26},{51.,-22.,107.25}});
    for (int K=0;K<6;++K)
        Tube(M,Silver,2.18,12,0.,{{51.,-22.,103.29+.27*K},{51.,-22.,103.45+.27*K}});
    Shell(M,{51.,-55.,100.55},Axis::Top,27.,17.6,4.13,1.11,Panel,4,.52);
    for (double D:{-1.,1.}) Stroke(M,{51.+D*8.4,-55.,100.72},.86,26.,1.44,Panel);
    Type(M,{51.,-55.,104.72},U"ВОЗВРАТ",1.69,Silver);
    for (int I=-3;I<=3;++I) Stroke(M,{57.,-55.+I*2.8,104.71},1.82,.63,.051,Wire);
    Tube(M,Wire,.48,8,3.,{{87.,-26.,102.},{97.,-26.,102.},{108.,-35.,100.52},{109.,-35.,22.}});
}

inline void OfficeProps(Mesh& M)
{
    // Потёртая кассовая сумка с опломбированной скобой, две пачки билетов.
    Shell(M,{87.,44.,100.},Axis::Top,52.,26.,6.46,2.12,Leather,6,.93);
    Shell(M,{87.,44.,106.17},Axis::Top,52.41,26.33,.84,2.36,Birch,6,.27);
    Shell(M,{87.,44.,106.92},Axis::Top,52.,26.,1.13,2.,Leather,6,.47);
    for (int K=0;K<45;++K) Stroke(M,{99.3,21.5+K,108.06},.21,.61,.038,Birch);
    Tube(M,Steel,.19,8,.57,{{98.,44.,108.05},{98.,44.,109.4},{95.,44.,109.4},{95.,44.,108.}});
    Tube(M,Wire,.18,8,.85,{{96.,44.,108.3},{96.,48.,111.},{96.,51.,108.2},{92.,52.,108.}});
    Shell(M,{92.,51.,108.},Axis::Top,3.6,2.4,.61,1.07,Carmine);
    for (double Y:{26.,62.})
    {
        for (int K=0;K<6;++K)
            Shell(M,{86.+.19*std::sin(K),Y,108.04+.47*K},Axis::Top,10.,14.47,.467,.41,K%2 ? Cream:Frost,3,.052);
        Stroke(M,{86.,Y,110.91},14.35,2.68,.117,Ochre);
        Type(M,{91.,Y,111.03},U"БИЛЕТ",1.61,Bank);
        Type(M,{81.,Y,111.03},U"35",2.,RedInk);
    }
    Plaque(M,{86.,44.,108.09},21.1,9.5,.077,.51,Cream,3,Axis::Top);
    Type(M,{87.9,44.,108.195},U"НИЗКИЙ ТАЗ",1.64,Bank);
    Type(M,{83.96,44.,108.193},U"КАССА",1.91,RedInk);
    // Дополнительный источник — колпак над бланком. Бакелит, гайки, пружина.
    M.Part({89.,-65.,100.},Axis::Top,0.,0.,10,{{0.,9.,-78.,Rubber},{1.,9.4,0.,Panel},
        {1.4,8.1,67.,Nickel},{2.7,2.7,74.,Spruce},{2.96,2.1,73.,Trim}});
    Tube(M,Spruce,1.28,12,6.,{{89.,-65.,102.},{89.,-65.,135.},{82.,-65.,149.},{70.,-64.,149.}});
    Tube(M,Wire,.46,8,3.,{{85.,-65.,104.},{85.,-65.,134.},{80.,-65.,144.},{70.,-64.,144.}});
    Disk(M,{88.,-65.,135.},2.9,5.,Steel,6);
    M.Part({70.,-64.,132.},Axis::Top,0.,0.,12,{{.81,3.,-43.,Frost},{1.,4.,-61.,WarmWhite},
        {4.,5.,-65.,WarmWhite},{0.,11.9,-103.,Cream},{.6,12.6,-29.,Silver},
        {1.1,12.5,12.,Spruce},{11.,6.,31.,Spruce},{12.,3.8,63.,Trim},{17.23,2.,24.,Nickel}});
}

inline void Music(Mesh& M)
{
    // Футляр с тиражной дорожкой местного показа.
    Shell(M,{75.,7.,100.},Axis::Top,14.22,12.47,1.26,.26,Weave,4,.085);
    M.Part({75.,7.,101.27},Axis::Top,0.,0.,16,{{0.,5.96,-66.,Trim},{.082,5.99,0.,Nickel},
        {.11,5.67,87.,Foil},{.112,4.87,86.,Cold},{.138,4.7,81.,Cobalt},
        {.147,1.25,88.,Silver},{.151,.89,86.,Carbon}});
    Type(M,{77.42,7.,101.45},U"БПАН",1.35,Cream);
    Type(M,{72.17,7.,101.45},U"МИКС",1.11,WarmWhite);
    for (double D:{-1.,1.}) Stroke(M,{75.,7.+D*6.71,101.33},11.,.29,.17,Silver);
    for (int K=0;K<11;++K) Stroke(M,{72.,.41+K*.13,101.47},2.2,.077,.061,Wire);
}

inline void Blank(Mesh& M)
{
    Shell(M,{},Axis::Top,27.,15.,.067,.35,Carbon,3,.012);
    Shell(M,{.21,.38,.067},Axis::Top,26.,14.,.086,.29,Cream,3,.021);
    Stroke(M,{.2,-8.66,.177},11.81,.085,.024,RedInk);
    Type(M,{4.69,.55,.179},U"СОСНЫ   ТАЛОН",1.31,Bank);
    Type(M,{-4.59,.55,.179},U"КОНТРОЛЬ",1.07,Bank);
    for (double X:{-2.83,2.99}) Stroke(M,{X,.43,.176},.047,24.,.035,Sage);
    for (int J=0;J<15;++J)
        Stroke(M,{-.26,-11.11+.14*std::sin(J),.177},4.14,.037,.034,Bank);
}
}

inline Mesh Piece(const Take& V,int I)
{
    using namespace Detail;
    Mesh M;
    switch (I)
    {
    case Hangar:Apron(M);break;
    case Desk:PosadkaProof::Set::Detail::Table(M);break;
    case Equipment:Machine(M);break;
    case Office:OfficeProps(M);break;
    case Packet:Music(M);break;
    case Stencil:Blank(M);break;
    case Handle:
        // В нижней точке шток касается ленты на Z=100,269.
        Tube(M,Nickel,1.29,13,0.,{{0.,0.,-8.671},{0.,0.,-1.81}});
        Shell(M,{0.,0.,-3.04},Axis::Top,5.,3.6,.47,1.07,Nickel,4,.12);
        Shell(M,{0.,0.,-2.58},Axis::Top,5.,3.6,2.58,1.07,Russet,4,.38);
        break;
    case Lamp:
        Shell(M,{},Axis::Top,6.28,2.04,.24,.47,Pass,4,.11);
        for (int K=0;K<4;++K) Stroke(M,{0.,K*1.37-2.05,.247},1.7,.97,.034,WarmWhite);
        break;
    case Target:
        for (double D:{-1.,1.}) Tube(M,Caution,.23,7,0.,{{-.6,D*1.88,.29},{.56,0.,.29}});
        break;
    case Ink:
        Type(M,{0.,1.53,.21},V.Code==1 ? U"РЕЙС  351":V.Code==2 ? U"РЕЙС  352":U"РЕЙС  353",1.83,InkBlue);
        for (double D:{-1.,1.}) Stroke(M,{D*1.89,1.5,.223},.13,17.8,.032,InkBlue);
        break;
    default:break;
    }
    return M;
}
}
