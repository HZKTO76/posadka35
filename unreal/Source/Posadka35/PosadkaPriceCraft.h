// №84. Селектор порта и телефон с диктофоном на прежней деревянной
// стойке. Все размеры даны в сантиметрах UE, текст векторный.
#pragma once
#include "PosadkaWharfScene.h"
#include "PosadkaPriceProps.h"

namespace PosadkaPrice::Desk
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Mesh;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;
constexpr Finish Moss{0x183b35,.38f,.18f},Edge{0x346154,.31f,.23f},Belt{0x070c0e,.56f,.016f},
    BronzeRim{0xb5843d,.29f,.72f},Tan{0xdcc496,.41f,.008f},Dry{0x9d7341,.47f,.073f},
    LightRed{0xff1404,.105f,.01f},LightGreen{0x24ff79,.121f,.02f},
    SleepRed{0x470202,.23f,.01f},SleepGreen{0x02321c,.24f,.01f},White{0xf1ecd1,.33f,.005f};

// После ухода Бати в проёме остаётся пустое матовое стекло.
// Кромка убрана под деревянный фальц, тень на отдельной сетке №83.
inline void Frost(Mesh& M)
{
    PosadkaDuet::Set::Detail::Drapery(M,112,92,[](double U,double V)
    {
        const double Y=98.*U-49.,Z=111.+88.*V;
        const double S=(Y+56.)/112.,T=(Z-105.)/100.;
        return Point{200.5+.018*std::sin(267.*S+5.*T)+.014*std::cos(164.*T),Y,Z};
    },[](double U,double V)
    {
        const double Y=98.*U-49.,Z=111.+88.*V;
        const double Fall=1.-.37*std::hypot(Y/60.,(Z-174.)/60.);
        const double Flaw=.053*std::sin(171.*(Y+56.)/112.+Z*.81)+.04*std::cos(Z*.73-Y*2.);
        return Shade(PosadkaWharf::Decor::Ivory,Fall+Flaw);
    });
}

inline Mesh Key()
{
    Mesh M;
    M.Part({KeyTop.X,KeyTop.Y,KeyTop.Z},Axis::Top,2.96,2.96,8,{
        {-1.02,.46,-76.,Dry},{-.96,.58,-22.,Dry},{-.85,.61,0.,Dry},
        {-.43,.61,0.,Tan},{-.25,.57,13.,Tan},{-.09,.48,42.,Tan},{-.02,.35,71.,Tan},{0.,.24,90.,Tan}});
    return M;
}
inline void Lens(Mesh& M,bool Live,bool Active)
{
    const double Y=Live ? 61.:54.;
    const auto L=Live ? (Active ? LightGreen:SleepGreen):(Active ? LightRed:SleepRed);
    const double X=53.;
    if (!Active)
        M.Part({X,Y,99.02},Axis::Top,0.,0.,12,{{0.,.96,-58.,Belt},{.09,.97,0.,Belt},
            {.21,.93,6.,Nickel},{.29,.85,49.,Nickel},{.31,.76,83.,Trim}});
    const double D=Active ? .028:0.;
    M.Part({X,Y,99.28+D},Axis::Top,0.,0.,12,{{0.,.68+D,-7.,L},{.56,.68+D,0.,L},
        {.79,.64+D,21.,L},{.99,.48+D,41.,L},{1.09,.28+D,72.,L},{1.13,.08+D,86.,L}});
}
inline Mesh Indicator(bool Live)
{
    Mesh M;
    Lens(M,Live,true);
    return M;
}
inline void Fastener(Mesh& M,double X,double Y,double Z,double R)
{
    M.Part({X,Y,Z},Axis::Top,0.,0.,7,{{0.,R,-79.,Belt},{.037,R,0.,Belt},
        {.068,.92*R,34.,Trim},{.102,.84*R,22.,Nickel},{.118,.73*R,75.,Steel}});
    const double H=.58*R;
    Pen Slot{M,{X,Y,Z+.122},true};
    Slot.Line(.23*R,Belt,{{-H,-.27*H},{H,.27*H}});
    Slot.Line(.23*R,Belt,{{-.27*H,H},{.27*H,-H}});
}

