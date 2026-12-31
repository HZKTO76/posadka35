// №59 «Общак». Бокс БПАН и дубовая плита те же, что в №52.
// Все размеры в сантиметрах. Эскизы купюр условны, цифры табло берутся
// из той же сметы, что и запись в журнал. Цвет, металл и шероховатость MI_1.
#pragma once
#include "PosadkaFundProps.h"
#include "PosadkaAdvanceSet.h"

namespace PosadkaFund::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaAdvance::Set::Detail::Rim;
using PosadkaStudio::Set::Detail::Crosshead;
using PosadkaDuet::Set::Detail::Shade;
constexpr Finish Cobalt{0x0d3846,.43f,.27f},Border{0x051d25,.34f,.42f},
    Bond{0xb6c3a5,.81f,.001f},Marking{0x283f36,.64f,.001f},Wrap{0xedddaf,.79f,.001f},
    PaperWhite{0xe8e2cf,.89f,.001f},Violet{0x231269,.67f,.002f},Lead{0x0b0b12,.79f,.001f},
    BrickRed{0xab1908,.64f,.002f},KeyRed{0xa2170d,.33f,.04f},Worn{0x956336,.66f,.53f},
    Calculator{0x303638,.47f,.04f},Plastic{0xa8a18b,.41f,.014f},
    Cold{0x7af3d8,.22f,.017f},Ghost{0x0b241e,.19f,.02f},Lens{0x03110f,.152f,.02f};

inline void Wreath(Mesh& M,Point P,double Radius,double Width,Finish F)
{
    const Pen Draw{M,P,true};
    for (int K=0;K<36;++K)
    {
        const double A=K*Pi/18.,B=(K+1)*Pi/18.;
        Draw.Line(Width,F,{{Radius*std::cos(A),Radius*std::sin(A)},{Radius*std::cos(B),Radius*std::sin(B)}});
    }
}

// Уложенные стопки видимой части выручки. По бокам торцы бумаги и ленты,
// на верхнем листе гравюра шестерни. Нижние слои скрыты гранями кассы.
inline void Bundle(Mesh& M,Point At,int Index)
{
    const auto Begin=M.Vertices.size();
    Noise G{unsigned(5905+Index)};
    const double H=At.Z;
    const double Band=.35*(G.Next()-.5);
    const auto F=Index%3 ? Marking:Violet;
    const auto PaperTint=Shade(Bond,.91+.09*G.Next());
    Stroke(M,{0.,0.,(H-1.)*.5},6.44,15.42,H-1.,Shade(PaperTint,.88));
    for (int K=1;K<6;++K)
    {
        const double Z=H-K*1.08;
        Stroke(M,{0.,0.,Z},6.49,15.458,.056,Shade(Bond,.45+.16*G.Next()));
    }
    for (double S:{-1.,1.})
    {
        Stroke(M,{3.242*S,Band,H*.5},.036,3.21,H,Wrap);
        Stroke(M,{0.,7.72*S,H-1.15},6.25,.06,.064,Ink);
    }
    // Скруглённое плечо пачки и выступающие слои у верхнего среза.
    Shell(M,{0.,0.,H-1.01},Axis::Top,15.52,6.54,1.01,.14,PaperTint,2,.061);
    for (int J=0;J<4;++J)
        Stroke(M,{-3.27,.07*J,H-.21*J-.12},.018,15.01-.21*J,.025,Shade(Bond,.69+.18*G.Next()));
    const Pen Draw{M,{0.,0.,H+.01},true};
    Draw.Line(.076,Marking,{{-7.33,-2.91},{-7.33,2.91},{7.33,2.91},{7.33,-2.91},{-7.36,-2.91}});
    for (double S:{-1.,1.})
    {
        Type(M,{S*1.96,S*5.51,H+.015},U"100",.93,F);
        Pen{M,{-S*1.91,5.78*S,H+.015},true}.Star(.81,F);
        for (int I=-2;I<=2;++I)
            Draw.Line(.054,F,{{S*4.96,.12*I},{S*5.55,.12*I+.08},{S*6.94,.12*I}});
        Wreath(M,{0.,S*3.32,H+.016},1.31,.096,F);
        Type(M,{0.,S*3.32,H+.016},U"35",.83,F);
        for (int K=0;K<14;++K)
        {
            const double C=std::cos(K*Pi/7.),D=std::sin(K*Pi/7.);
            Draw.Line(.19,F,{{S*3.32+1.3*C,1.3*D},{S*3.32+1.55*C,1.55*D}});
        }
    }
    Plaque(M,{0.,Band,H+.014},3.26,6.56,.042,.075,Wrap,2,Axis::Top);
    for (double S:{-1.,1.})
        Pen{M,{0.,Band+S*1.31,H+.062},true}.Line(.14,F,{{0.,-3.18},{0.,3.18}});
    Type(M,{1.65,Band,H+.065},U"35",.78,BrickRed);
    for (int I=0;I<7;++I)
        Pen{M,{-2.07+.21*I,Band,H+.065},true}.Line(I%3 ? .047:.12,Lead,{{-.87,0.},{.87,0.}});
    Yaw(M,Begin,{At.X,At.Y,1.03},.86*(G.Next()-.5));
}

