// №50 «Рубеж». Ночное кафе у банка. Оси UE в см, общая точка опоры
// комнаты и стола. Мелкие предметы в локальных координатах, верх текста +X.
#pragma once
#include "PosadkaContractSet.h"

namespace PosadkaWindow::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;
constexpr Finish Linen{0xeee1c3,.84f,.001f},TicketStock{0xdeb979,.79f,.001f},
    Indigo{0x030c22,.68f,.001f},Date{0x720b05,.62f,.001f},LedgerLine{0x78816e,.82f,.001f},
    Cell{0x05101e,.11f,.008f},Aqua{0x06e9ca,.26f,.04f},Marine{0x013c45,.41f,.25f},
    Cherry{0x490d06,.41f,.005f},China{0xe4d7b8,.17f,.003f},Crema{0xb56e2e,.28f,.02f},
    Mocha{0x291005,.19f,.02f},Timber{0x58240e,.33f,.011f},Lime{0x074441,.34f,.019f},
    Marble{0x978169,.47f,.004f},Night{0x030a16,.66f,.013f},Sky{0x14253e,.14f,.04f},
    Cloud{0xbcdbee,.27f,.01f},Lit{0xffce6f,.28f,.012f},Stone{0x66717a,.78f,.027f};

inline void Rule(Mesh& M,double X,double Y,double Z,double Width,double Weight,Finish Dye)
{
    Pen{M,{X,Y,Z},true}.Line(Weight,Dye,{{-Width*.5,0.},{Width*.5,0.}});
}
inline std::u32string_view NumberText(int Number)
{
    switch (Number)
    {
    case 14:return U"14";
    case 35:return U"35";
    case 48:return U"48";
    case 71:return U"71";
    default:return {};
    }
}
}

inline Mesh Ledger()
{
    using namespace Detail;
    Mesh M;
    Shell(M,{},Axis::Top,34.,28.,.071,.38,Marine,3,.023);
    Shell(M,{0.,0.,.066},Axis::Top,33.46,27.48,.074,.19,Linen,3,.014);
    constexpr double Top=.155;
    Type(M,{11.46,0.,Top},U"РУБЕЖ",2.28,Indigo);
    Type(M,{9.,-11.,Top},U"ДК",1.21,Indigo);
    Type(M,{9.,4.,Top},U"СУММА",1.21,Indigo);
    for (int I=0;I<5;++I)
        Rule(M,8.-I*4.,0.,Top,30.09,I==0 || I==4 ? .082:.041,LedgerLine);
    constexpr int Numbers[]{14,35,48,71};
    for (int I=0;I<4;++I)
    {
        const double X=6.-I*4.;
        Type(M,{X,-11.,Top},NumberText(Numbers[I]),2.34,Indigo);
        Type(M,{X,4.,Top},I==2 ? U"35 000":U"3 500 000",2.28,Indigo);
    }
    for (double Y:{-15.,-7.,15.})
        Pen{M,{0.,Y,.152},true}.Line(.066,LedgerLine,{{0.,-8.},{0.,8.}});
    Type(M,{-10.11,0.,Top},U"ХАРОВСК   35",1.05,Indigo);
    Rule(M,-11.77,0.,Top,29.94,.051,LedgerLine);
    for (int I=0;I<38;++I)
        Rule(M,-12.38,-14.53+.261*I,Top,I%2 ? .088:.162,.59,Indigo);
    for (double S:{-1.,1.})
        Pen{M,{11.46,9.64*S,Top},true}.Star(.84,Date);
    return M;
}

inline Mesh Slider()
{
    using namespace Detail;
    Mesh M;
    // Две направляющие матовой рамки оставляют просвет 33 мм над строкой.
    for (double S:{-1.,1.})
    {
        Shell(M,{S*1.83,0.,0.},Axis::Top,33.54,.36,.112,.126,Steel,3,.032);
        Stroke(M,{S*1.83,0.,.122},.201,32.92,.031,Aqua);
        Shell(M,{0.,15.96*S,.002},Axis::Top,1.93,3.53,.131,.29,Marine,3,.043);
        Pen{M,{0.,15.9*S,.148},true}.Line(.222,Aqua,{{.37*S,-.85},{-.39*S,0.},{.37*S,.85}});
        for (double D:{-1.,1.})
            M.Part({1.26*D,16.36*S,.126},Axis::Top,0.,0.,3,{{0.,.186,0.,Trim},{.083,.13,66.,Nickel}});
    }
    return M;
}

