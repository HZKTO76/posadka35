// №93. Телефон Утюга на столе у пульта. См UE, ориентация для чтения с −X.
// Корпус всегда на столе. Сверху видна ровно одна из четырёх секций дисплея.
#pragma once
#include "PosadkaContractSet.h"

namespace PosadkaStay
{
using PosadkaStory::Handset::Mesh;

namespace Mobile
{
using namespace PosadkaStory::FirstDeck::Detail;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
using PosadkaStory::Handset::Point;
using PosadkaStarlet::Room::Craft::Pen;
using PosadkaStarlet::Room::Craft::Plaque;
using PosadkaStarlet::Room::Craft::Yaw;
using PosadkaContract::Set::Detail::Type;

inline constexpr double X=-26.,Y=24.,Top=91.05;
inline constexpr Point Touch{X-1.70,Y+5.60,Top};
constexpr Finish Jacket{0x182128,.54f,.02f},LipSteel{0x414e53,.33f,.68f},
    Ceramic{0x0b1217,.31f,.04f},Blank{0x020406,.153f,.018f},
    Camera{0x082e4b,.11f,.34f},OLED{0x051323,.63f,.005f},
    Aqua{0x55f0ca,.76f,.001f},IvoryText{0xf1fbff,.76f,.001f},
    Honey{0xffbd58,.76f,.001f},Slate{0x5489a2,.78f,.001f};

inline void Case(Mesh& M)
{
    // Матовая накладка заподлицо с задней оптикой, полоса металла,
    // противоударный кант и скруглённая кромка закалённого стекла.
    M.Part({X,Y,90.},Axis::Top,6.88,2.78,14,{
        {0.,.74,-90.,Rubber},{.04,.89,-64.,Rubber},{.14,1.03,-38.,Jacket},
        {.27,1.11,-14.,Jacket},{.34,1.12,0.,Jacket},{.37,1.108,12.,LipSteel},
        {.67,1.108,0.,LipSteel},{.72,1.12,-8.,Jacket},{.82,1.115,16.,Jacket},
        {.92,1.062,38.,Jacket},{.997,.965,69.,Jacket},{1.008,.91,89.,Jacket},
        {1.003,.859,95.,Ebony},{1.011,.806,77.,Ceramic},{1.023,.735,86.,Blank},
        {1.024,.68,90.,Blank}});
    for (int J=0;J<3;++J)
    {
        const bool Lock=J==2;
        const auto A=Lock ? Axis::Face:Axis::Back;
        const double Side=Lock ? -1.:1.,W=Lock ? 1.87:1.24;
        const double B=Y+(Lock ? -2.72:-4.87+1.4*J);
        Shell(M,{X+Side*3.876,B,90.523},A,W,.36,.071,.17,Ebony,6,.024);
        Shell(M,{X+Side*3.931,B,90.523},A,W-.14,.284,.089,.14,Trim,5,.045);
        for (int I=-4;I<=4 && Lock;++I)
            Stroke(M,{X-4.022,B+.16*I,90.523},.015,.039,.17,LipSteel);
    }
    M.Part({X,Y-7.344,91.022},Axis::Top,0.,0.,9,{
        {0.,.146,-60.,Ebony},{.012,.145,34.,LipSteel},{.016,.126,83.,Ebony},
        {.019,.099,87.,Camera},{.022,.065,90.,Felt}});
    Plaque(M,{X,Y-7.574,91.015},.12,1.38,.026,.06,Ebony,5,Axis::Top);
    for (int I=-6;I<=6;++I)
        Stroke(M,{X+.092*I,Y-7.574,91.043},.024,.086,.009,Trim);
    // Изолирующие перемычки в алюминиевой рамке.
    for (double S:{-1.,1.}) for (double B:{-5.92,5.92})
        Stroke(M,{X+S*3.887,Y+B,90.52},.017,.093,.306,Ebony);
}

constexpr Finish Chrome{0xaaa69b,.24f,.84f},Brass{0xa88143,.42f,.68f},
    Aged{0x584329,.63f,.36f},Scar{0xc6b399,.48f,.51f},
    Leather{0x361b11,.62f,.01f},Worn{0x69462b,.79f,.012f},
    Stitch{0xb39a6d,.74f,.012f},Stamp{0xe6cea0,.55f,.04f};

// Разрезное проволочное кольцо и три вертикальные скобы. Скобы охватывают
// обе навивки и уходят в головки ключей и в сложенный вдвое кожаный язычок.
inline void Coil(Mesh& M)
{
    constexpr unsigned N=12;
    const auto Start=Mesh::Index(M.Vertices.size());
    for (int J=0;J<=128;++J)
    {
        const auto K=Mesh::Index(M.Vertices.size());
        const double A=J*Pi/32.,C=std::cos(A),S=std::sin(A);
        for (unsigned I=0;I<N;++I)
        {
            const double U=std::cos(2.*Pi*I/N),V=std::sin(2.*Pi*I/N);
            const double R=1.424+.073*U;
            M.Add({R*C,R*S,.261+.158*J/64.+.073*V},{C*U,S*U,V},Chrome);
            if (!J) continue;
            const auto B=K+I,D=K+(I+1)%N;
            M.Indices.insert(M.Indices.end(),{B-N,D,B,D-N,D,B-N});
        }
    }
    for (double Z:{.261,.577})
    {
        const bool End=Z>.4;
        const auto K=Mesh::Index(M.Vertices.size());
        const auto Ring=End ? K-N-1:Start;
        M.Add({1.424,0.,Z},{0.,End ? 1.:-1.,0.},Steel);
        for (unsigned I=0;I<N;++I)
        {
            const auto B=Ring+I,D=Ring+(I+1)%N;
            M.Indices.insert(M.Indices.end(),{K,End ? B:D,End ? D:B});
        }
    }
}

inline void Link(Mesh& M)
{
    Tube(M,Steel,.079,11,.377,{{2.61,0.,.327},{2.08,0.,.834},{1.006,0.,.834},
        {.98,0.,.09},{2.1,0.,.09},{2.61,0.,.199}});
}

inline void Blade(Mesh& M,bool Spare)
{
    // Плоская заготовка с проточкой, серией скосов вдоль одной стороны
    // и скошенным носиком. Размеры зубцов художественные.
    const auto Face=[&](Point A,Point B,Point C,Point D,Finish Metal)
    {
        const auto K=Mesh::Index(M.Vertices.size());
        const auto N=Unit(Cross(Minus(B,A),Minus(D,A)));
        for (auto P:{A,B,C,D}) M.Add(P,N,Metal);
        M.Indices.insert(M.Indices.end(),{K,K+2,K+1,K,K+3,K+2});
    };
    const Finish Metal=Spare ? Brass:Chrome;
    constexpr double YEdge[]{.45,.45,.32,.31,.45,.19,.21,.43,.41,.28,.45,.17,.33,.39,.17};
    const auto YAt=[&](int I){return Spare ? YEdge[14-I]:YEdge[I];};
    for (int I=0;I<14;++I)
    {
        const double U=4.87+.25*I,V=U+.25;
        const double Y0=YAt(I),Y1=YAt(I+1),B0=-.43,B1=I<13 ? -.43:-.24;
        constexpr double Z=.144,H=.355;
        Face({U,B0,H},{V,B1,H},{V,Y1,H},{U,Y0,H},Metal);
        Face({U,Y0,Z},{V,Y1,Z},{V,B1,Z},{U,B0,Z},Steel);
        Face({U,B0,Z},{V,B1,Z},{V,B1,H},{U,B0,H},Metal);
        Face({U,Y0,H},{V,Y1,H},{V,Y1,Z},{U,Y0,Z},I%3 ? Metal:Scar);
        if (I==13) Face({V,B1,Z},{V,Y1,Z},{V,Y1,H},{V,B1,H},Scar);
    }
    Stroke(M,{6.58,-.21,.356},3.32,.127,.011,Spare ? Aged:Trim);
    Stroke(M,{6.58,-.091,.368},3.35,.049,.028,Scar);
    for (int J=0;J<10;++J)
        Stroke(M,{5.21+.305*J,.039+.071*std::sin(J*21.),.358},.12,.019,.013,J%2 ? Scar:Steel);
}

inline void Key(Mesh& M,bool Spare)
{
    Link(M);
    if (Spare)
    {
        Shell(M,{3.71,0.,0.},Axis::Top,2.35,2.88,.41,1.12,Brass,10,.096);
        Shell(M,{3.71,0.,.395},Axis::Top,2.01,2.5,.032,.957,Aged,8);
        Shell(M,{3.71,0.,.425},Axis::Top,1.84,2.33,.026,.898,Brass,8);
        Pen{M,{3.7,0.,.466},true}.Text(U"35",.64,Aged,.14);
        Shell(M,{5.06,0.,.081},Axis::Top,1.28,.573,.319,.063,Brass,4);
    }
    else
    {
        Shell(M,{3.824,0.,0.},Axis::Top,2.74,3.04,.613,.81,Jacket,8,.192);
        Shell(M,{3.824,0.,.582},Axis::Top,2.49,2.71,.144,.652,LipSteel,7);
        Shell(M,{3.824,0.,.71},Axis::Top,2.34,2.55,.081,.61,Bakelite,7);
        Plaque(M,{3.823,0.,.784},1.33,1.38,.089,.425,Jacket,7,Axis::Top);
        Pen{M,{3.82,0.,.888},true}.Text(U"ТАЗ",.38,Stitch,.1);
        for (int I=0;I<15;++I)
        {
            const double S=I%2 ? 1.:-1.,U=.037*std::sin(I*5.);
            Stroke(M,{3.26+.081*I,S*(1.183+U),.792},.079,.064+U,.014,I%3 ? LipSteel:Steel);
        }
    }
    Blade(M,Spare);
}

inline void Keychain(Mesh& M)
{
    constexpr Point At{-24.,-.91,90.};
    auto Begin=M.Vertices.size();
    Coil(M);
    Yaw(M,Begin,At,0.);
    for (bool Spare:{false,true})
    {
        Begin=M.Vertices.size();
        Key(M,Spare);
        Yaw(M,Begin,At,Spare ? -47.:61.);
    }
    Begin=M.Vertices.size();
    Link(M);
    Shell(M,{2.915,0.,0.},Axis::Top,1.18,1.32,.51,.32,Worn,5,.12);
    Shell(M,{4.744,0.,0.},Axis::Top,4.37,3.64,.39,.56,Leather,7,.099);
    Shell(M,{4.744,0.,.381},Axis::Top,4.21,3.49,.139,.52,Worn,7);
    Plaque(M,{4.744,0.,.517},4.13,3.39,.037,.49,Leather,7,Axis::Top);
    for (double S:{-1.,1.})
    {
        for (int I=0;I<11;++I)
            Stroke(M,{4.744+1.463*S,-1.54+.308*I,.559},.041,.177,.021,Stitch);
        for (int I=0;I<8;++I)
            Stroke(M,{3.65+.307*I,S*1.847,.559},.179,.041,.021,Stitch);
    }
    Yaw(M,Begin,At,187.);
    // Печать читается с края стола, над ней потёртая латунная клёпка.
    Begin=M.Vertices.size();
    Type(M,{.07,0.,.57},U"БПАН",.815,Stamp);
    Pen{M,{-.838,0.,.57},true}.Text(U"35",.44,Stitch);
    Shell(M,{.976,0.,.547},Axis::Top,.46,.46,.136,.23,Brass,7);
    Yaw(M,Begin,{-28.708,-1.488,90.},7.);
}

inline void Label(Mesh& M,double V,double U,double H,std::u32string_view Text,Finish F)
{
    for (std::size_t I=0;I<Text.size();++I)
    {
        const Point P{X+V,Y+U+.935*H*(double(I)-.5*(Text.size()-1)),Top};
        if (Text[I]==U':')
        {
            for (double S:{-.23,.23})
                Pen{M,P,true}.Line(.153*H,F,{{0.,(S-.082)*H},{0.,(S+.082)*H}});
        }
        else Type(M,P,Text.substr(I,1),H,F);
    }
}

inline void Message(Mesh& M,int J)
{
    const bool Incoming=J==1,Read=J==4;
    const auto Accent=Incoming ? Honey:Aqua;
    Plaque(M,{X,Y,91.027},14.31,6.927,.009,.68,OLED,14,Axis::Top);
    const Pen Ink{M,{X,Y,Top},true};
    Ink.Line(.039,Slate,{{-6.35,1.89},{6.35,1.89}});
    Ink.Line(.091,Slate,{{-1.27,-3.04},{1.27,-3.04}});
    // Шапка сообщения, индикаторы сети и остатка заряда.
    const auto Heading=Incoming ? U"ПОЛУЧЕНО":Read ? U"ДОСТАВЛЕНО":U"ОТПРАВЛЕНО";
    Label(M,2.54,Incoming ? -3.49:-3.02,.48,Heading,Accent);
    const Pen Arrow{M,{X+2.55,Y-6.04,Top},true};
    if (Incoming)
    {
        Arrow.Line(.092,Accent,{{0.,.29},{0.,-.26}});
        Arrow.Line(.092,Accent,{{-.233,-.049},{0.,-.287},{.233,-.049}});
    }
    else for (int K=0;K<=(Read ? 1:0);++K)
    {
        const double D=.21*K;
        Arrow.Line(.091,Accent,{{D-.32,-.04},{D-.14,-.21},{D+.235,.24}});
    }
    for (int I=0;I<4;++I)
    {
        const double U=4.15+.222*I;
        Ink.Line(.137,I<3 ? IvoryText:Slate,{{U,2.34},{U,2.46+.127*I}});
    }
    Ink.Line(.066,IvoryText,{{5.36,2.36},{6.21,2.36},{6.21,2.81},{5.36,2.81},{5.36,2.324}});
    Ink.Line(.078,IvoryText,{{6.34,2.47},{6.34,2.7}});
    Ink.Line(.259,Accent,{{5.463,2.585},{5.794,2.585}});
    if (Incoming)
    {
        Label(M,.601,0.,1.136,U"ЗАБЕРИ КАССУ",IvoryText);
        Label(M,-1.63,-1.114,1.04,U"РЫНОК 03:35",Accent);
    }
    else
    {
        Label(M,.602,0.,1.401,J==2 ? U"БЕРУ":J==3 ? U"МАРШРУТ":U"РОМА",IvoryText);
        Label(M,-1.613,-1.08,1.197,J==2 ? U"ЕДУ ОДИН":J==3 ? U"В БОКСЕ":U"ПРОЧИТАЛ",Accent);
    }
    // Область касания и стрелка ответа. При отправке появляется отметка.
    Plaque(M,{Touch.X,Touch.Y,91.038},1.96,1.96,.006,.98,Accent,12,Axis::Top);
    const Pen Button{M,Touch,true};
    if (Incoming)
    {
        Button.Line(.162,OLED,{{-.121,.435},{-.545,.069},{-.121,-.266}});
        Button.Line(.162,OLED,{{-.483,.069},{.056,.069},{.319,-.015},{.469,-.22},{.469,-.464}});
    }
    else Button.Line(.173,OLED,{{-.49,.002},{-.154,-.311},{.47,.398}});
}
}

inline Mesh Phone(int J)
{
    Mesh M;
    if (!J) {Mobile::Case(M);Mobile::Keychain(M);}
    if (J>=1 && J<=4) Mobile::Message(M,J);
    return M;
}
}