inline void Receiver(Mesh& M)
{
    // Отдельный фланец, войлок и сквозные щели над динамиком.
    constexpr double X=47.,Y=47.89;
    M.Part({X,Y,99.04},Axis::Top,0.,0.,17,{
        {0.,4.84,-81.,Belt},{.17,4.84,0.,Belt},{.31,4.69,46.,Nickel},
        {.33,4.46,86.,Trim},{.38,4.39,37.,Nickel},{.39,4.25,90.,Nickel},
        {.32,4.21,145.,Trim},{.21,4.13,176.,Trim},{.21,4.02,96.,Felt}});
    for (int I=-18;I<=18;++I)
    {
        const double D=.214*I,A=std::sqrt(4.02*4.02-D*D);
        Stroke(M,{X+D,Y,99.263},.069,2.*A,.02,Panel);
        Stroke(M,{X,Y+D,99.289},2.*A,.067,.021,Panel);
    }
    for (int I=-6;I<=6;++I)
    {
        const double D=.639*I,A=std::sqrt(4.18*4.18-D*D);
        Shell(M,{X+D,Y,99.306},Axis::Top,A*2.,.31,.161,.15,Trim,4,.056);
    }
    // Рифлёный регулятор громкости. Концы шкалы разведены на 80°.
    constexpr double A=59.1,B=46.05;
    for (int I=-10;I<=10;++I)
    {
        const double T=14.*I*Pi/180.,R=I%5 ? 2.36:2.68;
        Pen{M,{A,B,99.083},true}.Line(I%5 ? .074:.123,Tan,
            {{1.99*std::sin(T),1.99*std::cos(T)},{R*std::sin(T),R*std::cos(T)}});
    }
    M.Part({A,B,99.03},Axis::Top,0.,0.,14,{
        {0.,1.86,-84.,Belt},{.17,1.86,0.,Belt},{.28,1.76,52.,Steel},{.31,1.69,79.,Trim},
        {.37,1.51,65.,Belt},{1.73,1.43,0.,Belt},{1.86,1.28,44.,Lip},{1.91,1.21,83.,Belt}});
    for (int I=0;I<32;++I)
    {
        const double T=Pi*I/16.,C=std::cos(T),S=std::sin(T);
        Tube(M,Belt,.089,6,0.,{{A+1.48*C,B+1.48*S,99.39},{A+1.41*C,B+1.41*S,100.73}});
    }
    Pen{M,{A,B,100.966},true}.Line(.182,Tan,{{.09,.19},{.57,1.01}});
    Type(M,{55.54,B,99.088},U"ЗВУК",.97,Tan);
}

inline void Cable(Mesh& M)
{
    // Ступенчатая манжета сзади и провод, свисающий за краем столешницы.
    Tube(M,Trim,.91,16,0.,{{65.82,48.,97.1},{66.51,48.,97.1}});
    Tube(M,Belt,.56,14,0.,{{66.51,48.,97.1},{69.4,48.,97.1}});
    for (int I=0;I<5;++I)
        Tube(M,Rubber,.85-.06*I,14,0.,{{66.53+.56*I,48.,97.1},{66.89+.56*I,48.,97.1}});
    Tube(M,Belt,.34,11,3.,{{69.3,48.,97.1},{76.,48.,97.1},{82.,45.,95.52},
        {90.,43.,95.51},{95.63,43.,95.51},{95.63,43.,91.7},{94.,44.,78.},{89.,48.,71.},{87.,48.,68.}});
}

