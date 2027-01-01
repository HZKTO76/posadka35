// «Сторона Б». Настольная дека в гараже БПАН. См UE, лицевая панель к −X.
// Корпус и включённая лампа в координатах комнаты. Начало каждой подвижной
// шпульки на оси в плоскости её тыльной стороны.
#pragma once
#include "PosadkaContractSet.h"

namespace PosadkaTape
{
using PosadkaStory::Handset::Mesh;
inline constexpr double ReelX=-9.35,ReelY=2.125,ReelZ=99.45;

namespace DeckParts
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Finish;
using PosadkaStory::Handset::Axis;
using PosadkaContract::Set::Detail::Type;
using PosadkaStarlet::Room::Craft::Pen;
using PosadkaStarlet::Room::Craft::Plaque;
constexpr Finish Chassis{0x151a1c,.56f,.34f},Slate{0x263438,.44f,.32f},
    Knurl{0x25292b,.32f,.51f},Alloy{0xa99f88,.33f,.74f},Cap{0x64625b,.27f,.64f},
    Print{0xd4cfb9,.66f,.01f},Sun{0xf9b23f,.43f,.03f},Power{0x91f49c,.26f,.014f},
    Brown{0x35180e,.42f,.01f},Splice{0x4a2a18,.4f,.012f},Cream{0xe3d0a1,.73f,.01f},
    Ink{0x07111c,.71f,.01f},Stripe{0xb3290d,.58f,.02f},Spool{0xf0e4c6,.42f,.009f},
    ScalePaper{0xe5c17f,.68f,.009f},Ruby{0x470703,.21f,.01f},
    RedLight{0xff2105,.18f,.01f},Filament{0xffae61,.22f,.002f};
constexpr Point Lens{-8.58,10.8,95.5};

inline void Screw(Mesh& M,Point P,double R,Axis A=Axis::Face)
{
    M.Part(P,A,0.,0.,4,{{0.,R,-90.,Ebony},{.034,R,3.,Ebony},
        {.046,.79*R,83.,Ebony},{.071,.72*R,51.,Steel},{.085,.62*R,89.,Cap}});
    const bool Flat=A==Axis::Top;
    const Pen Tip{M,Plus(P,Flat ? Point{0.,0.,.093}:Point{-.093,0.,0.}),Flat};
    const double T=P.Y+P.Z,U=.51*R*std::cos(T),V=.51*R*std::sin(T);
    Tip.Line(.23*R,Felt,{{-U,-V},{U,V}});
    Tip.Line(.23*R,Felt,{{V,-U},{-V,U}});
}

inline void Casework(Mesh& M)
{
    for (double Y:{-17.2,17.2}) for (double X:{-5.2,13.2})
        M.Part({X,Y,90.},Axis::Top,0.,0.,7,{{0.,1.41,-90.,Rubber},
            {.11,1.58,-29.,Rubber},{.48,1.6,0.,Rubber},{.63,1.74,-36.,Trim},
            {.96,1.74,0.,Trim},{1.09,1.67,65.,Ebony}});
    Shell(M,{16.,0.,97.43},Axis::Face,41.8,12.96,22.95,.49,Chassis,5,.21);
    Shell(M,{-6.9,0.,97.43},Axis::Face,41.68,12.88,.38,.41,Ebony,4);
    Shell(M,{-7.21,0.,97.45},Axis::Face,42.,13.1,1.19,.36,Slate,5,.14);
    for (double Z:{91.37,103.55})
    {
        Stroke(M,{-8.401,0.,Z},.035,41.2,.086,Steel);
        for (double Y:{-20.26,20.26}) Screw(M,{-8.39,Y,Z+(Z>100. ? -.44:.44)},.274);
    }
    // Две гребёнки штампованных прорезей, завальцовка заднего края крышки.
    for (double S:{-1.,1.})
    {
        for (int I=0;I<14;++I)
        {
            const double X=2.9+.69*I;
            Plaque(M,{X,9.1*S,103.89},13.6,.32,.04,.14,Felt,2,Axis::Top);
            Stroke(M,{X+.184,9.1*S,103.916},.047,13.3,.024,Trim);
        }
        for (double X:{-5.4,13.9}) Screw(M,{X,19.3*S,103.9},.33,Axis::Top);
        for (int I=0;I<10;++I)
            Stroke(M,{9.22,S*20.9,94.68+.55*I},7.61,.028,.26,Ebony);
    }
    Stroke(M,{15.22,0.,103.91},.094,40.42,.062,Lip);
    // Потёртости вдоль алюминиевого канта и у гнезда наушников.
    PosadkaStarlet::Room::Craft::Noise Wear{35};
    for (int I=0;I<39;++I)
    {
        const double Y=I<24 ? 39.*Wear.Next()-19.5:-13.54+1.54*Wear.Next();
        const double Z=I<24 ? 91.33+.101*Wear.Next():92.67+1.51*Wear.Next();
        const Pen Nick{M,{-8.431,Y,Z}};
        const double DY=.07+.33*Wear.Next(),DZ=I<24 ? .02:.47*Wear.Next();
        Nick.Line(.013+.035*Wear.Next(),I%3 ? Trim:Cap,{{0.,0.},{DY,DZ}});
    }
}

inline void LeftPanel(Mesh& M)
{
    // Шильдик, механический счётчик с отдельной кнопкой возврата.
    Type(M,{-8.413,-15.77,101.53},U"БПАН",1.55,Print,false);
    Pen{M,{-8.414,-10.53,101.55}}.Text(U"35",1.54,Sun,.14,.16);
    Pen{M,{-8.419,-14.,100.26}}.Line(.082,Sun,{{-4.88,0.},{4.87,0.}});
    Type(M,{-8.414,-16.8,99.53},U"СТЕРЕО",.45,Print,false);
    Type(M,{-8.414,-17.29,97.83},U"СЧЁТЧИК",.449,Print,false);
    Plaque(M,{-8.38,-12.55,97.83},4.89,2.53,.19,.22,Trim);
    Plaque(M,{-8.54,-12.55,97.83},4.55,2.21,.093,.16,Felt);
    for (int I=0;I<3;++I)
    {
        const double Y=-13.82+1.27*I;
        Plaque(M,{-8.61,Y,97.83},1.14,1.79,.087,.09,Bakelite);
        Pen{M,{-8.712,Y,97.83}}.Text(std::u32string_view(U"035").substr(I,1),1.05,Print);
    }
    Disk(M,{-8.39,-8.84,97.8},.69,.21,Ebony);
    Disk(M,{-8.58,-8.84,97.8},.52,.48,Cap);
    // Клавиша сети и гнездо наушников с утопленной втулкой.
    Type(M,{-8.417,-17.21,95.72},U"СЕТЬ",.45,Print,false);
    Plaque(M,{-8.38,-17.21,93.78},3.38,2.41,.19,.21,Ebony);
    Shell(M,{-8.51,-17.21,93.78},Axis::Face,2.95,1.92,.61,.17,Knurl);
    Plaque(M,{-9.10,-17.21,94.19},1.34,.19,.047,.074,Power);
    Type(M,{-8.414,-10.91,95.72},U"ТЕЛЕФОНЫ",.45,Print,false);
    M.Part({-8.38,-10.91,93.72},Axis::Face,0.,0.,7,{{0.,1.33,-90.,Ebony},
        {.18,1.31,14.,Ebony},{.22,1.13,80.,Bakelite},{.26,.87,91.,Bakelite},
        {.4,.81,18.,Nickel},{.45,.74,68.,Alloy},{.45,.41,90.,Alloy},
        {.38,.33,145.,Steel},{.09,.31,174.,Felt},{.08,.22,92.,Felt}});
}

inline void CassetteBay(Mesh& M)
{
    Shell(M,{-8.37,0.,99.42},Axis::Face,14.42,7.98,.36,.32,Ebony,5);
    Shell(M,{-8.67,0.,99.42},Axis::Face,14.04,7.71,.36,.29,Knurl,5);
    Plaque(M,{-9.,0.,99.42},13.32,7.26,.117,.3,Glass);
    for (double S:{-1.,1.})
    {
        Shell(M,{-9.08,6.01*S,99.42},Axis::Face,.51,5.94,.65,.21,Chassis);
        Shell(M,{-9.11,5.72*S,96.33},Axis::Face,1.15,.56,.57,.12,Cap);
        for (int I=0;I<9;++I)
            Stroke(M,{-9.735,6.01*S,98.32+.26*I},.045,.28,.071,Trim);
    }
    // Лицевая половина компакт-кассеты. Под бумажной этикеткой видны
    // коричневые витки на сердечниках и направляющие у нижней кромки.
    Shell(M,{-9.08,0.,99.37},Axis::Face,10.04,6.38,.142,.24,Chassis,4);
    Shell(M,{-9.2,0.,99.68},Axis::Face,9.51,5.05,.071,.32,Cream);
    Shell(M,{-9.26,0.,ReelZ},Axis::Face,8.95,3.49,.034,.43,Ink);
    for (double S:{-1.,1.})
    {
        const double R=S<0. ? 1.69:1.37;
        M.Part({-9.29,S*ReelY,ReelZ},Axis::Face,0.,0.,12,{
            {0.,R,-90.,Felt},{.018,R,3.,Felt},{.03,R-.06,83.,Brown},
            {.032,R-.12,90.,Splice},{.034,R-.25,90.,Tape},
            {.035,1.099,90.,Brown},{.036,1.016,90.,Ebony}});
        for (double Z:{96.49,102.29}) Screw(M,{-9.212,S*4.68,Z},.154);
        Disk(M,{-9.218,S*3.77,96.68},.309,.114,Trim);
        Disk(M,{-9.32,S*3.77,96.68},.166,.058,Ebony,4);
        Stroke(M,{-9.302,S*2.29,97.43},.031,4.2,.211,Stripe);
        Pen{M,{-9.305,4.04*S,ReelZ}}.Line(.11,Trim,{{0.,-.95},{0.,.95}});
    }
    // Проложенная между роликами лента и штриховая шкала остатка.
    Stroke(M,{-9.294,0.,96.392},.044,7.53,.085,Brown);
    for (int I=-10;I<=10;++I)
    {
        const double H=I%5 ? .125:.26;
        Stroke(M,{-9.24,I*.256,96.93-.5*H},.057,.056,H,Steel);
    }
    Screw(M,{-9.29,0.,97.43},.137);
    Shell(M,{-9.26,-3.98,101.73},Axis::Face,.91,.848,.049,.094,Stripe);
    Type(M,{-9.322,-3.98,101.73},U"Б",.59,Spool,false);
    Pen{M,{-9.285,0.,101.425}}.Line(.049,Stripe,{{-3.14,0.},{3.11,0.}});
    PosadkaDawn::Parcel::Bench::Print(M,{-9.302,-.8,101.79},U"БПАН",.58,Ink,false,1);
    Pen{M,{-9.297,3.94,101.73}}.Text(U"60",.54,Ink,.13,.166);
}

inline void Arrow(Mesh& M,Point P,double S,Finish F)
{
    const auto K=Mesh::Index(M.Vertices.size());
    const Pen Nib{M,P};
    Nib.Dot(-.43*S,-.57*S,F);
    Nib.Dot(.55*S,0.,F);
    Nib.Dot(-.43*S,.57*S,F);
    M.Indices.insert(M.Indices.end(),{K,K+1,K+2});
}

inline void Transport(Mesh& M)
{
    Plaque(M,{-8.38,0.,93.64},14.42,3.05,.27,.21,Felt);
    for (int I=0;I<6;++I)
    {
        const double Y=(I-2.5)*2.32;
        const auto Paint=I==0 ? Stripe:I==3 ? Alloy:Cap;
        M.Part({-8.61,Y,93.65},Axis::Face,.92,1.105,3,{
            {0.,.18,-90.,Knurl},{.68,.18,0.,Knurl},{.82,.15,19.,Paint},
            {.917,.098,56.,Paint},{.934,.058,89.,Paint}});
        Stroke(M,{-9.55,Y,92.88},.037,1.61,.078,I ? Trim:Ruby);
        const Point P{-9.56,Y,93.9};
        if (I==0) Disk(M,{-9.537,Y,P.Z},.39,.025,Spool,6);
        if (I==1) for (double S:{-.22,.22}) Stroke(M,Plus(P,{0.,S,0.}),.046,.26,.87,Ink);
        if (I==2 || I==4)
            for (double S:{-.355,.355}) Arrow(M,Plus(P,{0.,S,0.}),I==2 ? -.68:.68,Ink);
        if (I==3) Arrow(M,P,1.,Ink);
        if (I==5) Stroke(M,P,.046,.79,.79,Ink);
    }
}

inline void Meter(Mesh& M,double Y,double Deflection)
{
    Plaque(M,{-8.39,Y,100.68},5.92,3.91,.21,.21,Ebony);
    Shell(M,{-8.56,Y,100.68},Axis::Face,5.51,3.51,.091,.13,ScalePaper);
    const Pen ScaleInk{M,{-8.667,Y,99.22}};
    // Бумажная шкала с расширенной красной зоной и вынесенная вперёд стрелка.
    const auto Angle=[](double T){return -.82+T*(1.28+.36*T);};
    for (int I=0;I<=16;++I)
    {
        const double A=Angle(I/16.),B=Angle((I+1)/16.);
        const auto F=I<12 ? Ink:Stripe;
        const double R=I%4 ? 2.706:2.51;
        ScaleInk.Line(I%4 ? .049:.081,F,{{R*std::sin(A),R*std::cos(A)},
            {2.88*std::sin(A),2.88*std::cos(A)}});
        if (I<16) ScaleInk.Line(.085,F,{{2.87*std::sin(A),2.87*std::cos(A)},
            {2.87*std::sin(B),2.87*std::cos(B)}});
        if (I%4) continue;
        constexpr std::u32string_view Marks[]{U"20",U"10",U"5",U"0",U"3"};
        const Pen Label{M,{-8.674,Y+2.19*std::sin(A),99.22+2.19*std::cos(A)}};
        Label.Text(Marks[I/4],.26,F);
        if (I<12) Label.Line(.051,F,{{-.41,0.},{-.29,0.}});
        if (I==16)
        {
            Label.Line(.05,F,{{-.33,0.},{-.17,0.}});
            Label.Line(.05,F,{{-.25,-.08},{-.25,.08}});
        }
    }
    Pen{M,{-8.706,Y,99.22}}.Line(.071,Ink,{{0.,0.},
        {2.99*std::sin(Deflection),2.99*std::cos(Deflection)}});
    Type(M,{-8.669,Y-2.07,99.54},Y<14. ? U"Л":U"П",.384,Ink,false);
    Plaque(M,{-8.649,Y,99.13},1.72,.66,.084,.263,Knurl);
    Disk(M,{-8.714,Y,99.22},.142,.054,Steel,3);
}

inline void RightPanel(Mesh& M)
{
    Meter(M,10.74,.187);
    Meter(M,16.98,.112);
    // Прямая накатка по ободу регулятора и утопленный торец.
    constexpr Point Knob{-8.38,16.43,94.99};
    M.Part(Knob,Axis::Face,0.,0.,14,{{0.,2.36,-90.,Ebony},{.11,2.36,0.,Ebony},
        {.19,2.21,61.,Trim},{.21,1.98,92.,Trim},{.26,1.86,56.,Bakelite},
        {.36,1.99,-42.,Knurl},{1.33,1.99,0.,Knurl},{1.41,1.94,27.,Nickel},
        {1.45,1.87,67.,Alloy},{1.45,1.72,90.,Alloy},{1.391,1.61,122.,Trim},
        {1.396,1.46,94.,Cap},{1.406,1.43,82.,Steel},{1.413,1.03,88.,Cap}});
    const Pen Dashes{M,{-8.42,Knob.Y,Knob.Z}};
    for (int I=0;I<48;++I)
    {
        const double A=Pi*I/24.,Y=Knob.Y+1.986*std::sin(A),Z=Knob.Z+1.986*std::cos(A);
        Tube(M,Steel,.044,5,0.,{{-8.79,Y,Z},{-9.67,Y,Z}});
    }
    for (int I=-15;I<=15;++I)
    {
        const double A=.15*I,U=std::sin(A),V=std::cos(A),R=I%3 ? 2.71:2.96;
        Dashes.Line(I%3 ? .051:.085,Print,{{2.49*U,2.49*V},{R*U,R*V}});
    }
    Pen{M,{-9.85,Knob.Y,Knob.Z}}.Line(.145,Ink,{{.28,.83},{.59,1.75}});
    Type(M,{-8.413,Knob.Y,92.14},U"УРОВЕНЬ",.38,Print,false);

    Type(M,{-8.414,Lens.Y,93.54},U"КОПИЯ",.63,Print,false);
    M.Part(Lens,Axis::Face,0.,0.,8,{{-.2,1.14,-90.,Ebony},
        {-.018,1.14,9.,Ebony},{.049,1.035,58.,Steel},{.05,.886,90.,Trim},
        {.004,.798,118.,Ebony},{.02,.726,84.,Ruby},{.042,.46,86.,Ruby}});
}
} // namespace DeckParts

