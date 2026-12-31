// №57 «Ровно восемь». Сантиметры UE, оба героя смотрят вдоль +X.
// Наклон и центры аппаратов общие с захватом кисти и монтажом сцены.
#pragma once
#include "PosadkaEightRun.h"
#include "PosadkaBraceSet.h"

namespace PosadkaEight::Set
{
using PosadkaStory::Handset::Mesh;
inline constexpr PosadkaFirst::Point Tsarev{-137.,-28.,0.},Utug{75.,20.,0.};
inline constexpr double Pitch=-20.;
inline constexpr PosadkaFirst::Point Phone(bool Friend)
{
    return Friend ? PosadkaFirst::Point{Utug.X+43.,Utug.Y,135.}:
        PosadkaFirst::Point{Tsarev.X+43.,Tsarev.Y-12.,134.};
}
inline constexpr int Count=20;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaCourtesy::Set::Detail::Letter;
constexpr Finish Stone{0x736457,.47f,.015f},Bronze{0x87612e,.34f,.61f},
    Enamel{0x063532,.33f,.26f},Seal{0x06110e,.57f,.01f},GrainDark{0x270f0a,.51f,.02f},
    Case{0x081019,.49f,.11f},Slot{0x101b22,.55f,.04f},Cap{0x273337,.43f,.018f},
    Touch{0x584132,.45f,.036f},Rest{0x132930,.29f,.016f},Ghost{0x59807f,.27f,.025f},
    Sky{0xcaefff,.24f,.021f},Mint{0x3af3ab,.22f,.025f},Gold{0xff990b,.23f,.02f},
    Red{0xf9150b,.24f,.017f},Flash{0xffefb5,.23f,.011f};
constexpr double KeyPitch=3.23,ScreenPitch=1.37;

inline void Add(Mesh& M,Mesh Part,Point P)
{
    const auto Start=Mesh::Index(M.Vertices.size());
    for (auto& V:Part.Vertices)
    {
        V.Position[0]+=float(P.X);V.Position[1]+=float(P.Y);V.Position[2]+=float(P.Z);
    }
    M.Vertices.insert(M.Vertices.end(),Part.Vertices.begin(),Part.Vertices.end());
    for (auto J:Part.Indices) M.Indices.push_back(Start+J);
}

// В новом эпизоде друзья уже по разные стороны. Поднятая вручную
// в №56 штора вновь осела. Собираем статичную преграду в одну секцию.
inline Mesh Screen()
{
    PosadkaBrace::Take Resting;
    Resting.Now=PosadkaBrace::Phase::Result;
    Resting.Pick=2;
    Mesh M;
    M.Vertices.reserve(42000);
    M.Indices.reserve(200000);
    for (int I=2;I<PosadkaBrace::Set::Count;++I)
    {
        if (!PosadkaBrace::Set::Visible(Resting,I)) continue;
        const auto P=PosadkaBrace::Set::Place(Resting,I);
        Add(M,PosadkaBrace::Set::Piece(I),{P.X,P.Y,P.Z});
    }
    return M;
}

inline void Tilt(Mesh& M)
{
    const double C=std::cos(Pitch*Pi/180.),S=std::sin(Pitch*Pi/180.);
    for (auto& V:M.Vertices)
        for (auto* P:{V.Position,V.Normal})
        {
            const double X=P[0],Z=P[2];
            P[0]=float(C*X-S*Z);P[2]=float(S*X+C*Z);
        }
}

inline Mesh Call(bool Friend)
{
    auto M=PosadkaStory::Handset::Build();
    // Экран голосового вызова с общей восьмидольной линейкой.
    // Прогресс и вспышки над ней созданы отдельно, обе стороны видят один счёт.
    Type(M,{-.422,0.,1.84},Friend ? U"ЦАРЁВ":U"УТЮГ",.98,Sky,false);
    for (double D:{-1.,1.})
        for (int I=0;I<10;++I)
        {
            const double H=.13+.68*std::abs(std::sin(.68*I+.75)*std::cos(1.14*I));
            Shell(M,{-.411,D*(2.96+I*.262),1.84},Axis::Face,.106,H,.009,.051,I%4 ? Ghost:Mint,2);
        }
    for (int I=0;I<8;++I)
    {
        const double Y=(I-3.5)*ScreenPitch;
        Shell(M,{-.411,Y,-.05},Axis::Face,1.13,1.21,.008,.184,Rest,3);
        Shell(M,{-.418,Y,-.05},Axis::Face,.82,.134,.006,.061,Ghost,3);
        const char32_t Digit[]={char32_t(U'1'+I),0};
        Type(M,{-.423,Y,-1.25},Digit,.56,I%4 ? Sky:Gold,false);
    }
    // Значок громкой связи, уровень сигнала и круглая кнопка отбоя.
    const Pen InkLine{M,{-.427,-3.88,-2.34},false};
    InkLine.Line(.085,Sky,{{-.49,.1},{-.33,.1},{-.15,.26},{-.15,-.26},{-.33,-.1},{-.49,-.1},{-.49,.14}});
    InkLine.Line(.078,Sky,{{.04,.21},{.165,.11},{.18,-.08},{.05,-.21}});
    InkLine.Line(.078,Sky,{{.24,.34},{.40,.17},{.43,-.11},{.30,-.32}});
    for (int I=0;I<4;++I)
    {
        const double H=.2+I*.127;
        Shell(M,{-.412,3.47+I*.21,-2.59+.5*H},Axis::Face,.131,H,.012,.043,Mint,2);
    }
    Shell(M,{-.411,0.,-2.34},Axis::Face,1.87,.87,.012,.435,Red,5);
    Pen{M,{-.433,0.,-2.31},false}.Line(.145,Sky,{{-.48,-.123},{-.428,.051},{-.263,.130},
        {0.,.16},{.263,.13},{.428,.051},{.48,-.123}});
    Tilt(M);
    return M;
}

inline void Sampler(Mesh& M)
{
    // Карманный сэмплер Царёва на дальней кромке стойки.
    Shell(M,{66.5,20.,102.},Axis::Top,32.,7.,.76,.61,Case,4,.21);
    Shell(M,{66.5,20.,102.7},Axis::Top,31.84,6.82,.17,.53,Trim,4);
    Shell(M,{66.5,20.,102.85},Axis::Top,31.64,6.61,.09,.42,Slot,3);
    for (int I=0;I<8;++I)
    {
        const double Y=20.+(I-3.5)*KeyPitch;
        Shell(M,{66.3,Y,102.926},Axis::Top,2.965,3.92,.075,.35,Ebony);
        Shell(M,{66.3,Y,102.97},Axis::Top,2.73,3.66,.135,.29,I%4 ? Cap:Touch,4);
        Shell(M,{67.37,Y,103.09},Axis::Top,1.82,.35,.034,.14,Rest);
        for (double S:{-1.,1.})
            Stroke(M,{65.31,Y+S*.83,103.108},.055,.59,.014,Nickel);
        const char32_t Digit[]={char32_t(U'1'+I),0};
        Type(M,{66.24,Y,103.121},Digit,.67,Sky);
    }
    for (double D:{-1.,1.})
    {
        for (int I=-4;I<=4;++I)
            Shell(M,{66.55+.443*I,20.+14.31*D,102.929},Axis::Top,1.43,.221,.04,.11,Felt,2);
        for (double S:{-1.,1.})
        {
            const double X=66.51+2.63*S,Y=20.+14.78*D;
            Shell(M,{X,Y,102.919},Axis::Top,.63,.63,.082,.315,Steel,4);
            for (double A:{0.,90.})
            {
                const auto K=M.Vertices.size();
                Stroke(M,{},.071,.39,.012,Case);
                Yaw(M,K,{X,Y,103.004},A+S*D*34.);
            }
        }
    }
    Type(M,{69.03,20.,102.957},U"БПАН 35",.536,Nickel);
    for (int J=0;J<3;++J)
        for (double D:{-1.,1.})
            Shell(M,{69.03,20.+D*(4.+J*.66),102.929},Axis::Top,.37,.37,.069,.185,J ? Rest:Mint);
}

inline Mesh Counter()
{
    Mesh M;
    // Напольная стойка для бланков отделана камнем, латунью и шпоном.
    Shell(M,{52.,24.,.071},Axis::Top,39.62,35.11,3.4,1.51,Stone,4,.53);
    Shell(M,{52.,24.,3.24},Axis::Top,35.81,32.57,2.9,1.41,Bronze);
    Shell(M,{52.,24.,5.48},Axis::Top,34.2,31.4,90.83,1.36,Enamel,4,.54);
    Shell(M,{52.,24.,95.89},Axis::Top,37.12,34.68,1.91,1.4,Bronze);
    Shell(M,{52.,24.,97.62},Axis::Top,42.,38.,3.17,1.45,GrainDark,4,.56);
    Shell(M,{52.,24.,100.66},Axis::Top,41.91,37.92,.52,1.45,Bronze);
    // Под пальцами тёмное стекло. Все гравировки вынесены к краям стойки.
    Shell(M,{52.,24.,101.14},Axis::Top,41.88,37.85,.86,1.43,PosadkaCourtesy::Set::Detail::Obsidian,4,.24);
    Type(M,{52.,35.,102.019},U"РУБЕЖ",2.78,Bronze);
    Type(M,{49.,35.,102.017},U"ХАРОВСК",1.08,Nickel);
    for (int I=0;I<10;++I)
    {
        const double X=35.17+I*.39;
        const double V=.102*std::sin(I*7.38),T=I%2 ? .037:.074;
        const Pen Mark{M,{X,0.,102.011},true};
        Mark.Line(T,Cap,{{5.1,.05},{8.3,V},{13.4,V*.86},{19.,-.04},{37.4,.06},{43.,V*.511}});
    }
    for (double D:{-1.,1.})
    {
        const auto Face=D>0. ? Axis::Back:Axis::Face;
        const double X=52.+D*15.67;
        for (int I=-7;I<=7;++I)
            Shell(M,{X,I*1.91+24.,35.71},Face,1.29,51.41,.47,.61,Seal);
        Shell(M,{X,24.,78.},Face,29.,25.,.74,1.42,Bronze);
        Shell(M,{X+D*.71,24.,78.},Face,28.13,24.01,.37,1.16,Seal);
        auto Base=M.Vertices.size();
        Letter(M,{},U"РУБЕЖ",3.87,Light);
        Letter(M,{0.,0.,-5.49},U"ХАРОВСК 35",1.78,Porcelain);
        Yaw(M,Base,{X+D*1.107,24.,80.64},D>0. ? 0.:180.);
        for (double S:{-1.,1.})
        {
            const double Y=24.+S*12.84;
            for (double Z:{67.2,88.8}) Shell(M,{X+D*1.06,Y,Z},Face,.83,.83,.21,.415,Steel);
        }
    }
    // Двойная латунная окантовка на стекле.
    for (double D:{-1.,1.})
    {
        Stroke(M,{52.,24.+D*19.57,102.011},34.44,.195,.022,Bronze);
        Stroke(M,{52.,24.+D*19.19,102.011},34.44,.091,.022,Bronze);
    }
    Sampler(M);
    Yaw(M,0,{Tsarev.X,Tsarev.Y,Tsarev.Z},0.);
    return M;
}

// Форма дублирует цвет. Одни и те же контуры
// выводятся на экране вызова и в окне каждой площадки прибора.
inline void Mark(const Pen& Sign,int Mode,double R)
{
    if (Mode==3)
    {
        Sign.Line(.10*R,Case,{{-.22*R,-.22*R},{.22*R,.22*R}});
        Sign.Line(.10*R,Case,{{-.22*R,.22*R},{.22*R,-.22*R}});
    }
    else if (Mode==1)
        Sign.Line(.106*R,Case,{{-.20*R,-.25*R},{.23*R,0.},{-.20*R,.25*R},{-.20*R,-.27*R}});
    else Sign.Line(.11*R,Case,{{-.246*R,-.033*R},{-.089*R,-.188*R},{.255*R,.192*R}});
}

// Световой слой обоих дисплеев лежит чуть выше стекла. Отдельные
// накладки для вспышки и фиксированного следа не требуют замены материала.
inline Mesh Signal(double I,int Mode,bool OnDesk)
{
    const Finish F=Mode==0 ? Mint:Mode==1 ? Gold:Mode==2 ? Flash:Red;
    const double Lift=Mode ? .018:0.;
    Mesh M;
    if (!OnDesk)
    {
        Mesh One;
        Shell(One,{-.427-Lift,ScreenPitch*I,-.05},Axis::Face,1.023,1.107,.015,.173,F,4);
        Mark({One,{-.444-Lift,ScreenPitch*I,-.05},false},Mode,1.);
        Tilt(One);
        for (bool Friend:{false,true})
        {
            const auto P=Phone(Friend);
            Add(M,One,{P.X,P.Y,P.Z});
        }
    }
    if (OnDesk || Mode==0)
    {
        const double Y=Tsarev.Y+20.+KeyPitch*I;
        const double Z=Mode ? 103.167:103.133;
        Shell(M,{Tsarev.X+66.04,Y,Z},Axis::Top,2.18,1.98,.017,.19,F);
        Mark({M,{Tsarev.X+66.04,Y,Z+.027},true},Mode,2.83);
        Shell(M,{Tsarev.X+67.37,Y,103.126+Lift},Axis::Top,1.82,.351,.017,.14,F);
        for (double S:{-1.,1.})
            Shell(M,{Tsarev.X+66.27,Y+S*1.17,103.106+Lift},Axis::Top,.128,2.91,.016,.061,F);
    }
    return M;
}
}

