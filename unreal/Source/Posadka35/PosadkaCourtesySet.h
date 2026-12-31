// №55 «Вежливые люди». Площадка «Рубежа». Сантиметры UE.
// Начало отсчёта под ногами напарников, ось +X идёт вверх по маршу.
// Светом управляет постановка. Геометрия одинакова до и после отключения.
#pragma once
#include "PosadkaContractSet.h"

namespace PosadkaCourtesy::Set
{
using PosadkaStory::Handset::Mesh;
inline constexpr int Count=2;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;

constexpr Finish Limestone{0x8d7965,.53f,.014f},Quartz{0x9a836a,.4f,.035f},
    Obsidian{0x101b1d,.27f,.044f},Malachite{0x082624,.33f,.032f},Pearl{0xd1c6a1,.49f,.009f},
    Chalk{0xb7af98,.77f,0.f},Calcite{0x756655,.42f,.014f},Joint{0x26282a,.84f,.01f},
    Dust{0x554a39,.73f,.006f},Polish{0x413d34,.3f,.021f},Wax{0x5e260c,.28f,.025f},
    Reed{0x212f34,.43f,.23f},Copper{0x884926,.34f,.76f},Aged{0x816234,.34f,.67f},
    Bronze{0x5b411d,.28f,.67f},Anodised{0x878580,.38f,.61f},Highlight{0xd8b472,.24f,.58f},
    Pale{0xb5d9e7,.27f,.035f},Lamp{0xffeba1,.31f,.007f},Screen{0x030c11,.15f,.015f},
    Marine{0x0d424b,.31f,.022f},Tangerine{0xff6a09,.24f,.016f},Berry{0x910702,.32f,.01f};

constexpr int Treads=10;
constexpr double Start=140.,Run=31.,Rise=16.,End=Start+Run*Treads;
inline void Letter(Mesh& M,Point P,std::u32string_view Word,double ScaleCm,Finish Dye)
{
    const auto K=M.Vertices.size();
    Type(M,{},Word,ScaleCm,Dye,false);
    Yaw(M,K,P,180.);
}

// Неповторяющиеся включения в камне пола, полированные окна дорожки
// и тёмная кромка на стыке проступи с подступенком.
inline void Flecks(Mesh& M,Noise& G,Point At,double Depth,double Width,int N)
{
    for (int I=0;I<N;++I)
    {
        const double X=At.X+Depth*(G.Next()-.5),Y=At.Y+Width*(G.Next()-.5);
        const double R=.045+.42*G.Next(),K=.3+.51*G.Next(),A=G.Next()*2.*Pi;
        const Finish Color=Shade(I%3==0 ? Pearl:I%3==1 ? Calcite:Dust,.41+.79*G.Next());
        const auto Base=Mesh::Index(M.Vertices.size());
        for (int J=0;J<4;++J)
        {
            const double U=(J==1 || J==2 ? R:-R)*(.8+.37*G.Next());
            const double V=(J>=2 ? R:-R)*K;
            M.Add({X+U*std::cos(A)-V*std::sin(A),Y+U*std::sin(A)+V*std::cos(A),
                At.Z+.018+.001*(I%5)},{0.,0.,1.},Color);
        }
        M.Indices.insert(M.Indices.end(),{Base,Base+2,Base+1,Base,Base+3,Base+2});
    }
}

inline void Landing(Mesh& M)
{
    Noise G{32055};
    Stroke(M,{140.,0.,-12.},766.,497.,20.,Joint);
    // У подошв цельные плиты. Швы не приходятся на метки актёров.
    for (int I=-4;I<=2;++I) for (int J=-4;J<4;++J)
    {
        const double X=50.*I+15.,Y=60.*J+30.;
        const Finish Base=std::abs(Y)>181. ? Obsidian:std::abs(Y)>121. ? Calcite:Quartz;
        Shell(M,{X,Y,-2.38},Axis::Top,59.68,49.64,2.38,.66,Shade(Base,.87+.18*G.Next()),2,.24);
        Flecks(M,G,{X,Y,0.},47.,57.,std::abs(X)<120. && std::abs(Y)<121. ? 65:14);
    }
    Stroke(M,{-224.,0.,-1.08},27.,475.,2.16,Obsidian);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-35.,S*120.,-.094},349.,1.67,.19,Aged);
        Stroke(M,{-35.,S*125.,-.091},349.,.42,.19,Brass);
    }
    // Следы на глянце вытянуты вдоль шага перед лестницей.
    for (int I=0;I<44;++I)
    {
        const double X=127.-89.*G.Next(),Y=27.+81.*(G.Next()-.5),R=G.Next();
        const Pen Heel{M,{X,Y,.038+.001*(I%8)},true};
        Heel.Line(.017+.107*G.Next(),I%3 ? Calcite:Polish,{{-.4*R,-1.4},{0.,-.3},{R*.27,1.2+2.9*R}});
    }
    for (int I=0;I<Treads;++I)
    {
        const double X=Start+Run*I,Z=Rise*(I+1);
        Stroke(M,{X+Run*.5,20.,(Z-4.)*.5-1.1},Run,280.,Z-1.8,Joint);
        Shell(M,{X+.16,20.,Z-9.8},Axis::Face,279.,12.7,.39,.57,Shade(Calcite,.77+.25*G.Next()),2);
        Shell(M,{X+14.8,20.,Z-3.15},Axis::Top,280.,32.23,3.15,1.22,Shade(Limestone,.84+.22*G.Next()),3,.59);
        Flecks(M,G,{X+15.,20.,Z},26.,261.,43);
        Shell(M,{X-.99,20.,Z-1.58},Axis::Face,279.,2.7,.79,.66,Bronze,2,.31);
        for (double F:{1.6,2.6,3.6})
            Stroke(M,{X+F,20.,Z+.04},.41,276.,.089,F==2.6 ? Rubber:Trim);
        if (I==0 || I+1==Treads)
            Stroke(M,{X+6.8,20.,Z+.034},2.92,276.,.084,Highlight);
        for (double S:{-1.,1.})
            Stroke(M,{X+15.5,20.+S*173.,Z-8.},31.,66.,16.,Malachite);
    }
    Shell(M,{483.,0.,157.},Axis::Top,479.,66.,3.,.9,Quartz,2);
    // Подъём открывается в высокий зал. Потолочные швы находятся над светильниками.
    Stroke(M,{24.,0.,303.},533.,491.,16.,Chalk);
    Stroke(M,{272.,0.,370.},27.,490.,145.,Chalk);
    Stroke(M,{390.,0.,444.},271.,490.,17.,Chalk);
    for (int I=-3;I<=3;++I)
        Stroke(M,{10.,I*68.,294.4},485.,1.1,1.3,Trim);
    for (int I=-3;I<=3;++I)
        Stroke(M,{I*72.,0.,294.3},.91,475.,1.47,Anodised);
    Stroke(M,{-250.,0.,148.},20.,487.,306.,Chalk);
    Stroke(M,{529.,0.,219.},28.,496.,443.,Chalk);
    for (double S:{-1.,1.})
    {
        Stroke(M,{137.,S*248.,220.},763.,16.,452.,Chalk);
        for (int I=0;I<8;++I)
        {
            const double X=-193.+I*94.;
            Shell(M,{X,S*237.,-2.},Axis::Top,6.1,93.61,102.,.49,I%2 ? Malachite:Obsidian,2);
        }
        Stroke(M,{135.,S*233.8,98.6},751.,1.2,2.1,Aged);
        Stroke(M,{135.,S*234.,105.},751.,4.2,6.,Bronze);
    }
    for (int I=-4;I<=4;++I)
    {
        const double Y=52.97*I;
        Shell(M,{-240.9,Y,53.},Axis::Back,52.63,107.,7.21,.52,I%2 ? Obsidian:Malachite,2);
        for (int J=0;J<3;++J)
            Shell(M,{-240.9,Y,137.2+63.*J},Axis::Back,52.58,62.61,3.61,.86,Shade(Limestone,.91+.13*G.Next()),2);
    }
    Stroke(M,{-233.,0.,104.},6.,476.,4.,Aged);
}

