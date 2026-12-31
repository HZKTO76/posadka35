// №67. Ночная площадка у мастерских. Доска спуска и подвижный башмак
// разнесены по мешам, неподвижные детали собираются единожды.
#pragma once
#include "PosadkaMeetProps.h"
#include "PosadkaSpotSet.h"
#include "PosadkaContractSet.h"

namespace PosadkaMeet::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaContract::Set::Detail::Type;
using PosadkaStory::Handset::Point;
namespace Show=PosadkaSpot::Set::Detail;
constexpr Finish Enamel{0x082735,.33f,.12f},Mint{0x13de93,.31f,.034f},
    Chalk{0xe2edd9,.47f,.008f},Ochre{0xffbc10,.39f,.015f},Pearl{0xc4c6bc,.29f,.42f},
    Oxide{0x482511,.73f,.18f},Violet{0x421e31,.36f,.096f};

// Навесные ворота со сплошными петлями, штангами запора и сварной фермой.
inline void Bay(Mesh& M,double S)
{
    const double Y=S*321.;
    const Finish Paint=S<0. ? Enamel:Violet;
    const auto Lamp=S<0. ? Show::Ice:Show::Warm;
    Stroke(M,{409.,Y,162.},12.,575.,324.,Wire);
    for (double K:{-1.,1.})
    {
        const double A=Y+K*138.;
        Shell(M,{403.,A,147.},Axis::Face,274.,291.,6.,2.4,Paint,3,.84);
        for (int I=0;I<16;++I)
        {
            const double B=A+17.*(I-7.5);
            Stroke(M,{395.91,B,147.},2.18,5.,282.,Show::Tint(Paint,1.3-.019*I));
        }
        for (double Z:{47.,156.,249.})
        {
            Stroke(M,{393.,A,Z},6.,271.,6.1,Paint);
            Tube(M,Steel,3.1,12,0.,{{394.,A+K*139.,Z-11.},{394.,A+K*139.,Z+11.}});
            for (int I=0;I<4;++I) Disk(M,{390.,A+(I-1.5)*81.,Z},.97,.91,Steel,2);
        }
        Tube(M,Trim,2.3,10,0.,{{388.,Y+K*13.,4.},{388.,Y+K*13.,290.}});
        for (double Z:{19.,101.,129.,278.}) Stroke(M,{387.,Y+K*13.,Z},8.,9.,4.,Steel);
        Tube(M,Nickel,1.45,9,4.5,{{388.,Y+K*13.,109.},{378.,Y+K*13.,109.},{378.,Y+K*42.,109.}});
        const double B=Y+K*291.;
        Stroke(M,{405.,B,165.},30.,23.,330.,Show::Slate);
        for (int I=0;I<6;++I) Stroke(M,{388.,B,I*22.+14.},4.,21.,19.,I%2 ? Rubber:Ochre);
        Tube(M,Steel,1.14,8,7.,{{385.,B,199.},{385.,B,307.},{367.,B,307.},{367.,Y+K*119.,307.}});
    }
    Shell(M,{393.,Y,319.},Axis::Face,348.,17.,25.,2.3,Panel,3,.51);
    for (int I=-1;I<=1;++I)
        Shell(M,{366.,Y+I*111.,319.},Axis::Face,107.,6.,2.,1.75,Lamp,3,.43);
    Tube(M,Nickel,1.41,10,0.,{{367.,Y-166.,319.},{367.,Y+166.,319.}});
    for (double D:{-166.,-56.,56.,166.}) Stroke(M,{365.,Y+D,319.},8.,2.7,14.,Steel);
    Tube(M,Wire,1.1,9,5.,{{378.,Y+66.,296.},{384.,Y+66.,266.},{384.,Y+135.,266.},{378.,Y+135.,296.}});
    Shell(M,{383.,Y+101.,245.},Axis::Face,123.,48.,4.,2.,Enamel,4,.46);
    Type(M,{378.7,Y+101.,245.},S<0. ? U"БОКС 1":U"БОКС 2",16.,Chalk,false);
}