inline Mesh Deck()
{
    Mesh M;
    DeckParts::Casework(M);
    DeckParts::CassetteBay(M);
    DeckParts::Transport(M);
    DeckParts::LeftPanel(M);
    DeckParts::RightPanel(M);
    return M;
}

inline Mesh Reel()
{
    using namespace DeckParts;
    Mesh M;
    M.Part({},Axis::Face,0.,0.,12,{{0.,.973,-90.,Ebony},{.039,.99,8.,Spool},
        {.086,.921,68.,Cream},{.093,.858,85.,Spool},{.092,.659,92.,Spool},
        {.069,.597,132.,Ivory},{.054,.536,115.,Ebony},{.049,.311,92.,Bakelite},
        {.11,.276,36.,Trim},{.137,.226,62.,Steel},{.142,.163,84.,Cap}});
    // У шести зубцов один окрашенный сектор. Он различим на малой скорости,
    // когда освещение и симметрия втулки скрывают вращение.
    for (int I=0;I<6;++I)
    {
        const double A=Pi*I/3.,U=std::cos(A),V=std::sin(A);
        Tube(M,Spool,.118,8,0.,{{-.055,.52*U,.52*V},{-.093,.52*U,.52*V}});
        Pen{M,{-.108,0.,0.}}.Line(I ? .12:.216,I ? Ink:Stripe,{{.663*U,.663*V},{.871*U,.871*V}});
    }
    return M;
}

inline Mesh Lamp()
{
    using namespace DeckParts;
    Mesh M;
    M.Part(Lens,Axis::Face,0.,0.,10,{{.032,.747,-90.,Ruby},
        {.096,.736,14.,Record},{.134,.676,49.,RedLight},{.169,.529,81.,RedLight},
        {.19,.354,83.,Scarlet},{.202,.175,87.,Filament}});
    return M;
}
}