inline Mesh Ticket(int Number)
{
    using namespace Detail;
    Mesh M;
    const auto Digits=NumberText(Number);
    if (Digits.empty() || Number==48) return M;
    Shell(M,{},Axis::Top,16.,18.,.08,.19,TicketStock,3,.018);
    Pen{M,{0.,0.,.09},true}.Line(.115,Date,{{-7.49,-8.41},{-7.49,8.41},{7.49,8.41},{7.49,-8.41},{-7.55,-8.41}});
    Type(M,{6.,0.,.095},U"БПАН",2.32,Date);
    Type(M,{2.,-4.28,.095},U"ДК",2.64,Indigo);
    Type(M,{2.,3.58,.095},Digits,3.16,Indigo);
    for (int I=-10;I<=10;++I)
        Rule(M,-.42,I*.683,.095,.41,.061,Date);
    Type(M,{-4.,0.,.095},U"35 000",2.37,Indigo);
    Type(M,{-6.89,0.,.095},U"ХАРОВСК",.88,Date);
    for (double S:{-1.,1.}) Pen{M,{6.,S*6.,.096},true}.Star(.71,Date);
    return M;
}

inline Mesh Phone()
{
    using namespace Detail;
    // Телефон из «Первого ряда», повёрнут экраном вверх, прямой вызов Вики.
    auto M=PosadkaStory::Handset::Build();
    for (auto& V:M.Vertices)
    {
        for (auto* P:{V.Position,V.Normal})
        {
            const float X=P[0],Y=P[1];
            P[0]=Y;P[1]=-P[2];P[2]=-X;
        }
        V.Position[2]+=.425f;
    }
    Type(M,{4.4,0.,.853},U"ВИКА",1.45,China);
    Type(M,{2.46,0.,.853},U"СВЯЗЬ",.65,Aqua);
    M.Part({-.48,0.,.842},Axis::Top,0.,0.,7,{{0.,1.78,0.,Marine},{.016,1.76,72.,Marine}});
    const Pen Symbol{M,{-.48,0.,.881},true};
    Symbol.Line(.181,China,{{-1.,-.31},{-.66,-.31},{-.22,-.72},{-.22,.72},{-.66,.31},{-1.,.31},{-1.,-.4}});
    for (double R:{.56,1.08})
        Symbol.Line(.14,Aqua,{{.7*R,-.69*R},{.94*R,-.29*R},{R,0.},{.94*R,.29*R},{.7*R,.69*R}});
    M.Part({-4.62,0.,.841},Axis::Top,0.,0.,6,{{0.,1.11,0.,Record},{.033,1.09,73.,Record}});
    Pen{M,{-4.62,0.,.886},true}.Line(.234,Linen,{{-.75,-.16},{-.64,.12},{-.26,.23},{.26,.23},{.64,.12},{.75,-.16}});
    return M;
}

inline Mesh Cup()
{
    using namespace Detail;
    Mesh M;
    // Фарфоровое блюдце с ободком, ручка и остывающая пенка у стенки.
    M.Part({},Axis::Top,0.,0.,12,{{0.,4.1,-87.,China},{.23,4.24,-28.,China},
        {.36,5.6,-76.,China},{1.28,7.12,-45.,China},{1.52,7.21,-4.,Marine},{1.64,7.06,66.,Marine},
        {1.57,6.72,108.,China},{.63,4.86,106.,China},{.59,4.12,91.,China}});
    M.Part({0.,0.,.59},Axis::Top,0.,0.,10,{{0.,2.66,-89.,Marine},{.31,2.77,0.,Marine},
        {.47,3.17,-53.,China},{1.73,3.65,-12.,China},{5.34,3.94,-4.,China},{5.58,3.96,-4.,Marine},
        {6.21,4.,0.,Marine},{6.41,4.03,-5.,China},{6.59,3.94,46.,China},{6.64,3.77,90.,China},
        {6.51,3.61,135.,China},{5.63,3.56,177.,China},{5.42,3.49,122.,Crema},
        {5.31,3.32,107.,Crema},{5.29,3.18,90.,Mocha}});
    Tube(M,China,.56,10,2.82,{{0.,3.6,6.11},{0.,6.57,6.06},{0.,6.3,3.89},{0.,3.11,1.96}});
    Noise G{5001};
    for (int I=0;I<71;++I)
    {
        const double A=G.Next()*4.56-.7,R=2.48+.71*G.Next(),D=.018+G.Next()*.132;
        Pen{M,{R*std::sin(A),R*std::cos(A),5.897},true}.Line(D,Crema,{{0.,0.},{D*.64,.044}});
    }
    return M;
}