inline void Yard(Mesh& M)
{
    Show::Asphalt(M);
    Stroke(M,{429.,0.,212.},25.,1914.,424.,Show::Slate);
    Stroke(M,{393.,0.,394.},54.,1914.,14.,Wire);
    Stroke(M,{363.,0.,392.},7.,1914.,23.,Trim);
    for (double S:{-1.,1.})
    {
        Bay(M,S);Show::Rig(M,S);Show::Speaker(M,S);
        // Площадка продолжается за колонками — ограда, край крыши
        // соседнего бокса и воздушная линия попадают в край широкого кадра.
        Stroke(M,{412.,S*1101.,142.},20.,326.,284.,Show::Cobalt);
        Stroke(M,{401.,S*1101.,281.},47.,333.,14.,Trim);
        Stroke(M,{394.,S*1101.,34.},12.,326.,68.,Show::Slate);
        for (int I=0;I<21;++I) Stroke(M,{399.,S*(944.+15.*I),171.},6.,4.1,206.,Show::SteelBlue);
        Tube(M,Wire,1.3,7,18.,{{412.,S*701.,392.},{322.,S*827.,379.},{-97.,S*995.,423.}});
        Tube(M,Steel,7.,12,0.,{{-97.,S*995.,0.},{-97.,S*995.,433.}});
        Tube(M,Trim,4.2,9,27.,{{396.,S*778.,383.},{398.,S*778.,74.},{376.,S*778.,25.},{343.,S*778.,25.}});
        for (double Z:{93.,223.,331.}) Stroke(M,{398.,S*778.,Z},16.,19.,4.,Steel);
        for (int I=0;I<10;++I)
        {
            double A=375.-138.*I;
            Stroke(M,{A,S*966.,82.},12.,12.,164.,Show::Slate);
            Stroke(M,{A-69.,S*967.,72.},134.,6.,144.,Show::Cobalt);
            for (int J=0;J<10;++J) Stroke(M,{A-7.-13.*J,S*961.,72.},3.,6.,141.,Show::SteelBlue);
        }
        Tube(M,Wire,1.17,9,11.,{{157.,842.*S,421.},{287.,632.*S,364.},{354.,513.*S,389.}});
        for (int I=0;I<4;++I)
        {
            const double Y=S*(138.+I*115.);
            Tube(M,Nickel,1.6,9,0.,{{319.,Y,360.},{368.,Y,392.}});
            Show::Projector(M,{319.,Y,336.},-S*17.,-39.,I%2 ? Show::Ice:Show::Warm);
        }
        // Разметка перед машинами, без наложения на контактные пятна.
        Stroke(M,{-178.,S*333.,.114},5.,388.,.21,Ochre);
        for (int I=0;I<6;++I) Stroke(M,{-131.+84.*I,S*566.,.106},62.,6.,.2,Chalk);
    }
    // Матовая табличка с видимыми люверсами. На козырьке остаётся
    // читаемый логотип даже при боковом ракурсе.
    Shell(M,{366.,0.,330.},Axis::Face,385.,115.,8.,2.3,Bakelite,4,.85);
    Show::Sign(M,{357.82,0.,347.},U"БПАН",53.,Chalk,.22);
    Type(M,{357.81,0.,295.},U"ХАРОВСК",21.,Ochre,false);
    for (double S:{-1.,1.})
    {
        for (double Z:{279.,381.}) Disk(M,{358.,184.*S,Z},1.57,1.2,Steel,3);
        for (int I=0;I<3;++I)
            Tube(M,S<0. ? Mint:Scarlet,2.6,8,0.,{{357.,S*(135.+15.*I),311.},{357.,S*(149.+15.*I),365.}});
    }
    // Низкий постамент кубка.
    Shell(M,{Cup.X,Cup.Y,.04},Axis::Top,35.,38.,5.,2.,Rubber,3,.53);
    Shell(M,{Cup.X,Cup.Y,5.04},Axis::Top,27.,26.,92.,1.9,Enamel,3,.42);
    Shell(M,{Cup.X,Cup.Y,97.04},Axis::Top,36.,37.,4.96,1.2,Steel,4,.45);
    Show::Sign(M,{Cup.X-13.2,Cup.Y,68.},U"БПАН",5.,Chalk,.12);
    for (int I=0;I<12;++I) Stroke(M,{Cup.X-13.11,Cup.Y,24.+I*2.26},.22,19.,1.28,Felt);
}