inline Mesh Piece(int I)
{
    if (I<0 || I>=Count) return {};
    if (I<2) return PosadkaCourtesy::Set::Piece(I);
    if (I==2) return Detail::Screen();
    if (I==3) return Detail::Counter();
    if (I<6) return Detail::Call(I==5);
    if (I<14) return Detail::Signal(I-9.5,0,false);
    return Detail::Signal(0,1+(I-14)/2,I%2!=0);
}

// Золотая стрелка зовёт к удару. В ручном режиме она остаётся до нажатия.
// Вспышка успеха повторяет момент касания, красный крест отмечает срыв.
inline int Cue(const Take& V)
{
    if (V.Last>=0 && V.Last<8)
    {
        if (!V.Good && (V.Broken || V.Since<.56)) return 3;
        if (V.Good && V.Since<.23) return 2;
    }
    return V.Focus() ? 1:0;
}
inline bool Visible(const Take& V,int I)
{
    if (I<0 || I>=Count) return false;
    if (I<6) return true;
    if (I<14) return I-6<V.Total();
    return Cue(V)==1+(I-14)/2;
}
inline PosadkaFirst::Point Place(const Take& V,int I)
{
    if (I==4 || I==5) return Phone(I==5);
    if (I<14 || I>=Count) return {};
    const double Slot=std::clamp(I<16 ? V.Total():V.Last,0,7)-3.5;
    return {0.,Slot*(I%2 ? Detail::KeyPitch:Detail::ScreenPitch),0.};
}
}