namespace Detail
{
inline void Foot(Mesh& M,double Y)
{
    M.Part({73.,Y,0.},Axis::Top,0.,0.,7,{{0.,22.,-82.,Rubber},{1.14,22.1,0.,Panel},
        {1.78,21.61,51.,Trim},{2.41,18.,75.,Trim},{3.91,9.,78.,Steel},{5.1,6.6,64.,Trim},
        {7.,5.,24.,Brass},{8.,4.4,41.,Brass},{91.,4.4,0.,Panel},{91.18,5.,-61.,Brass},
        {93.4,5.3,0.,Brass},{94.,12.,-79.,Wire},{95.8,12.,0.,Trim}});
    for (double D:{-1.,1.}) for (double S:{-1.,1.})
        M.Part({73.+D*10.,Y+S*10.,2.84},Axis::Top,0.,0.,2,
            {{0.,.86,-34.,Wire},{.51,.84,0.,Steel},{.7,.69,46.,Nickel}});
}
inline void Condiments(Mesh& M)
{
    // Конверты с сахаром, жестяная салфетница и потёртый номерок столика.
    Shell(M,{87.,-67.,100.},Axis::Top,17.,7.,10.,.84,Marine);
    for (int I=0;I<5;++I)
        Shell(M,{87.+I*.54,-67.,109.81},Axis::Top,14.2,.39,4.7+I*.54,.13,Linen,2,.023);
    Stroke(M,{83.34,-67.,104.82},.37,13.,7.,Brass);
    Type(M,{83.11,-67.,104.82},U"35",4.63,Indigo,false);
    for (int I=0;I<3;++I)
    {
        const auto K=M.Vertices.size();
        Shell(M,{},Axis::Top,3.,9.42,.83,.37,I ? China:TicketStock);
        Type(M,{0.,0.,.85},U"САХАР",.54,Indigo);
        for (double S:{-4.1,4.1}) for (int J=0;J<3;++J)
            Rule(M,S+.11*J,0.,.85,2.56,.04,LedgerLine);
        Yaw(M,K,{74.+2.*I,-68.+5.*I,100.},-12.+I*9.);
    }
}
}

inline Mesh Table()
{
    using namespace Detail;
    Mesh M;
    for (double S:{-1.,1.}) Foot(M,S*53.);
    Tube(M,Brass,2.41,10,0.,{{73.,-53.,27.},{73.,53.,27.}});
    Shell(M,{73.,0.,95.73},Axis::Top,180.,78.,3.72,4.,Timber,5,.37);
    Shell(M,{73.,0.,98.48},Axis::Top,180.,78.,.57,4.,Brass,5,.18);
    Shell(M,{73.,0.,99.03},Axis::Top,179.94,77.94,.941,3.97,Lacquer,5,.29);
    Noise G{5003};
    // Ламинированная вишня, полировка на местах посетителей, чистый стык под листом.
    Drapery(M,82,47,[](double U,double V)
    {
        const double X=(V-.5)*77.6,D=std::max(0.,std::abs(X)-34.7);
        return Point{73.+X,(U-.5)*2.*(85.7+std::sqrt(std::max(.0,16.81-D*D))),100.};
    },[&](double U,double V)
    {
        auto F=Timber;
        const double Streak=.073*std::sin(74.*V+1.73*std::cos(14.*U+V*5.4));
        F.Rough=float(.42+.045*G.Next()-.11*std::sin(Pi*U));
        return Shade(F,.94+Streak+.11*G.Next()+.077*std::sin(24.*V+U*4.));
    });
    for (double S:{-1.,1.})
    {
        const Pen Draw{M,{S<0. ? 57.:88.,S*61.,100.014},true};
        for (int I=0;I<64;++I)
        {
            const double A=I*Pi/32.,R=4.+G.Next()*.16;
            if (G.Next()<.24) continue;
            Draw.Line(.054+.117*G.Next(),I%3 ? Elm:Scratch,
                {{R*std::cos(A),R*std::sin(A)},{R*std::cos(A+.09),R*std::sin(A+.09)}});
        }
        for (int J=0;J<42;++J)
        {
            const double Y=G.Next()*31.-15.5,X=G.Next()*23.-11.;
            Draw.Line(.037+.024*G.Next(),J%4 ? Grain:Scratch,{{Y,X},{Y+1.,X+.12},{Y+1.+4.*G.Next(),X+.14}});
        }
    }
    Condiments(M);
    return M;
}