inline void Remote(Mesh& M)
{
    Shell(M,{0.,0.,.04},Axis::Top,45.,27.,5.,2.,Rubber,3,.5);
    Shell(M,{0.,0.,5.04},Axis::Top,22.,17.,89.,1.4,Trim,3,.21);
    Tube(M,Rubber,.91,11,3.,{{4.,-8.,93.},{7.,-16.,71.},{8.,-13.,34.},{7.,-14.,5.},{1.,-27.,1.},{-21.,-45.,1.},{-39.,-102.,1.},{44.,-164.,1.},{71.,-211.,1.}});
    for (double Z:{39.,72.}) Stroke(M,{7.,-10.,Z},4.,12.,1.5,Wire);
    Shell(M,{0.,0.,93.},Axis::Top,40.,23.,10.,1.8,Panel,5,.61);
    Shell(M,{0.,0.,103.},Axis::Top,41.,24.,2.,1.51,Enamel,5,.55);
    for (double S:{-1.,1.}) for (double K:{-1.,1.})
        Shell(M,{10.*S,18.*K,105.},Axis::Top,1.46,1.46,.5,.727,Nickel,3);
    for (int I=-1;I<=1;I+=2)
    {
        const double A=13.*I;
        Shell(M,{0.,A,105.},Axis::Top,8.6,8.6,1.,4.3,Nickel,7);
        Shell(M,{0.,A,106.},Axis::Top,7.9,7.9,.83,3.95,I>0 ? Mint:Record,7);
        Type(M,{0.,A,106.87},I>0 ? U"2":U"1",4.,Chalk);
    }
    Shell(M,{0.,0.,105.},Axis::Top,12.,6.2,1.4,.7,Wire,4,.31);
    Shell(M,{0.,0.,106.4},Axis::Top,10.,5.4,.35,.5,Felt,4);
    Type(M,{-8.,0.,105.08},U"ВОЗДУХ",2.75,Chalk);
}

inline void Push(Mesh& M)
{
    Shell(M,{0.,0.,-1.21},Axis::Top,9.1,4.96,1.21,.74,Ochre,5,.43);
    for (int I=-3;I<=3;++I) Stroke(M,{0.,I*1.1,-.004},2.67,.14,.045,Rubber);
}

inline void Stand(Mesh& M)
{
    Shell(M,{.7,.3,.01},Axis::Top,16.,10.,1.31,.8,Enamel,5,.29);
    for (double S:{-1.,1.}) for (double K:{-1.,1.})
        Shell(M,{4.*S+.7,6.8*K,1.32},Axis::Top,1.41,1.41,.5,.67,Nickel,2);
    Tube(M,Nickel,.47,15,0.,{{0.,-2.8,1.31},{0.,-2.8,21.6}});
    for (double Z:{1.31,20.1})
        Shell(M,{0.,-2.8,Z},Axis::Top,1.82,1.82,1.64,.91,Steel,6);
    Shell(M,{0.,2.96,1.32},Axis::Top,5.8,2.36,20.4,.49,Enamel,4,.12);
    Shell(M,{-1.18,2.96,15.28},Axis::Face,5.39,11.95,.31,.27,Pearl,5);
    Shell(M,{-1.49,2.96,15.28},Axis::Face,5.12,11.7,.1,.2,Chalk,4);
    for (double Z:{9.99,20.57})
    {
        Disk(M,{-1.59,2.93,Z},.29,.08,Nickel);
        Stroke(M,{-1.68,2.93,Z},.03,.39,.046,Wire);
    }
    Type(M,{-1.63,2.95,19.38},U"ММ",.65,Enamel,false);
    Stroke(M,{-1.61,2.94,PosadkaMeet::Lip-4.75},.04,4.92,.5,Mint);
    Stroke(M,{-1.61,2.94,PosadkaMeet::Lip-5.37},.04,4.92,.74,Scarlet);
    for (int I=0;I<=55;++I)
    {
        const auto H=I%5 ? .027:.057;
        const auto W=I%5 ? .77:I%10 ? 1.34:1.87;
        Stroke(M,{-1.65,.47+W*.5,PosadkaMeet::Lip-.1*I},.031,W,H,Felt);
    }
    constexpr std::u32string_view N[]{U"0",U"10",U"20",U"30",U"40",U"50"};
    for (int I=0;I<6;++I) Type(M,{-1.68,3.74,PosadkaMeet::Lip-I},N[I],.61,Felt,false);
    Type(M,{-1.63,2.95,11.36},U"БПАН",.58,Enamel,false);
    Stroke(M,{-.012,-.48,20.91},.81,4.,.92,Steel);
    Shell(M,{0.,-2.8,2.89},Axis::Top,1.72,1.72,7.51,.86,Enamel,7);
    for (int I=0;I<8;++I)
        Shell(M,{0.,-2.8,8.44+.26*I},Axis::Top,1.88,1.88,.12,.94,Trim,6);
}