// Коробка с завальцованной кромкой, двойными петлями, утопленной
// личинкой и следами копирования ключа на лицевой стороне.
inline Mesh Box()
{
    Mesh M;
    Shell(M,{},Axis::Top,42.,42.,1.,1.05,Cobalt,5,.28);
    Shell(M,{0.,0.,.94},Axis::Top,40.07,40.07,.09,.43,Felt,3,.03);
    for (double S:{-1.,1.})
    {
        Shell(M,{0.,20.44*S,.87},Axis::Top,1.09,41.82,12.8,.44,Cobalt,4,.21);
        Shell(M,{0.,20.36*S,13.52},Axis::Top,1.28,41.78,.45,.53,Steel,4,.16);
        Shell(M,{0.,20.38*S,13.85},Axis::Top,.96,41.4,.15,.43,Border,4,.065);
        for (double X:{-17.,16.})
            Crosshead(M,{X,20.42*S,13.94});
    }
    for (double S:{-1.,1.})
    {
        const double Y=9.09*S;
        for (int I=0;I<5;++I)
        {
            const int J=I+(S>0. ? 5:0);
            Bundle(M,{-12.44+6.95*I,Y,12.72-1.08*(J%3)},J);
        }
    }
    Shell(M,{1.71,0.,.95},Axis::Top,.65,36.,12.94,.28,Border,3,.13);
    Shell(M,{20.33,0.,.9},Axis::Top,40.,1.21,12.89,.48,Cobalt);
    Shell(M,{-19.,0.,.9},Axis::Top,39.84,4.,12.65,.75,Cobalt);
    Shell(M,{-19.,0.,13.36},Axis::Top,39.8,3.94,.64,.71,Border,4,.18);
    for (double S:{-1.,1.})
    {
        Disk(M,{-20.97,9.21*S,7.},1.64,.37,Trim,6);
        Disk(M,{-21.27,9.21*S,7.},.91,.54,Nickel);
        Tube(M,Steel,.57,12,1.01,{{-21.57,S*9.21,7.},{-21.57,S*9.21,3.13},{-21.57,S*5.56,3.13}});
        Crosshead(M,{-19.,S*17.9,14.});
    }
    Tube(M,Rubber,.85,12,0.,{{-21.57,-5.63,3.13},{-21.57,5.63,3.13}});
    Disk(M,{-20.99,0.,9.65},2.04,.46,Trim,6);
    Disk(M,{-21.4,0.,9.65},1.56,.17,Brass);
    Disk(M,{-21.54,0.,9.65},.87,.12,Gilt);
    Pen{M,{-21.69,0.,9.65}}.Line(.21,Felt,{{-.44,.47},{-.1,.17},{.24,.02},{.18,-.56}});
    Noise Paint{5908};
    for (int I=0;I<43;++I)
    {
        const double Y=(Paint.Next()-.5)*33.;
        Pen{M,{-19.85,Y,14.014},true}.Line(.035+.05*Paint.Next(),I%3 ? Worn:Steel,
            {{0.,0.},{.51*Paint.Next(),.172-.24*Paint.Next()}});
    }
    // Крышка в раскрытом положении. Вальцовка и картон для ведомости.
    Shell(M,{22.65,0.,33.24},Axis::Face,42.,40.,1.88,1.18,Cobalt,5,.41);
    Plaque(M,{20.9,0.,33.24},40.53,38.37,.24,1.06,Border);
    Plaque(M,{20.68,0.,33.24},38.81,36.41,.23,.89,Cobalt);
    Plaque(M,{20.49,0.,34.29},24.1,25.,.29,.54,Paper);
    Type(M,{20.18,0.,43.34},U"КАССА",2.79,Marking,false);
    Type(M,{20.18,0.,38.26},U"ХАРОВСК 35",1.64,BrickRed,false);
    for (int I=0;I<4;++I)
        Pen{M,{20.16,0.,34.12-3.04*I}}.Line(.089,Marking,{{-9.98,0.},{9.98,0.}});
    Plaque(M,{20.31,0.,46.68},8.34,2.55,.42,.34,Steel);
    for (double S:{-1.,1.})
    {
        Disk(M,{19.91,2.73*S,46.69},.45,.24,Nickel);
        Tube(M,Steel,.85,12,0.,{{20.82,11.41*S,13.61},{20.82,18.22*S,13.61}});
        Tube(M,Brass,.94,12,0.,{{20.82,13.1*S,13.61},{20.82,16.53*S,13.61}});
        for (double Z:{18.,48.})
            Disk(M,{20.49,16.82*S,Z},.61,.27,Steel);
    }
    return M;
}