namespace Detail
{
inline void Bank(Mesh& M)
{
    // Улица за витриной настоящей глубины. Буквы и рамы фасада видны и сбоку.
    const auto A=M.Vertices.size();
    Stroke(M,{417.,0.,160.},14.,1056.,380.,Stone);
    for (int I=-15;I<=15;++I)
    {
        const double Y=I*33.7;
        Stroke(M,{407.,Y,237.},7.,33.2,106.,Shade(Stone,.77+.15*std::sin(3.46*I)));
        Stroke(M,{407.,Y,29.},7.,33.2,83.,Panel);
        Stroke(M,{407.,Y,130.},7.,32.87,119.,I%3 ? Sky:Night);
        Stroke(M,{401.,Y+16.,128.},3.,1.71,114.,Trim);
    }
    for (double H:{72.,186.,273.}) Stroke(M,{401.,0.,H},11.,1030.,6.,Steel);
    for (double S:{-1.,1.})
    {
        Shell(M,{408.,S*47.,89.},Axis::Face,92.,180.,8.3,1.76,Panel);
        Plaque(M,{400.,S*47.,97.},82.,149.,1.8,1.5,Cell);
        Tube(M,Brass,1.95,8,5.,{{399.,S*12.,116.},{391.,S*12.,116.},{391.,S*12.,78.},{399.,S*12.,78.}});
        Stroke(M,{397.,S*47.,129.},2.4,88.,4.81,Marine);
        for (int I=0;I<12;++I)
        {
            const double Y=S*(122.+22.*I);
            Stroke(M,{399.,Y,128.},3.,1.52,111.,Wire);
            Pen{M,{402.82,Y,126.}}.Line(.78,I%4 ? Stone:Cloud,{{-5.,42.},{6.,47.}});
        }
        Stroke(M,{395.,S*199.,245.},19.,22.,127.,Wire);
    }
    Shell(M,{405.,0.,225.},Axis::Face,225.,57.,12.,5.,Marine,4,1.);
    Plaque(M,{393.21,0.,225.},220.,52.,.81,3.9,Cloud);
    Plaque(M,{392.56,0.,225.},217.,49.,.91,3.1,Night);
    for (int I=0;I<3;++I)
        Type(M,{391.4-.81*I,0.,224.+.5*I},U"РУБЕЖ",36.,I==2 ? Cloud:I ? Jade:Panel,false);
    for (double S:{-1.,1.}) for (int J=0;J<3;++J)
        Stroke(M,{391.1,97.*S,215.+10.*J},1.46,5.,5.,J==1 ? Cloud:Aqua);
    Type(M,{396.,0.,157.},U"БАНК",16.,China,false);
    Yaw(M,A,{},180.);
    Stroke(M,{-294.,0.,-11.},251.,1008.,8.,Panel);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-295.,S*510.,137.},259.,12.,338.,Night);
        Stroke(M,{-295.,S*189.,-2.},16.,94.,2.,Trim);
        Tube(M,Wire,3.9,9,0.,{{-281.,S*178.,-7.},{-281.,S*178.,332.}});
        Tube(M,Steel,5.61,10,0.,{{-281.,S*178.,-7.},{-281.,S*178.,84.}});
    }
    Stroke(M,{-295.,0.,341.},261.,1018.,8.,Night);
}