inline void Handrails(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double Y=20.+138.*S;
        // Башмаки опор, точёные втулки, промежуточные струны между стойками.
        for (int I:{0,3,6,9})
        {
            const double X=Start+Run*I+13.,Z=Rise*(I+1);
            M.Part({X,Y,Z},Axis::Top,0.,0.,5,{
                {0.,5.5,0.,Trim},{.61,5.5,0.,Steel},{1.26,4.9,64.,Anodised},
                {1.63,2.41,75.,Anodised},{2.,2.28,0.,Trim},{7.2,2.28,0.,Anodised},
                {7.61,2.,32.,Steel},{81.,2.,0.,Steel},{81.61,2.12,26.,Aged},
                {84.,2.12,0.,Brass},{84.81,1.91,38.,Aged},{89.,1.6,0.,Steel}});
            for (double Sign:{-1.,1.}) Shell(M,{X+3.9*Sign,Y,Z+1.26},Axis::Top,1.21,1.21,.47,.605,Nickel,2);
        }
        for (int J=0;J<3;++J)
            Tube(M,Anodised,1.15,11,2.,{{153.,Y,36.+22.*J},{432.,Y,180.+22.*J}});
        Tube(M,Wax,3.15,18,11.,{{121.,Y,96.},{121.,Y,106.},{153.,Y,106.},
            {432.,Y,250.},{488.,Y,250.},{488.,Y,238.}});
        for (double X:{133.,468.})
            Tube(M,Brass,3.44,18,2.,{{X,Y,X==133. ? 106.:250.},{X+2.62,Y,X==133. ? 106.:250.}});
    }
}