inline Mesh Intercom()
{
    Mesh M;
    // Стальная подошва, четыре резиновых подпятника и лакированная крышка.
    for (double X:{38.1,63.9}) for (double Y:{44.19,64.36})
        Shell(M,{X,Y,95.},Axis::Top,2.38,2.38,.41,1.19,Belt,7,.082);
    Shell(M,{51.,54.3,95.41},Axis::Top,24.26,29.59,.96,1.36,Trim,7,.26);
    Shell(M,{51.,54.3,96.37},Axis::Top,24.11,29.44,.22,1.34,Belt,7,.074);
    M.Part({51.,54.3,96.59},Axis::Top,10.81,13.51,9,{
        {0.,1.29,-78.,Moss},{.136,1.49,-35.,Edge},{.31,1.49,0.,Moss},
        {1.85,1.42,4.,Moss},{2.08,1.38,16.,Moss},{2.29,1.21,48.,Edge},
        {2.43,.96,75.,Moss},{2.47,.82,90.,Moss}});
    for (double X:{37.56,64.44}) for (double Y:{43.49,65.11})
        Fastener(M,X,Y,99.062,.387);
    for (int I=0;I<9;++I)
        Plaque(M,{36.16,49.+I*1.41,97.71},.41,1.17,.122,.198,Belt,4);
    // Контрастный паз вокруг клавиши, подвижный колпачок утоплен в гофру.
    Shell(M,{44.,61.,99.05},Axis::Top,8.62,8.62,.112,.98,Dull,7,.041);
    Shell(M,{44.,61.,99.15},Axis::Top,8.25,8.25,.095,.94,Belt,6,.034);
    for (int I=0;I<5;++I)
        Stroke(M,{38.43,58.+1.5*I,99.112},.152,1.27,.095,Belt);
    Type(M,{49.35,61.,99.087},U"СВЯЗЬ",1.18,Tan);
    Type(M,{49.33,54.46,99.087},U"35",1.51,Dry);
    Shell(M,{58.5,57.,99.054},Axis::Top,15.3,5.,1.05,.64,BronzeRim,6,.19);
    Shell(M,{58.5,57.,100.094},Axis::Top,14.9,4.61,.302,.49,Belt,6,.13);
    Type(M,{58.5,57.,100.441},U"ПРИЧАЛ",2.11,White);
    for (double Y:{50.22,63.78}) Fastener(M,58.5,Y,100.394,.29);
    for (bool Live:{false,true})
    {
        Lens(M,Live,false);
        Type(M,{54.88,Live ? 61.:54.,99.097},Live ? U"ЛИНИЯ":U"ВЫЗОВ",.9,Tan);
    }
    Type(M,{63.27,55.1,99.09},U"КУБЕНА  03",1.18,Dry);
    // Эмаль стёрта у переднего канта и вокруг самых ходовых винтов.
    Noise Fleck{8401};
    for (int I=0;I<64;++I)
    {
        const double Y=44.+20.*Fleck.Next(),X=36.92+.227*Fleck.Next();
        Pen{M,{X,Y,99.072+.0007*(I%13)},true}.Line(.026+.031*Fleck.Next(),I%4 ? Trim:Dry,
            {{-.16,.014},{.09,.048},{.34+.23*Fleck.Next(),.014}});
    }
    Receiver(M);
    Cable(M);
    return M;
}
inline void SignalTrace(Mesh& M,bool Active)
{
    const double Z=Phone.Z+(Active ? .896:.867);
    const double X=Phone.X,Y=Phone.Y;
    // Выключенный микрофон сохраняет только разметку шкалы.
    for (int I=-11;I<=11;++I)
    {
        const double H=.28+.72*(.5+.5*std::sin(1.71*I))+.9*std::abs(std::sin(.49*I));
        const auto F=Active ? (std::abs(I)<8 ? LightGreen:White):Trim;
        Stroke(M,{X+.44,Y+.226*I,Z},Active ? H:.17,.092,.018,F);
    }
    if (Active)
    {
        Shell(M,{X-4.57,Y,Z-.008},Axis::Top,1.39,1.39,.036,.695,LightRed,12,.013);
        Shell(M,{X-4.57,Y,Z+.031},Axis::Top,.52,.52,.026,.082,White,5,.008);
        Shell(M,{X+5.32,Y-2.27,Z-.009},Axis::Top,.44,.44,.025,.22,LightRed,8);
    }
    else
    {
        Shell(M,{X-4.57,Y,Z-.011},Axis::Top,1.72,1.72,.021,.86,White,12);
        Shell(M,{X-4.57,Y,Z+.01},Axis::Top,1.55,1.55,.012,.775,Belt,12);
        Shell(M,{X-4.57,Y,Z+.022},Axis::Top,1.32,1.32,.014,.66,SleepRed,12);
        Shell(M,{X+5.32,Y-2.27,Z-.009},Axis::Top,.44,.44,.025,.22,SleepRed,8);
    }
}

inline Mesh Dictaphone()
{
    Mesh M=PosadkaStory::Handset::Build();
    for (auto& V:M.Vertices)
    {
        for (auto* P:{V.Position,V.Normal})
        {
            const float X=P[0];
            P[0]=-P[1];P[1]=P[2];P[2]=-X;
        }
        V.Position[0]+=float(Phone.X);
        V.Position[1]+=float(Phone.Y);
        V.Position[2]+=float(Phone.Z+.43);
    }
    const double X=Phone.X,Y=Phone.Y,Z=Phone.Z;
    // Камеры вниз. Две полосы нескользящей резины под корпусом
    // оставляют место для объектива на короткой стороне у стекла.
    for (double DX:{-5.71,3.65})
        Shell(M,{X+DX,Y,Z},Axis::Top,6.13,1.9,.145,.68,Belt,6,.052);
    const double ScreenZ=Z+.852;
    Shell(M,{X,Y,ScreenZ-.009},Axis::Top,6.22,12.81,.014,.82,Finish{0x071523,.14f,.002f},8,.005);
    Type(M,{X+3.48,Y,ScreenZ+.023},U"ЗАПИСЬ",.77,White);
    Type(M,{X-1.93,Y,ScreenZ+.024},U"ДИКТОФОН",.59,White);
    for (double H:{2.24,-.88})
        Pen{M,{X+H,Y,ScreenZ+.021},true}.Line(.041,Steel,{{-2.73,0.},{2.73,0.}});
    Pen{M,{X-6.01,Y,ScreenZ+.022},true}.Line(.081,Nickel,{{-1.03,0.},{1.03,0.}});
    for (int I=0;I<4;++I)
        Stroke(M,{X+5.12+.042*I,Y+.74+.19*I,ScreenZ+.021},.17+.084*I,.107,.014,White);
    Stroke(M,{X+5.26,Y+2.12,ScreenZ+.023},.41,.79,.021,White);
    Stroke(M,{X+5.26,Y+2.58,ScreenZ+.02},.171,.072,.015,White);
    SignalTrace(M,false);
    return M;
}
inline Mesh Recording()
{
    Mesh M;
    SignalTrace(M,true);
    return M;
}
}