inline void Glazing(Mesh& M)
{
    // Импосты за краями вывески, середина открыта для последнего наезда.
    Stroke(M,{-191.,0.,51.},18.,490.,106.,Lime);
    Stroke(M,{-191.,0.,295.},18.,490.,52.,Lime);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-191.,216.*S,182.},18.,58.,179.,Timber);
        for (double Y:{132.,187.})
        {
            Stroke(M,{-183.,Y*S,187.},11.6,5.3,170.,Panel);
            Stroke(M,{-176.7,Y*S,187.},1.32,1.87,168.,Brass);
        }
        for (int J=0;J<3;++J)
            Stroke(M,{-180.,S*158.,247.+J*4.5},8.,47.,.87,Trim);
        Tube(M,Brass,.31,6,0.,{{-176.,S*174.,268.},{-176.,S*174.,165.}});
        Tube(M,Brass,.86,7,0.,{{-176.,S*174.,165.},{-176.,S*174.,158.}});
        Stroke(M,{-174.,S*214.,191.},7.,16.,242.,Lacquer);
    }
    for (double H:{104.,269.}) Stroke(M,{-182.,0.,H},13.,384.,5.4,Panel);
    Shell(M,{-181.,0.,97.},Axis::Top,399.,37.,6.5,1.62,Timber,3,.52);
    for (int I=-12;I<=12;++I)
    {
        const double Y=14.*I;
        Shell(M,{-165.,Y,19.},Axis::Top,10.53,14.2,55.,2.7,Seam,2,1.);
        for (double Z:{25.,68.}) Tube(M,Trim,3.18,7,0.,{{-165.,Y-7.,Z},{-165.,Y-5.,Z}});
    }
    for (double Z:{25.,68.}) Tube(M,Steel,2.71,8,0.,{{-165.,-200.,Z},{-165.,200.,Z}});
}

inline void Building(Mesh& M)
{
    Noise G{5004};
    Stroke(M,{220.,0.,-4.18},826.,500.,8.,Elm);
    for (int I=0;I<26;++I) for (int J=0;J<16;++J)
    {
        const auto F=((I+J)%2) ? Marble:FramePaint;
        Stroke(M,{-176.+I*31.5,-232.5+J*31.,-1.},31.29,30.76,2.,Shade(F,.64+.22*G.Next()));
    }
    Stroke(M,{222.,0.,324.},836.,508.,8.,Timber);
    Stroke(M,{633.,0.,159.},14.,500.,322.,Lime);
    for (int I=0;I<8;++I)
    {
        const double X=-157.+107.*I;
        Stroke(M,{X,0.,309.},15.,503.,22.,Elm);
        Stroke(M,{X,0.,298.},16.,493.,1.5,Brass);
    }
    for (double S:{-1.,1.})
    {
        Stroke(M,{220.,253.*S,157.},839.,10.,330.,S<0. ? Lime:Timber);
        for (int I=0;I<51;++I)
            Stroke(M,{-181.+I*16.,244.*S,59.},15.76,9.1,118.,Shade(Elm,.59+.53*G.Next()));
        for (double H:{9.,116.,284.})
        {
            Stroke(M,{221.,239.*S,H},833.,9.,9.,Lacquer);
            Stroke(M,{221.,234.*S,H},833.,1.4,2.,Brass);
        }
        for (int I=0;I<8;++I)
        {
            const double X=-139.+105.*I;
            Stroke(M,{X,S*244.,204.},6.,11.,179.,Elm);
            Stroke(M,{X,S*237.,204.},2.,4.,172.,Brass);
        }
        // Скамьи с раздельными подушками, кантом и утяжками.
        for (double X:{31.,258.,485.})
        {
            Shell(M,{X,S*219.,0.},Axis::Top,49.,192.,41.,3.7,Elm,3,1.);
            Shell(M,{X,S*219.,39.},Axis::Top,51.,191.,10.,4.1,Cherry,4,2.2);
            Tube(M,Lace,.51,7,0.,{{X-91.,S*193.5,45.},{X+91.,S*193.5,45.}});
            for (int I=-5;I<=5;++I)
            {
                const double U=X+16.7*I;
                Shell(M,{U,S*233.,44.},Axis::Top,13.47,16.93,62.,5.9,Shade(Cherry,.79+.17*G.Next()),3,2.2);
                Tube(M,Dull,.95,7,0.,{{U,S*226.,78.},{U,S*227.,78.}});
            }
        }
    }
    Shell(M,{627.,0.,111.},Axis::Face,145.,221.,13.,2.8,Marine);
    for (double S:{-1.,1.})
    {
        Plaque(M,{614.,34.*S,143.},59.,131.,2.,1.79,Cell);
        Tube(M,Brass,1.49,7,4.,{{613.,S*13.,113.},{607.,S*13.,113.},{607.,S*13.,79.},{613.,S*13.,79.}});
    }
}

