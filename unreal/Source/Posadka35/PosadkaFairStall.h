// Ярмарка у Пустораменской. См UE, лицевая сторона −X, ноль на покрытии.
// Статические секции MI_1, одни и те же вершины для мира и контроля в P35M.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaFair::Set
{
using PosadkaStory::Handset::Mesh;
namespace Kiosk
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaStarlet::Room::Craft::Yaw;
constexpr Finish Paint{0x0b4644,.47f,.17f},Dark{0x042327,.55f,.19f},Aqua{0x137476,.39f,.14f},
    Cream{0xe4be78,.83f,.011f},Faded{0x8c1109,.79f,.008f},Cherry{0xb21407,.35f,.06f},
    Sun{0xffb027,.32f,.05f},Globe{0xfff3bc,.21f,.013f},Rust{0x6b230e,.78f,.11f},
    Violet{0x1e153c,.91f,.01f},Coral{0xf03621,.83f,.01f},Denim{0x071423,.91f,.01f},
    Lining{0x172132,.79f,.02f},Piping{0x9c3511,.47f,.01f};

inline void Slope(Mesh& M,std::size_t Begin,Point P,double Angle)
{
    const double A=Angle*Pi/180.,C=std::cos(A),S=std::sin(A);
    for (auto J=Begin;J<M.Vertices.size();++J)
    {
        auto& V=M.Vertices[J];
        for (auto* At:{V.Position,V.Normal})
        {
            const double X=At[0],Z=At[2];
            At[0]=float(X*C-Z*S); At[2]=float(Z*C+X*S);
        }
        V.Position[0]+=float(P.X);
        V.Position[1]+=float(P.Y);
        V.Position[2]+=float(P.Z);
    }
}

// У ткани есть изнанка. Обе стороны повторяют мягкую складку по шву.
inline void Canvas(Mesh& M,Point A,Point B,Point C,Point D,Finish F)
{
    const auto N=Unit(Cross(Minus(D,B),Minus(C,A)));
    const auto K=Mesh::Index(M.Vertices.size());
    // Прослойка 1.6 мм между лицом и подкладкой исключает совпадающие
    // треугольники. Швы соседних полос перемещаются строго по одной оси.
    const Point Offset=std::abs(N.Z)>.8 ? Point{0.,0.,N.Z>0. ? .08:-.08}
                                           :Point{N.X>0. ? .08:-.08,0.,0.};
    for (double S:{1.,-1.}) for (Point P:{A,B,C,D}) M.Add(Plus(P,Scale(Offset,S)),Scale(N,S),F);
    M.Indices.insert(M.Indices.end(),{K,K+1,K+2,K,K+2,K+3,K+4,K+6,K+5,K+4,K+7,K+6});
}

inline void Canopy(Mesh& M)
{
    for (int I=-6;I<=6;++I)
    {
        const Finish F=I%2 ? Cream:Faded;
        const auto Roof=[&](int J,int H)
        {
            const double U=J/5.,V=H/6.,T=std::sin(Pi*U),R=std::sin(Pi*V);
            return Point{-100.+201.*V,24.*(I+U-.5),251.+42.*V-(2.6+.86*T)*R+.73*T};
        };
        const auto End=[&](int J,bool Rim)
        {
            const double U=J/8.,L=std::sin(Pi*U),B=Rim ? 1.:0.;
            return Point{-101.2-.86*L-.56*B,24.*(I+U-.5),237.-8.7*L+.65*std::cos(4.*I)+1.84*B};
        };
        for (int J=0;J<5;++J) for (int H=0;H<6;++H)
            Canvas(M,Roof(J,H),Roof(J+1,H),Roof(J+1,H+1),Roof(J,H+1),F);
        for (int J=0;J<8;++J)
        {
            const auto Top=[&](int K)
            {
                return Point{-100.,24.*(I+K/8.-.5),251.+.73*std::sin(Pi*K/8.)};
            };
            Canvas(M,Top(J),Top(J+1),End(J+1,true),End(J,true),F);
            Canvas(M,End(J,true),End(J+1,true),End(J+1,false),End(J,false),Gilt);
        }
    }
    for (double Y:{-156.,156.,-50.,50.})
        Tube(M,Steel,1.86,9,0.,{{-99.,Y,248.},{100.,Y,289.4}});
    Tube(M,Paint,2.16,10,0.,{{-100.,-156.,248.},{-100.,156.,248.}});
    for (double S:{-1.,1.})
    {
        Tube(M,Steel,1.4,8,0.,{{-47.,145.*S,184.},{-97.,145.*S,248.}});
        Tube(M,Trim,1.46,8,0.,{{-76.,87.*S,315.},{42.,87.*S,281.}});
        Tube(M,Paint,2.34,9,0.,{{-77.,87.*S,243.},{-77.,87.*S,320.}});
        Tube(M,Trim,1.36,8,0.,{{-68.,145.*S,208.},{4.,145.*S,269.}});
    }
    Tube(M,Steel,2.,10,0.,{{100.,-155.,289.4},{100.,155.,289.4}});
    Tube(M,Paint,2.15,9,0.,{{-76.,-150.,250.},{-76.,150.,250.}});
    // Гирлянда между стойками. Кабель провисает под стеклянными колбами.
    const auto Hook=[](int I){return Point{-66.,I*20.8,218.+.29*I*I};};
    for (int I=-7;I<7;++I)
    {
        const Point A=Hook(I),B=Hook(I+1);
        Tube(M,Rubber,.47,6,0.,{A,B});
        if (I==-7) continue;
        M.Part(A,Axis::Bottom,0.,0.,3,{{0.,1.08,-81.,Wire},{2.7,1.59,-11.,Ebony},
            {3.8,1.57,6.,Brass},{5.5,2.49,-49.,Light},{7.2,2.63,14.,Globe},
            {8.57,2.09,42.,Globe},{9.61,.81,79.,Globe}});
    }
}

inline void Sign(Mesh& M)
{
    Shell(M,{-78.,0.,301.},Axis::Face,245.,66.,8.,13.,Dark,5,1.72);
    Plaque(M,{-86.,0.,301.},241.,63.,1.,11.4,Gilt,6);
    Plaque(M,{-87.,0.,301.},237.,59.,1.31,10.,Cherry,6);
    Plaque(M,{-88.31,0.,301.},230.,48.,.76,7.,Maroon,5);
    const Pen Shadow{M,{-89.16,0.,300.}};
    Shadow.Text(U"КАССА",34.,Gilt,0.,.232);
    Pen{M,{-89.24,0.,301.}}.Text(U"КАССА",34.,Globe,0.,.156);
    for (double S:{-1.,1.})
    {
        Pen{M,{-89.28,S*97.,301.}}.Star(13.7,Sun);
        Pen{M,{-89.43,S*97.,301.}}.Star(9.1,Globe);
        for (int I=-10;I<=10;++I)
        {
            M.Part({-88.27,I*10.4,301.+S*26.46},Axis::Face,0.,0.,2,{
                {0.,1.9,-79.,Brass},{.52,1.88,23.,Dull},{.81,1.46,12.,Globe},{1.93,.69,68.,Globe}});
        }
    }
}

inline void Cabinet(Mesh& M,double Y)
{
    // Лицевая врезка с мягким подвесом и коническим диффузором.
    Shell(M,{-22.,Y,151.},Axis::Face,48.,81.,41.,3.26,Ebony,4,1.14);
    Plaque(M,{-63.,Y,151.},45.2,78.4,1.,2.11,Panel);
    Plaque(M,{-64.,Y,151.},43.4,76.6,.52,1.81,Felt);
    for (int I=0;I<2;++I)
    {
        const double R=I ? .62:1.,Z=I ? 171.:137.;
        M.Part({-64.43,Y,Z},Axis::Face,0.,0.,11,{
            {0.,19.41*R,-68.,Steel},{.46,19.7*R,34.,Trim},{.67,18.2*R,81.,Wire},
            {.83,17.9*R,81.,Bakelite},{.83,16.2*R,89.,Bakelite},{1.63,15.2*R,28.,Foam},
            {2.04,14.58*R,88.,Lip},{1.63,13.67*R,129.,Wire},{.92,13.23*R,147.,Foam},
            {.82,12.33*R,103.,Panel},{.62,6.51*R,97.,Foam},{.99,5.43*R,67.,Wire},
            {2.46,4.01*R,46.,Lip},{2.91,1.67*R,77.,Panel}});
        for (int J=0;J<8;++J)
            Plaque(M,{-65.25,Y+17.1*R*std::cos(J*Pi/4.),Z+17.1*R*std::sin(J*Pi/4.)},
                1.04,1.04,.49,.52,Steel,2);
    }
    for (double S:{-1.,1.})
    {
        Plaque(M,{-64.52,Y+S*16.9,183.4},6.27,6.27,.82,3.13,Wire);
        Plaque(M,{-65.34,Y+S*16.9,183.4},5.13,5.13,.21,2.55,Felt);
    }
    Plaque(M,{-64.52,Y,114.61},12.,2.43,.36,.52,Brass);
    Pen{M,{-64.96,Y,114.61}}.Text(U"35",1.47,Ebony);
    Tube(M,Rubber,.58,7,4.,{{-23.,Y,124.},{-12.,Y,120.},{-16.,Y*.77,111.3},{-22.,Y*.68,95.}});
}

inline void Poster(Mesh& M,Point At,double Angle,bool Sunset)
{
    const auto Start=M.Vertices.size();
    const Finish Ground=Sunset ? Violet:Dark,Face=Sunset ? Coral:Sun;
    Stroke(M,{.37,0.,0.},.74,77.,90.,Ground);
    Pen{M,{-.04,0.,35.8}}.Text(U"ХАРОВСК",6.3,Cream,.16);
    Plaque(M,{-.021,0.,7.3},46.,46.,.088,23.,Face,7);
    for (int I=0;I<9;++I)
        Stroke(M,{-.14,0.,-13.5+I*2.53},.045,49.,1.71-.16*I,Ground);
    const Pen Road{M,{-.21,0.,0.}};
    // Контур низкого хетчбэка и выступающие арки силуэта.
    Road.Line(1.71,Cream,{{-33.,-11.},{-31.,1.},{-28.,5.},{-27.,14.},{-5.,14.},{8.,4.},{25.,2.},{32.,-.6},{34.,-10.}});
    Road.Line(1.4,Cream,{{-28.,3.4},{8.,3.4}});
    Road.Line(1.15,Cream,{{-10.,3.4},{-13.,14.}});
    Road.Line(1.71,Cream,{{-33.,-10.2},{34.,-10.2}});
    for (double S:{-1.,1.})
    {
        Plaque(M,{-.23,19.*S,-6.6},13.7,13.7,.18,6.85,Ground,5);
        Plaque(M,{-.41,19.*S,-6.6},11.,11.,.08,5.5,Cream,4);
        Plaque(M,{-.49,19.*S,-6.6},8.9,8.9,.08,4.45,Ground,4);
        Pen{M,{-.62,19.*S,-6.6}}.Star(4.1,Cream);
        for (double U:{-1.,1.}) Plaque(M,{-.08,36.*S,42.*U},1.27,1.27,.22,.635,Nickel,2);
    }
    const Pen Local{M,{-.09,0.,-27.}};
    Local.Line(2.6,Cream,{{-21.,7.},{-31.,7.},{-31.,-7.},{-23.,-7.},{-21.,-5.},{-21.,-1.},{-23.,.7},{-31.,.7}});
    Local.Line(2.6,Cream,{{-16.,-8.},{-16.,7.},{-6.,7.},{-6.,-8.}});
    Local.Text(U"  А ",14.5,Cream,0.,.18);
    Local.Line(2.6,Cream,{{17.,8.},{17.,-8.}});
    Local.Line(2.6,Cream,{{17.,0.},{27.,0.}});
    Local.Line(2.6,Cream,{{27.,8.},{27.,-8.}});
    Local.Line(.8,Face,{{-32.,-11.},{30.,-11.}});
    Yaw(M,Start,At,Angle);
}

inline void Frame(Mesh& M)
{
    // Утяжелённые пятки, пол по лагам, каркас из окрашенной трубы.
    for (double S:{-1.,1.})
    {
        for (double X:{-66.,90.})
        {
            Shell(M,{X,S*143.,0.},Axis::Top,18.,22.,4.76,1.48,Trim,2,.39);
            Shell(M,{X,S*143.,4.76},Axis::Top,12.,13.6,10.,.86,Dark,2,.29);
            Shell(M,{X,S*143.,14.},Axis::Top,7.,7.,X<0. ? 239.:272.,.89,Paint,2,.32);
            for (double Z:{15.,92.,208.}) Plaque(M,{X,S*143.,Z},8.4,8.4,6.,1.33,Steel,2,Axis::Top);
        }
        Stroke(M,{10.,143.*S,5.67},168.,7.2,4.8,Dark);
        Stroke(M,{14.,143.*S,55.},149.,4.8,88.,Paint);
        Stroke(M,{14.,143.*S,104.},149.,7.,6.,Dark);
        Tube(M,Steel,2.,9,0.,{{-65.,143.*S,213.},{91.,143.*S,213.}});
        Tube(M,Paint,2.68,10,0.,{{89.,143.*S,158.},{32.,143.*S,213.}});
        Tube(M,Dark,1.47,8,0.,{{-65.,143.*S,15.},{89.,143.*S,96.}});
        for (int I=0;I<8;++I)
            Stroke(M,{-52.+I*18.5,S*145.81,55.},17.89,.82,84.,I%2 ? Dark:Paint);
    }
    for (int I=0;I<11;++I)
        Stroke(M,{-65.+15.*I,0.,10.22},14.81,286.,4.63,I%3 ? Grain:Elm);
    // Сплошные створки с нащельниками. Плакаты закреплены поверх рёбер.
    Stroke(M,{94.6,0.,146.},4.,289.,272.,Dark);
    for (int I=-7;I<=7;++I)
    {
        Stroke(M,{91.67,I*18.7,145.8},2.31,18.46,271.,I%3 ? Paint:Dark);
        Stroke(M,{97.2,I*18.7,145.8},2.14,1.97,271.,I%3 ? Paint:Dark);
    }
    for (double Z:{15.,88.,235.,281.}) Stroke(M,{89.,0.,Z},5.,286.,6.,Dark);
    for (double S:{-1.,1.}) Poster(M,{90.1,54.*S,163.},0.,S<0.);
    // Стойка из шпунта с затёртым плинтусом и передним отбойником.
    Stroke(M,{-61.,0.,56.},13.,277.,94.,Dark);
    for (int I=-9;I<=9;++I)
    {
        const double Y=14.5*I;
        Plaque(M,{-67.,Y,55.},14.16,83.,2.6,.95,I%3 ? Paint:Jade,1);
        for (double H:{19.,88.}) Plaque(M,{-69.6,Y,H},1.45,1.45,.34,.725,Steel,2);
    }
    for (double Z:{12.,96.}) Stroke(M,{-69.9,0.,Z},4.1,279.,6.3,Dark);
    Tube(M,Trim,2.42,10,5.,{{-68.,-136.,23.},{-77.,-136.,23.},{-77.,136.,23.},{-68.,136.,23.}});
    Shell(M,{-48.,0.,102.},Axis::Top,277.,67.,8.5,3.53,Elm,3,1.1);
    Plaque(M,{-81.2,0.,106.3},271.,5.4,.89,1.72,Dull);
    // Масляные полосы, сколы древесины, узкая линия краски под рейкой.
    Noise Rng{314};
    for (int I=0;I<120;++I)
    {
        const double Y=(Rng.Next()-.5)*249.,X=(Rng.Next()-.5)*60.-48.;
        const double L=.8+8.*Rng.Next();
        Pen{M,{X,Y,110.53},true}.Line(.091+.19*Rng.Next(),I%4 ? Grain:Scratch,{{-L,.44},{0.,0.},{L,.12}});
    }
    for (int I=0;I<112;++I)
    {
        const double Y=(Rng.Next()-.5)*265.,Z=15.59+76.*Rng.Next();
        // Порядок вычисления аргументов функции различается у компиляторов.
        const double Length=2.+6.*Rng.Next();
        const double Width=.083+.23*Rng.Next();
        Pen{M,{-69.68,Y,Z}}.Line(Width,I%4 ? Dark:Scratch,{{0.,0.},{.21,1.},{.11,Length}});
    }
    // Наружная эмалированная табличка.
    Plaque(M,{-69.88,-38.,59.},116.,53.,1.75,6.,Brass);
    Plaque(M,{-71.63,-38.,59.},112.7,49.7,.77,4.6,Maroon);
    Pen{M,{-72.51,-38.,72.4}}.Text(U"ХАРОВСК",10.13,Cream,.11,.156);
    Pen{M,{-72.51,-38.,49.}}.Text(U"35",21.7,Gilt,.11,.176);
    for (double S:{-1.,1.}) Pen{M,{-72.51,-38.+35.*S,49.}}.Star(7.1,Cream);
}

inline void Register(Mesh& M)
{
    // Касса с катушкой, клавишами и выдвинутым ящиком.
    const auto Begin=M.Vertices.size();
    Shell(M,{},Axis::Top,39.8,41.2,9.17,2.1,Panel,3,.88);
    Shell(M,{-14.8,0.,.83},Axis::Top,36.,31.,7.62,1.1,Ebony,2,.42);
    Shell(M,{-30.,0.,4.6},Axis::Face,38.,8.5,1.38,1.19,Lip,3,.31);
    Disk(M,{-31.38,0.,4.6},1.61,.58,Nickel,4);
    Stroke(M,{-32.,0.,4.6},.15,1.94,.34,Glass);
    Shell(M,{2.,0.,9.15},Axis::Top,35.,36.4,5.8,2.31,Ivory,4,.82);
    Shell(M,{12.,0.,14.74},Axis::Top,34.,15.,9.57,1.82,Porcelain,3,.42);
    Shell(M,{5.,-4.,20.},Axis::Face,22.,5.7,1.1,.64,Bakelite,2,.29);
    Pen{M,{3.81,-4.,20.}}.Text(U"250 00",2.86,Light,.12);
    Stroke(M,{7.44,10.3,24.29},1.3,9.1,.42,Wire);
    const auto Slip=M.Vertices.size();
    Stroke(M,{.04,0.,4.1},.11,8.,8.51,Paper);
    Pen{M,{-.08,0.,5.4}}.Text(U"035",1.4,Ink);
    for (int I=0;I<4;++I) Stroke(M,{-.07,0.,1.15+.71*I},.07,5.46-I%2,.23,Ink);
    Slope(M,Slip,{7.42,10.3,24.31},-18.);
    for (int I=-3;I<=3;++I)
        for (int J=0;J<4;++J)
            Plaque(M,{-13.+4.3*J,4.21*I,14.86},3.7,3.52,1.68,.51,
                I==3 ? (J ? Lip:Cherry):(I<0 ? Sheet:Bakelite),2,Axis::Top);
    Yaw(M,Begin,{-46.,-36.,110.5},-6.);
    Tube(M,Wire,.54,7,5.,{{-24.,-38.,119.},{-9.,-38.,110.},{-13.,-33.,36.}});
}

inline void Broken(Mesh& M)
{
    // Сорвало правую направляющую. Задняя скоба зацепилась за рейку,
    // а наружный угол лёг на сломанный кронштейн. Внутри застрял билет.
    for (double S:{-1.,1.})
    {
        Plaque(M,{-72.,24.+S*20.,95.4},6.,14.,2.8,1.,Trim);
        for (double Z:{93.,98.}) Plaque(M,{-74.8,24.+S*20.,Z},1.89,1.89,.44,.945,Steel,2);
    }
    Tube(M,Trim,1.28,9,1.6,{{-71.,4.,94.},{-86.,4.,94.},{-91.,4.,83.}});
    Tube(M,Rust,1.19,9,1.6,{{-71.,44.,94.},{-81.,44.,91.},{-90.,55.,63.}});
    const auto Begin=M.Vertices.size();
    Shell(M,{-12.,0.,0.},Axis::Top,46.,24.,1.4,2.6,Trim,4,.38);
    Plaque(M,{-12.,0.,1.34},43.,21.,.19,1.6,Bakelite,3,Axis::Top);
    for (double S:{-1.,1.}) Stroke(M,{-11.74,S*22.,3.05},23.,1.48,5.3,Steel);
    Stroke(M,{-1.,0.,2.83},1.1,43.,4.2,Wire);
    const auto End=[](int I,int H)
    {
        constexpr double U[]{-22.,-16.,-4.,7.,11.,15.,17.,18.,22.};
        constexpr double V[]{5.8,5.8,5.8,4.7,2.25,4.35,1.6,3.8,3.1};
        return Point{-23.51-(I>=4 ? H*(I-3)*.39:0.),U[I],H ? V[I]:.47};
    };
    for (int I=0;I<8;++I)
        Canvas(M,End(I,0),End(I,1),End(I+1,1),End(I+1,0),I>=4 ? Rust:Steel);
    for (int I=0;I<3;++I)
    {
        const auto Start=M.Vertices.size();
        Stroke(M,{0.,0.,0.},9.,15.,.1,I%2 ? Lace:Paper);
        Pen{M,{0.,0.,.09},true}.Text(U"250",2.2,Maroon);
        Stroke(M,{-1.,5.,.11},5.,.36,.06,Maroon);
        Yaw(M,Start,{-17.7,4.*I-13.,1.59+I*.15},-7.+I*9.);
    }
    // Наклон вокруг наружного крепления, затем разворот полотна поперёк скобы.
    Slope(M,Begin,{},46.);
    constexpr double C=.9860133,S=.16666667;
    for (auto J=Begin;J<M.Vertices.size();++J)
    {
        auto& V=M.Vertices[J];
        for (auto* P:{V.Position,V.Normal})
        {
            const double Y=P[1],Z=P[2];
            P[1]=float(Y*C+Z*S); P[2]=float(Z*C-Y*S);
        }
    }
    Yaw(M,Begin,{-81.9,24.,99.},0.);
    for (int I=0;I<7;++I)
    {
        const auto Start=M.Vertices.size();
        Stroke(M,{},7.,13.4,.1,Paper);
        Pen{M,{0.,0.,.08},true}.Text(U"035",2.,Maroon);
        Stroke(M,{0.,-5.31,.09},5.76,.54,.033,Maroon);
        Yaw(M,Start,{-89.-6.*std::sin(10.*I),-8.+I*16.2,.05},53.*I);
    }
}

inline void Duffel(Mesh& M)
{
    // Мягкий кордовый корпус с завалом плеча, подбитое дно, окантовка.
    Shell(M,{},Axis::Top,41.,24.8,1.38,3.84,Rubber,6,.64);
    M.Part({0.,0.,1.},Axis::Top,13.4,4.64,7,{
        {0.,7.17,-70.,Denim},{1.36,7.96,-15.,Denim},{2.,8.31,-4.,Piping},
        {2.46,8.32,4.,Piping},{3.,7.87,7.,Denim},{7.,8.03,4.,Denim},
        {9.4,7.74,9.,Lining},{10.1,7.22,21.,Lining},{12.,7.51,4.,Denim},
        {15.3,7.21,11.,Denim},{17.4,6.42,23.,Lining},{19.47,3.92,63.,Lining},
        {20.01,2.36,76.,Denim},{20.24,.93,88.,Denim}});
    Shell(M,{0.,0.,21.14},Axis::Top,30.,1.8,.54,.81,Rubber,3,.22);
    for (int J=-23;J<=23;++J) Stroke(M,{0.,J*.61,21.68},1.08,.29,.21,Steel);
    // Два бегунка, пломба и бумажная бирка.
    for (double S:{-1.,1.})
    {
        Plaque(M,{0.,S*2.,21.7},2.78,1.63,.68,.66,Nickel,3,Axis::Top);
        Tube(M,Steel,.22,7,.64,{{0.,S*2.,22.},{1.5,1.19*S,22.8},{3.24,.87*S,22.11}});
        for (double Y:{-10.,10.})
        {
            const double X=12.36*S;
            Shell(M,{X,Y,2.11},Axis::Top,3.73,1.21,14.88,.34,Vinyl,3,.17);
            for (int J=0;J<10;++J) for (double H:{-1.,1.})
                Stroke(M,{X+.64*S,Y+H*1.38,3.11+1.18*J},.096,.1,.56,Silk);
            Shell(M,{X,Y,15.97},Axis::Top,4.,1.6,1.73,.45,Welt,3,.24);
            Shell(M,{X+.6*S,Y,16.91},S>0 ? Axis::Back:Axis::Face,1.08,1.08,.42,.54,Brass,3,.09);
        }
        const double H=28.7+S*.76;
        Tube(M,Patina,.94,11,3.,{{12.*S,-10.,17.},{10.6*S,-10.,21.},{6.82*S,-6.,H},
            {6.82*S,5.3,H},{10.6*S,10.,21.},{12.*S,10.,17.}});
        Tube(M,Welt,1.23,12,0.,{{6.82*S,-4.1,H},{6.82*S,4.1,H}});
    }
    Plaque(M,{3.34,0.,21.25},2.71,2.71,1.24,1.355,Cherry,4,Axis::Top);
    Pen{M,{3.34,0.,22.52},true}.Star(.76,Light);
    Shell(M,{-12.1,0.,9.87},Axis::Face,15.77,10.86,1.36,1.76,Lining,3,.64);
    Plaque(M,{-13.43,0.,10.8},13.19,6.42,.41,.73,Patina,3);
    Plaque(M,{-13.84,0.,10.8},12.24,5.48,.26,.61,Cream,3);
    Pen{M,{-14.15,0.,10.91}}.Text(U"035",3.23,Maroon,.11,.15);
    for (int I=0;I<13;++I) Stroke(M,{-13.56,-5.6+I*.93,6.51},.23,.56,.61,Nickel);
}
}

inline Mesh Stall()
{
    Mesh M;
    Kiosk::Frame(M);
    Kiosk::Canopy(M);
    Kiosk::Sign(M);
    for (double Side:{-1.,1.}) Kiosk::Cabinet(M,Side*109.);
    Kiosk::Register(M);
    Kiosk::Broken(M);
    return M;
}

inline Mesh Cash()
{
    Mesh M;
    Kiosk::Duffel(M);
    return M;
}
}