// Настольная машина. Рабочая клавиша итога шире остальных, над ней
// окно с остатком. Матрица и два разделителя групп остаются на стекле.
inline void Counter(Mesh& M)
{
    Shell(M,{60.,0.,92.},Axis::Top,18.64,42.,2.16,1.72,Rubber,5,.42);
    Shell(M,{60.,0.,92.89},Axis::Top,18.88,42.11,2.95,1.74,Calculator,5,.39);
    Shell(M,{60.,0.,93.36},Axis::Top,18.96,42.13,.16,1.76,Trim,5,.05);
    Shell(M,{71.3,0.,95.72},Axis::Top,17.48,16.27,.71,1.33,Steel,4,.24);
    Shell(M,{71.3,0.,96.32},Axis::Top,16.95,15.58,.18,1.17,Lens,5,.072);
    for (double S:{-1.,1.})
    {
        for (int I=0;I<6;++I)
            Pen{M,{75.74+.39*I,4.33*S,96.52},true}.Line(.124,Ghost,{{-2.92,0.},{2.92,0.}});
        for (double X:{40.46,79.5})
            Crosshead(M,{X,7.96*S,95.84});
    }
    Type(M,{75.,0.,96.517},U"ОСТАТОК",.82,Porcelain);
    Type(M,{68.43,0.,96.517},U"ДОЛЛАРОВ",.72,Porcelain);
    Pen{M,{67.32,0.,96.518},true}.Line(.064,Steel,{{-7.33,0.},{7.33,0.}});
    for (int Row=0;Row<6;++Row) for (int J=-2;J<=2;++J)
    {
        const double X=49.+(Row-2)*3.46,Y=J*3.45;
        if (Row==2 && std::abs(J)==1) continue;
        const bool Result=Row==2 && !J;
        const double Width=Result ? 9.8:2.89;
        const bool Dark=std::abs(J)==2 || Row<2;
        Shell(M,{X,Y,95.77},Axis::Top,Width+.28,3.14,.16,.58,Felt,2);
        Shell(M,{X,Y,95.86},Axis::Top,Width,2.87,.64,.52,
            Result ? BrickRed:Dark ? Panel:Plastic,3,.23);
        // Отпечаток на часто нажатых клавишах.
        const Finish Legend=Dark || Result ? Ivory:Lead;
        if (Result)
        {
            for (double S:{-1.,1.})
                Pen{M,{X+.29*S,Y+3.22,96.512},true}.Line(.17,Ivory,{{-.71,0.},{.71,0.}});
            Type(M,{X,Y-2.89,96.512},U"ИТОГ",.67,Ivory);
        }
        else if (Row==5 && J==1)
            Pen{M,{X,Y,96.512},true}.Line(.172,Legend,{{.37,0.},{-.4,0.},{-.4,.62},{.37,.62},{.37,-.64},{-.34,-.64}});
        else if (!Dark)
            Type(M,{X,Y,96.512},std::u32string_view(U"12345678").substr((Row-3)*3+J+1,1),1.33,Legend);
        else
        {
            const Pen Draw{M,{X,Y,96.512},true};
            if (J==0 || (Row==5 && J==-2))
                Type(M,{X,Y,96.512},!Row ? U"00":Row==1 ? U"0":U"С",1.,Legend);
            else
            {
                Draw.Line(.17,Legend,{{-.65,0.},{.65,0.}});
                if (J>0) Draw.Line(.17,Legend,{{0.,-.65},{0.,.65}});
                if (Row%2)
                    Draw.Line(.14,Legend,{{-.65,-.67},{.65,-.67}});
            }
        }
    }
}