inline void Bar(Mesh& M)
{
    // Доска с меню, оттиск местного клуба и полка со стаканами.
    const auto K=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Face,141.,112.,8.,2.1,Timber,3,.78);
    Plaque(M,{-7.83,0.,0.},134.,105.,1.21,1.65,Bottle);
    Type(M,{-9.16,0.,33.},U"КАФЕ  35",13.6,Light,false);
    for (int I=0;I<3;++I)
    {
        const double H=9.-21.*I;
        Type(M,{-9.16,-26.,H},I==0 ? U"КОФЕ":I==1 ? U"ЧАЙ":U"ПИРОГ",10.,China,false);
        Type(M,{-9.16,38.,H},I==0 ? U"120":I==1 ? U"60":U"85",9.,TicketStock,false);
    }
    Yaw(M,K,{-73.,235.,195.},90.);
    const auto L=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Face,131.,61.,6.,4.1,Indigo,4,1.3);
    Plaque(M,{-5.81,0.,0.},125.,55.,1.63,3.,Marine);
    Type(M,{-7.57,-11.,8.},U"БПА",22.,China,false);
    Type(M,{-7.57,31.3,8.},U"Н",22.,Scarlet,false);
    Type(M,{-7.57,0.,-14.},U"ХАРОВСК",9.4,Linen,false);
    for (double D:{-1.,1.}) Pen{M,{-7.59,D*51.,6.}}.Star(6.,Lit);
    Yaw(M,L,{-62.,-237.,203.},-90.);
    Stroke(M,{-62.,-220.,138.},184.,42.,5.,Timber);
    for (int I=0;I<12;++I)
    {
        const double X=-133.+I*13.;
        M.Part({X,-212.,140.49},Axis::Top,0.,0.,4,{{0.,3.61,-83.,China},{1.,3.81,-6.,China},
            {9.,4.4,-6.,I%3 ? China:Marine},{9.41,4.37,43.,China},
            {9.52,4.17,90.,China},{9.2,3.81,155.,China},{4.,3.2,177.,Stone}});
    }
}

inline void Pendant(Mesh& M,Point P,double H)
{
    Tube(M,Wire,.68,8,0.,{{P.X,P.Y,P.Z+19.},{P.X,P.Y,320.}});
    M.Part(P,Axis::Top,0.,0.,8,{{1.,H-.61,-81.,China},{1.,H,-79.,Brass},
        {2.61,H,-2.,Brass},{3.41,H-.6,32.,Marine},{5.61,H-.97,12.,Marine},
        {13.7,H*.58,37.,Marine},{15.31,5.11,55.,Marine},{17.,4.11,32.,Brass},
        {19.,4.16,8.,Brass},{20.1,3.32,43.,Panel},{21.,2.46,58.,Panel}});
    M.Part(P,Axis::Top,0.,0.,6,{{.14,1.64,-80.,Light},{.41,3.27,-51.,Lit},
        {1.64,4.21,-21.,Light},{3.,4.3,0.,Light}});
}

inline void Lights(Mesh& M)
{
    for (double S:{1.,-1.}) Pendant(M,{70.,S*66.,236.},16.);
    Pendant(M,{-70.,195.,208.},11.);
    // Гирлянда поверх витрины, провисает между коваными кронштейнами.
    for (int I=-14;I<=14;++I)
    {
        const double T=(I+14)%7;
        const Point P{-163.,I*12.5,289.-T*(7.-T)*.95};
        if (I<14)
        {
            const auto Next=(I+15)%7;
            Tube(M,Wire,.41,6,0.,{P,{-163.,P.Y+12.5,289.-Next*(7.-Next)*.95}});
        }
        if (!T) Tube(M,Brass,.86,6,0.,{P,{-181.,P.Y,P.Z}});
        M.Part(P,Axis::Bottom,0.,0.,3,{{0.,1.,-45.,Panel},{3.,1.25,-9.,Brass},{4.,1.26,0.,Trim},
            {5.,2.31,-34.,Lit},{6.8,2.54,0.,Light},{8.3,1.71,38.,Light},{8.93,.78,76.,Light}});
    }
}
}

inline Mesh Room()
{
    Mesh M;
    Detail::Building(M); Detail::Bank(M);
    Detail::Glazing(M); Detail::Bar(M); Detail::Lights(M);
    return M;
}
}