inline void Wall(Mesh& M)
{
    // Карниз и каменное панно в латунной рамке.
    Shell(M,{-238.,0.,173.},Axis::Back,239.,118.,6.,4.,Obsidian,4,1.2);
    Shell(M,{-232.1,0.,173.},Axis::Back,232.,111.,2.,2.,Aged);
    Shell(M,{-230.4,0.,173.},Axis::Back,229.1,108.1,1.6,1.81,Malachite);
    for (int I=0;I<21;++I)
    {
        const double Y=(I-10)*10.7;
        for (double Z:{126.,219.})
            Shell(M,{-229.,Y,Z},Axis::Back,6.,.73,.5,.34,Brass,2);
    }
    for (double S:{-1.,1.})
    {
        for (double Z:{124.,222.})
            Shell(M,{-228.91,109.*S,Z},Axis::Back,2.41,2.41,.93,1.205,Highlight);
        for (int I=0;I<4;++I)
            Shell(M,{-238.,S*(126.+5.79*I),162.},Axis::Back,3.4,252.,4.7,1.13,
                I==1 ? Bronze:Wax,2,.61);
    }
    for (int I=0;I<4;++I)
        Letter(M,{-228.65+.48*I,.46*I,183.+.3*I},U"РУБЕЖ",34.,I==3 ? Highlight:Bronze);
    Letter(M,{-228.29,0.,143.},U"ХАРОВСК   35",10.3,Pearl);

    // Часы с латунной окантовкой, глубокой лункой циферблата и осью стрелок.
    constexpr double Y=185.,Z=173.;
    M.Part({-237.6,Y,Z},Axis::Back,0.,0.,19,{
        {0.,26.1,-20.,Bronze},{4.,26.6,0.,Aged},{4.84,26.5,44.,Highlight},
        {5.22,25.81,90.,Brass},{5.22,24.61,90.,Aged},{4.1,23.8,144.,Bronze},
        {3.11,23.8,180.,Bronze},{3.1,23.52,90.,Pearl}});
    for (int I=0;I<60;++I)
    {
        const double A=Pi*I/30.,R=I%5==0 ? 19.41:21.27;
        Tube(M,Obsidian,I%5 ? .19:.47,6,.11,{{-234.14,Y+R*std::cos(A),Z+R*std::sin(A)},
            {-234.14,Y+22.48*std::cos(A),Z+22.48*std::sin(A)}});
    }
    Tube(M,Obsidian,.83,10,.36,{{-233.53,Y,Z},{-233.53,Y-9.,Z-8.4}});
    Tube(M,Obsidian,.54,10,.36,{{-232.21,Y,Z},{-232.21,Y+8.94,Z-15.48}});
    Shell(M,{-234.38,Y,Z},Axis::Back,3.,3.,3.2,1.5,Brass,5);

    // Экран очереди, номер в тон отпечатанной квитанции.
    Shell(M,{-238.,-188.,174.},Axis::Back,76.,46.,5.,2.9,Trim,4);
    Shell(M,{-233.2,-188.,174.},Axis::Back,74.,44.,1.7,1.9,Ebony);
    Shell(M,{-231.61,-188.,174.},Axis::Back,69.,39.,.74,1.5,Screen);
    Letter(M,{-230.74,-188.,185.},U"ОКНО    2",6.1,Chalk);
    Letter(M,{-230.74,-188.,169.},U"В 035",12.2,Tangerine);
    Tube(M,Wire,.64,9,3.,{{-234.,-209.,153.},{-234.,-209.,140.},{-234.,-217.,140.},{-237.,-217.,101.}});

    // Двойные двери в глубине второго этажа.
    for (double S:{-1.,1.})
    {
        const double B=20.+48.*S;
        Shell(M,{515.6,B,268.},Axis::Face,95.7,215.,5.,2.,Wax);
        Shell(M,{510.8,B,281.},Axis::Face,78.,156.,2.,2.,Brass);
        Shell(M,{509.4,B,281.},Axis::Face,75.,153.,1.8,1.5,Malachite);
        Tube(M,Brass,1.66,12,6.,{{509.,20.+14.*S,244.},{499.,20.+14.*S,244.},
            {499.,20.+14.*S,298.},{509.,20.+14.*S,298.}});
    }
    Type(M,{514.85,20.,398.},U"ЗАЛ  2",12.,Obsidian,false);
}