// Полосы индикатора разнесены на доли миллиметра. Пробел после
// разряда миллионов и тысяч заменяет малочитаемую точку.
inline Mesh Display(int Amount,int Plan)
{
    constexpr int Codes[]{0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};
    Mesh M;
    for (int I=6;I>=0;--I)
    {
        const int Code=Codes[Amount%10];
        Amount/=10;
        const double Y=(I-3)*2.04+(I==0 ? -.71:I>3 ? .56:0.);
        const Pen Draw{M,{0.,Y,.024},true};
        for (int K=0;K<7;++K)
        {
            const auto F=(Code&(1<<K)) ? Cold:Ghost;
            if (K%3==0)
            {
                const double X=K==0 ? 1.47:K==3 ? -1.47:0.;
                Draw.Line(.252,F,{{-.524,X},{.524,X}});
            }
            else
            {
                const double U=K<4 ? .67:-.67,Side=K==1 || K==5 ? 1.:-1.;
                Draw.Line(.252,F,{{U,.163*Side},{U,1.312*Side}});
            }
        }
    }
    Type(M,{-6.78,0.,.024},Plan==1 ? U"ЗАПАС":Plan==2 ? U"КЛУБ":U"СБОР",1.34,Cold);
    return M;
}

inline Mesh Estimate()
{
    Mesh M;
    Shell(M,{},Axis::Top,21.,29.7,.49,.69,Border,4,.14);
    Shell(M,{0.,0.,.418},Axis::Top,20.31,28.84,.172,.08,Paper,2);
    Shell(M,{0.,0.,.574},Axis::Top,19.83,28.49,.106,.09,PaperWhite,2);
    Shell(M,{13.04,0.,.65},Axis::Top,9.94,2.91,.33,.46,Steel);
    Tube(M,Nickel,.14,10,.62,{{13.46,-3.67,1.03},{11.17,-3.67,.89},{11.17,3.67,.89},{13.46,3.67,1.03}});
    for (double S:{-1.,1.}) Crosshead(M,{13.62,3.8*S,.979});
    const Pen Draw{M,{0.,0.,.698},true};
    for (double X:{7.,3.75,.5,-4.6})
        Draw.Line(.055,Seam,{{-9.04,X},{9.04,X}});
    Type(M,{9.,0.,.71},U"СМЕТА",1.55,Lead);
    Type(M,{5.36,-5.51,.71},U"КЛУБ",1.17,Lead);
    Type(M,{5.36,3.6,.71},U"600 000",1.39,BrickRed);
    Type(M,{2.08,-5.51,.71},U"СБОР",1.17,Lead);
    Type(M,{2.08,3.6,.71},U"450 000",1.39,BrickRed);
    Type(M,{-1.03,-4.,.71},U"ХАРОВСК",.872,Lead);
    Draw.Line(.066,Violet,{{-8.,-3.12},{-5.32,-2.64},{-6.08,-3.9},{-6.7,-2.3},{-3.03,-3.53},{-.1,-2.54}});
    Wreath(M,{-1.5,6.,.713},2.67,.148,Violet);
    Wreath(M,{-1.5,6.,.713},2.18,.071,Violet);
    Type(M,{-1.5,6.,.713},U"35",1.44,Violet);
    return M;
}

// Литая бирка, заводное кольцо и латунная болванка.
// Верх бирки под пальцем ровный, печать вынесена на свободный край.
inline Mesh ClubKey()
{
    Mesh M;
    Shell(M,{.86,0.,.01},Axis::Top,4.76,7.23,.93,1.49,Worn,5,.21);
    Shell(M,{.86,0.,.24},Axis::Top,4.58,7.04,1.08,1.41,KeyRed,6,.38);
    Type(M,{2.03,0.,1.344},U"БПАН",.83,PaperWhite);
    Type(M,{-1.39,0.,1.344},U"35",1.06,PaperWhite);
    Rim(M,{.29,3.26,.42},1.54,.133,Nickel,28);
    Rim(M,{.29,3.26,.69},1.54,.128,Steel,28);
    Rim(M,{.29,5.42,.294},1.55,.278,Brass,32);
    Shell(M,{2.18,5.42,.025},Axis::Top,3.22,1.44,.56,.67,Brass,4,.17);
    Shell(M,{5.07,5.42,.04},Axis::Top,1.09,5.17,.38,.24,Gilt,3,.14);
    Stroke(M,{5.06,5.13,.427},4.62,.172,.112,Dull);
    for (int I=0;I<6;++I)
    {
        const double W=.57+.114*(I*5%3);
        Shell(M,{3.76+.662*I,5.79+W*.5,.059},Axis::Top,W,.573,.347,.136,Brass,2);
    }
    return M;
}
}

inline Mesh Piece(const Take& V,int Item)
{
    switch (Item)
    {
    case Room:return PosadkaAdvance::Set::Room();
    case Bench:
    {
        Mesh M;
        PosadkaAdvance::Set::Detail::Surface(M);
        Detail::Counter(M);
        return M;
    }
    case Cashbox:return Detail::Box();
    case Ledger:return Detail::Estimate();
    case Key:return Detail::ClubKey();
    case Save:case Club:case Share:return Detail::Display(V.Amount(Item-Save+1),Item-Save+1);
    default:return {};
    }
}
}