// Нулевая высота этого меша — одновременно верх резинового башмака и
// остриё указателя. Горизонтальная лапка проходит под кромкой кузова.
inline void Slider(Mesh& M)
{
    Shell(M,{0.,-2.8,-7.86},Axis::Top,1.3,1.3,6.24,.65,Steel,8);
    Shell(M,{0.,-2.8,-1.54},Axis::Top,2.28,2.28,2.71,1.14,Enamel,6,.17);
    for (double Z:{-1.64,1.17}) Shell(M,{0.,-2.8,Z},Axis::Top,1.68,1.68,.1,.84,Nickel,6);
    Shell(M,{10.,-2.8,-1.12},Axis::Top,1.88,19.11,.72,.35,Steel,5,.14);
    Shell(M,{17.2,-2.8,-.4},Axis::Top,2.64,4.47,.4,.41,Rubber,5,.11);
    Shell(M,{-.76,-2.8,0.},Axis::Face,1.77,1.72,.72,.21,Enamel,4);
    Disk(M,{-1.48,-2.8,0.},.54,.48,Steel,2);
    Stroke(M,{-1.91,-1.61,0.},.29,1.87,.49,Scarlet);
    Show::Quad(M,{-2.07,-.68,-.41},{-2.07,-.68,.41},{-2.07,.77,.045},{-2.07,.77,-.045},Scarlet);
    Stroke(M,{-2.08,-.99,0.},.046,3.37,.065,Ivory);
}