inline void Window(Mesh& M)
{
    const auto StartAt=M.Vertices.size();
    // Кассовая стойка, бронзовые направляющие, задвинутые жалюзи,
    // приёмные лотки и настенные таблички.
    Shell(M,{2.1,0.,103.},Axis::Top,401.,43.,4.7,1.9,Wax,3,.86);
    Shell(M,{3.1,0.,107.5},Axis::Top,403.,44.,1.29,.55,Quartz);
    for (int I=-1;I<=1;++I)
    {
        const double Y=I*127.;
        Shell(M,{-.72,Y,181.},Axis::Back,126.,145.,7.,1.6,Anodised);
        Shell(M,{5.74,Y,181.},Axis::Back,119.,137.,1.4,1.4,Marine);
        for (int J=0;J<20;++J)
        {
            const double Z=245.-5.7*J;
            Stroke(M,{8.,Y,Z},1.1,113.,4.93,J%3 ? Calcite:Limestone);
            Stroke(M,{8.49,Y,Z-2.2},1.77,113.,.62,Pearl);
        }
        for (double S:{-1.,1.})
        {
            Tube(M,Anodised,.34,8,1.,{{9.7,Y+S*47.,136.},{9.7,Y+S*47.,248.}});
            Tube(M,Brass,1.32,10,1.,{{4.6,Y+S*60.,109.},{4.6,Y+S*60.,256.}});
        }
        Shell(M,{7.03,Y,118.},Axis::Back,79.,11.,1.4,1.5,Obsidian);
        Shell(M,{8.08,Y,118.},Axis::Back,68.,8.,.81,1.4,Joint);
        Shell(M,{9.6,Y,108.8},Axis::Top,77.,23.,.72,.31,Trim);
        for (double D:{-10.,10.})
            Shell(M,{9.6+D,Y,109.29},Axis::Top,73.,1.41,.72,.46,Anodised,2);
        Shell(M,{8.,Y,219.},Axis::Back,69.,24.,2.9,1.4,Brass);
        Shell(M,{10.76,Y,219.},Axis::Back,66.,21.,.71,1.,Malachite);
        Letter(M,{11.56,Y,219.},I==0 ? U"КАССА 2":I>0 ? U"КАССА 1":U"КАССА 3",7.68,Pearl);
        for (double D:{-29.4,29.4}) Shell(M,{11.41,Y+D,219.},Axis::Back,1.03,1.03,.52,.515,Nickel);
    }
    // Конвектор и отводы под столешницей.
    for (double Z:{27.,65.})
        Tube(M,Anodised,1.69,12,8.,{{6.,-76.,Z},{19.,-76.,Z},{19.,78.,Z},{6.,78.,Z}});
    for (int J=-10;J<=10;++J)
    {
        const double Y=6.16*J;
        Shell(M,{12.,Y,46.},Axis::Back,4.39,51.,11.,2.11,Chalk,3,.94);
        Stroke(M,{22.92,Y,46.},.71,1.9,41.,Pearl);
    }
    Yaw(M,StartAt,{0.,-240.,0.},90.);
}