// Расколотая серьга. В щели виден свежий излом, рядом выпавший
// болт, шайба и ржавый след под посадочным местом.
inline void Fracture(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const auto Start=M.Vertices.size();
        const double Y=5.93*S;
        Shell(M,{0.,Y,.04},Axis::Top,10.5,8.6,1.23,.84,Trim,4,.23);
        Shell(M,{1.82,Y,5.1},Axis::Face,7.6,8.8,2.7,.93,Steel,5,.13);
        Disk(M,{-.88,Y,6.},2.8,.38,Oxide,9);
        Disk(M,{-1.26,Y,6.},2.32,.44,Rubber,9);
        Disk(M,{-1.7,Y,6.},1.3,.39,Nickel,8);
        Disk(M,{-2.09,Y,6.},.93,.04,Felt,8);
        // У обеих половин общий рваный профиль. Кромка светлее
        // выкрашенной поверхности, риски различаются с двух сторон.
        constexpr double Tear[]={0.,-.34,-.27,-.46,.12,-.11,.23,.47,.32,.64,.09,.21,-.29,-.23,-.57,-.42,-.1};
        const auto Edge=[&](int K,double Across,double Inset)->Point
        {
            return {Across,S*Inset+Tear[K],1.29+.49*K};
        };
        const auto Strip=[&](Point A,Point B,Point C,Point D,Finish F)
        {
            if (S>0.) Show::Quad(M,A,B,C,D,F);
            else Show::Quad(M,D,C,B,A,F);
        };
        for (int I=0;I<16;++I)
        {
            const double Z=1.29+.49*I;
            const auto A=Edge(I,-.84,.91),B=Edge(I+1,-.84,.91);
            const auto C=Edge(I,-.65,.68),D=Edge(I+1,-.65,.68);
            const auto E=Edge(I,1.52,.56),F=Edge(I+1,1.52,.56);
            Strip({-.84,2.54*S,Z},A,B,{-.84,2.54*S,Z+.49},Trim);
            Strip(A,C,D,B,I%5==1 ? Steel:Pearl);
            Strip(C,E,F,D,Show::Tint(Trim,.69+.13*((I+2)%5)));
            Strip(E,{1.52,2.54*S,Z},{1.52,2.54*S,Z+.49},F,Trim);
            if (!I || I==15)
            {
                const auto K=I ? I+1:I;
                const auto L=Edge(K,-.84,.91),R=Edge(K,1.52,.56);
                if (I) Strip(L,{-.84,2.54*S,L.Z},{1.52,2.54*S,L.Z},R,Nickel);
                else Strip(R,{1.52,2.54*S,L.Z},{-.84,2.54*S,L.Z},L,Wire);
            }
        }
        Type(M,{-1.04,Y,2.19},S>0. ? U"35":U"Р1",.74,Wire,false);
        for (double K:{-1.,1.})
        {
            const auto Y0=Y+K*2.36;
            Shell(M,{-2.84,Y0,1.27},Axis::Top,1.28,1.28,.46,.64,Oxide,6);
            Shell(M,{-2.84,Y0,1.73},Axis::Top,.78,.78,.03,.39,Felt,6);
        }
        Tube(M,Oxide,.16,7,.83,{{-1.08,Y-3.5,1.39},{-1.11,Y,1.43},{-1.05,Y+3.44,1.36}});
        PosadkaStarlet::Room::Craft::Yaw(M,Start,{S*.74,S*.48,0.},S>0. ? 8.:-5.);
    }
    Tube(M,Steel,.67,14,0.,{{-7.,-4.,1.16},{-5.8,6.,.67}});
    Tube(M,Nickel,1.19,6,0.,{{-7.1,-4.9,1.19},{-6.96,-3.71,1.15}});
    for (int I=0;I<11;++I)
        Tube(M,Wire,.055,6,.29,{{-6.64+.021*I,3.31+I*.21,.63},{-5.96+.021*I,3.23+I*.21,1.39},{-5.31+.021*I,3.15+I*.21,.63}});
    M.Part({-9.,7.1,.03},Axis::Top,0.,0.,7,{{0.,1.27,-77.,Steel},{.19,1.27,11.,Steel},
        {.23,1.17,89.,Pearl},{.23,.87,91.,Pearl},{.19,.8,148.,Steel},{.01,.8,181.,Wire}});
}

inline void Trophy(Mesh& M)
{
    Shell(M,{},Axis::Top,15.,15.,4.2,.72,Bakelite,5,.32);
    Shell(M,{-7.5,0.,2.1},Axis::Face,11.9,2.88,.19,.38,Gilt,5);
    Show::Sign(M,{-7.74,0.,2.1},U"БПАН",1.86,Enamel,.17);
    M.Part({0.,0.,4.2},Axis::Top,0.,0.,12,{{0.,6.,-77.,Brass},{.78,6.,9.,Gilt},
        {1.4,5.72,24.,Gilt},{2.2,4.58,51.,Brass},{3.7,2.17,17.,Gilt},{6.,1.79,0.,Brass},
        {7.,2.43,-29.,Gilt},{8.34,2.,7.,Brass},{9.54,3.3,-36.,Gilt},{11.,5.5,-44.,Brass},
        {14.,7.44,-17.,Gilt},{20.,8.64,-8.,Gilt},{22.,9.78,-51.,Brass},{22.53,9.91,27.,Gilt},
        {22.81,9.61,94.,Light},{22.47,9.07,141.,Gilt},{21.,8.3,157.,Dull},
        {15.,7.05,169.,Dull},{12.,5.27,146.,Brass},{10.1,2.1,108.,Dull}});
    for (double S:{-1.,1.}) Tube(M,Gilt,.65,11,2.,{{0.,S*6.8,17.36},{0.,S*11.8,19.12},
        {0.,S*15.,26.65},{0.,S*12.76,28.8},{0.,S*9.66,26.91}});
}
}
inline Mesh Piece(const Take&,int I)
{
    Mesh M;
    switch (I)
    {
    case Court:Detail::Yard(M);break;
    case Console:Detail::Remote(M);break;
    case Rule:Detail::Stand(M);break;
    case Prize:Detail::Trophy(M);break;
    case Broken:Detail::Fracture(M);break;
    case Finger:Detail::Slider(M);break;
    case Valve:Detail::Push(M);break;
    }
    return M;
}
}