inline void Cabinets(Mesh& M)
{
    const auto StartAt=M.Vertices.size();
    // Массив тёплого шпона. На каждой абонентской ячейке есть
    // рамка под карточку, откидная ручка и полированная накладка.
    Shell(M,{3.,0.,102.},Axis::Back,330.,201.,23.,2.3,Wax,3,1.2);
    Shell(M,{25.65,0.,117.},Axis::Back,316.,149.,1.8,1.,Obsidian);
    for (double Z:{37.,198.})
    {
        Shell(M,{23.,0.,Z},Axis::Back,333.,5.11,6.,1.13,Bronze,3,.67);
        Shell(M,{28.86,0.,Z},Axis::Back,330.,1.8,.93,.81,Highlight,2);
    }
    Noise G{891};
    for (int I=-3;I<=3;++I) for (int J=0;J<5;++J)
    {
        const double Y=I*43.9,Z=59.+J*28.8;
        Shell(M,{27.33,Y,Z},Axis::Back,43.15,28.1,1.52,.76,Shade(Reed,.74+.42*G.Next()),2);
        Shell(M,{28.74,Y,Z+3.61},Axis::Back,18.6,6.81,.6,.53,Aged,2);
        Shell(M,{29.31,Y,Z+3.61},Axis::Back,17.,5.,.22,.42,Shade(Pearl,.71+.22*G.Next()),1);
        const int N=(4-I)+J*7;
        // В кассе наборных цифр есть 0–8. Для девятки переворачиваем шестёрку.
        for (int K=0;K<2;++K)
        {
            const int D=K ? N%10:N/10;
            const auto Code=char32_t(U'0'+(D==9 ? 6:D));
            const auto Begin=M.Vertices.size();
            Type(M,{},std::u32string_view(&Code,1),2.61,Obsidian,false);
            if (D==9) for (auto L=Begin;L<M.Vertices.size();++L)
            {
                auto& V=M.Vertices[L];
                for (auto* A:{V.Position,V.Normal}) {A[1]=-A[1];A[2]=-A[2];}
            }
            Yaw(M,Begin,{29.61,Y+(.5-K)*.959*2.61,Z+3.61},180.);
        }
        Tube(M,Brass,.66,9,2.62,{{28.71,Y-6.,Z-4.3},{32.,Y-6.,Z-6.6},{32.,Y+6.,Z-6.6},{28.71,Y+6.,Z-4.3}});
        Shell(M,{28.74,Y+15.,Z},Axis::Back,3.5,3.5,.71,1.75,Copper);
        Stroke(M,{29.57,Y+15.,Z},.25,.43,1.8,Joint);
    }
    Shell(M,{-.8,0.,231.},Axis::Back,187.,31.,2.,1.4,Malachite);
    Letter(M,{1.34,0.,231.},U"ПОЧТА  БАНКА",11.41,Chalk);
    Yaw(M,StartAt,{0.,240.,0.},-90.);
}

inline void Lights(Mesh& M)
{
    for (int I:{0,1})
    {
        const double X=I ? 138.:-28.,Y=I ? 50.:0.;
        Shell(M,{X,Y,284.},Axis::Top,134.,53.,10.5,2.84,Trim,4,1.42);
        Shell(M,{X,Y,283.69},Axis::Top,132.,51.,1.36,1.22,Chalk,3,.41);
        for (double S:{-1.,1.})
        {
            Shell(M,{X+S*11.4,Y,279.},Axis::Top,123.,18.5,6.,2.1,I ? Pale:Lamp,4,.78);
            Tube(M,Steel,.86,9,1.2,{{X+S*22.,Y-64.,280.},{X+S*22.,Y+64.,280.}});
        }
        for (int J=-6;J<=6;++J)
            Shell(M,{X,Y+J*9.8,278.68},Axis::Top,.71,47.,5.8,.32,Anodised,2);
    }
    // Выносной плафон над панно, поворотные шарниры и подводка.
    Tube(M,Wire,1.04,9,4.,{{-237.1,54.,244.},{-221.,54.,244.},{-221.,54.,223.}});
    Tube(M,Aged,1.86,12,3.,{{-238.,54.,244.},{-230.,54.,244.}});
    Shell(M,{-221.,54.,217.},Axis::Top,31.,17.,8.,3.,Bronze,4,.96);
    Shell(M,{-221.,54.,214.5},Axis::Top,26.,12.,3.6,1.5,Tangerine,3,.84);
}
}
inline Mesh Piece(int I)
{
    Mesh M;
    if (I==0) Detail::Landing(M);
    else if (I==1)
    {
        Detail::Handrails(M);
        Detail::Wall(M);
        Detail::Window(M);
        Detail::Cabinets(M);
        Detail::Lights(M);
    }
    return M;
}
}
