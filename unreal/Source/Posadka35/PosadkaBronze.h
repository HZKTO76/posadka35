// №24. Находки в номере «Старлета». См UE, дно Z=0, лицевая сторона −X.
// Один набор секций MI_1 для сцены и контрольного экспорта.
#pragma once
#include "PosadkaRiverProps.h"

namespace PosadkaStarlet::Find
{
using PosadkaStory::Handset::Mesh;

namespace Bench
{
using PosadkaStory::Handset::Point;
using PosadkaStory::Handset::Axis;
using PosadkaStory::Handset::Finish;
using namespace PosadkaStory::FirstDeck::Detail;
constexpr Finish Bronze{0x844221,.42f,.84f},Burnish{0xc38441,.29f,.93f},
    Tarnish{0x542c1b,.53f,.61f},Oxide{0x264035,.70f,.18f},Relief{0x331d10,.46f,.69f},
    Alloy{0x99a0a4,.37f,.89f},Foil{0xd3cfb6,.62f,0.f},Gold{0xeebb60,.26f,.92f},
    Ink{0x0a151f,.44f,.08f},Lcd{0x80b7c5,.30f,.05f},Canvas=PosadkaRiver::Props::Canvas;

// Печатные цифры. Позиция X — плоскость наклейки или дисплея.
inline void Digits(Mesh& M,Point P,double H,int Code,int Count,Finish F)
{
    constexpr int Masks[]={63,6,91,79,102,109,125,7,127,111};
    for (int I=Count-1;I>=0;--I,Code/=10)
    {
        const double U=P.Y+H*.74*(I-(Count-1)*.5);
        for (int J=0;J<7;++J)
        {
            if (!(Masks[Code%10]&(1<<J))) continue;
            const bool Flat=J%3==0;
            constexpr double Y[]={0.,.245,.245,0.,-.245,-.245,0.},Z[]={.45,.225,-.225,-.45,-.225,.225,0.};
            Stroke(M,{P.X-.004,U+Y[J]*H,P.Z+Z[J]*H},.011,H*(Flat ? .397:.103),H*(Flat ? .103:.353),F);
        }
    }
}

// Один гаражный пуансон. На верхней перекладине пятёрки выкрошилась
// косая полоска. На бронзовой табличке и на этикетке один и тот же излом.
// Сечения в долях высоты цифры, фаска и глубина в сантиметрах.
inline void GarageMark(Mesh& M,Point P,double H,Finish F)
{
    struct XY {double U,V;};
    std::vector<XY> Path;
    const auto Curve=[&](XY B,XY C,XY D,int Count=10)
    {
        const XY A=Path.back();
        for (int I=1;I<=Count;++I)
        {
            const double T=double(I)/Count,S=1.-T;
            Path.push_back({S*S*S*A.U+3.*T*S*(S*B.U+T*C.U)+T*T*T*D.U,
                            S*S*S*A.V+3.*T*S*(S*B.V+T*C.V)+T*T*T*D.V});
        }
    };
    // Верхние штрихи утоплены на 0,02 мм. Там, где два удара
    // заходят друг на друга, лицевые поверхности не совпадают.
    const auto Print=[&](double StartSlant,double EndSlant,double Depth=.0095)
    {
        using Index=Mesh::Index;
        const Index Base=Index(M.Vertices.size());
        for (std::size_t I=0;I<Path.size();++I)
        {
            const XY A=Path[I ? I-1:I],B=Path[I+1<Path.size() ? I+1:I];
            const double Length=std::hypot(B.U-A.U,B.V-A.V);
            const double U=(B.U-A.U)/Length,V=(B.V-A.V)/Length;
            const double Slant=I==0 ? StartSlant:I+1==Path.size() ? EndSlant:0.;
            for (int J=0;J<4;++J)
            {
                const bool Rim=J==0 || J==3;
                const double Side=J<2 ? -1.:1.;
                const double Offset=Side*(Rim ? .063:.052);
                const Point At{P.X+(Rim ? .002:-Depth),
                    P.Y+H*(Path[I].U+Offset*(Slant*U-V)),P.Z+H*(Path[I].V+Offset*(Slant*V+U))};
                M.Add(At,Rim ? Unit({-.38,-Side*V,Side*U}):Point{-1.,0.,0.},F);
            }
            if (I==0) continue;
            for (Index J=Base+4*Index(I)-4;J<Base+4*Index(I)-1;++J)
                M.Indices.insert(M.Indices.end(),{J,J+4,J+5,J,J+5,J+1});
        }
        // Закрываем торцы штрихов, включая обе стороны скола.
        for (bool Last:{false,true})
        {
            const Index Strip=Base+(Last ? 4*Index(Path.size()-1):0);
            const auto Read=[&](Index J)
            {
                const auto [X,Y,Z]=M.Vertices[Strip+J].Position;
                return Point{X,Y,Z};
            };
            const Point N=Unit(Cross(Minus(Read(1),Read(0)),Minus(Read(3),Read(0))));
            const Index End=Index(M.Vertices.size());
            for (Index J=0;J<4;++J) M.Add(Read(J),Scale(N,Last ? 1.:-1.),F);
            if (!Last) M.Indices.insert(M.Indices.end(),{End,End+1,End+2,End,End+2,End+3});
            else M.Indices.insert(M.Indices.end(),{End,End+2,End+1,End,End+3,End+2});
        }
        Path.clear();
    };
    Path={{-.613,.262}};
    Curve({-.574,.492},{-.149,.505},{-.149,.246});
    Curve({-.149,.11},{-.256,.029},{-.399,.024});
    Print(-.18,0.,.0075);
    Path={{-.399,.024}};
    Curve({-.184,.016},{-.108,-.08},{-.108,-.218});
    Curve({-.108,-.494},{-.574,-.526},{-.633,-.258},14);
    Print(0.,.15);
    Path={{.609,.435},{.460,.435}};
    Print(0.,.61,.0075);
    Path={{.385,.435},{.284,.435}};
    Curve({.214,.435},{.176,.395},{.165,.325},6);
    Path.push_back({.123,.034});
    Print(.61,-.58,.0075);
    Path={{.114,.03}};
    Curve({.30,.206},{.62,.129},{.62,-.176},14);
    Curve({.62,-.491},{.195,-.521},{.116,-.288},14);
    Print(-.36,-.21);
}

// Литой рельеф. Эллиптические сечения на дуге. Продольную
// производную берём по соседним сечениям, на торцах своя нормаль.
inline void Cast(Mesh& M,Finish F,Point A,Point B,Point Width,Point Bow,
                 double U,double V,double Bias=0.,int Rows=16,int Sides=16)
{
    const auto Along=Minus(B,A),AxisV=Unit(Cross(Along,Width)),AxisU=Cross(AxisV,Unit(Along));
    const auto At=[&](double T,double Phi)
    {
        const double T0=.5-.5*std::cos(Pi*T);
        const double R=std::sin(Pi*T)*(1.+Bias*(1.-2.*T0));
        const Point Span=Plus(Scale(AxisU,U*std::cos(Phi)),Scale(AxisV,V*std::sin(Phi)));
        return Plus(Plus(A,Scale(Along,T0)),Plus(Scale(Bow,4.*T0*(1.-T0)),Scale(Span,R)));
    };
    const auto Base=Mesh::Index(M.Vertices.size());
    M.Add(A,Scale(Unit(Along),-1.),F);
    for (int J=1;J<Rows;++J)
    {
        const double T=double(J)/Rows;
        for (int K=0;K<Sides;++K)
        {
            const double Phi=2.*Pi*K/Sides;
            const auto D=Minus(At(T+.0001,Phi),At(T-.0001,Phi));
            const auto Rim=Minus(At(T,Phi+.0001),At(T,Phi-.0001));
            M.Add(At(T,Phi),Unit(Cross(Rim,D)),F);
        }
    }
    const auto End=Mesh::Index(M.Vertices.size());
    M.Add(B,Unit(Along),F);
    const auto Span=Mesh::Index(Sides);
    for (Mesh::Index K=0;K<Span;++K)
    {
        const auto L=(K+1)%Span;
        M.Indices.insert(M.Indices.end(),{Base,Base+1+K,Base+1+L,End,End-Span+L,End-Span+K});
        for (auto Start=Base+1;Start+Span<End;Start+=Span)
            M.Indices.insert(M.Indices.end(),{Start+K,Start+Span+L,Start+L,Start+K,Start+Span+K,Start+Span+L});
    }
}

inline void Wing(Mesh& M,double S)
{
    // Ближнее крыло чуть раскрыто к зрителю. На дальнем видна изнанка.
    const double Rise=S<0. ? 0.:-1.48;
    const double Fan=S<0. ? 0.:2.22;
    const Point Across{0,1,0};
    Cast(M,Tarnish,{S*1.1,-.7,11.9},{S*4.28,-.65+.62*Fan,20.3+Rise},Across,
         {S*.45,.22,.10},1.84,.53,.17,21,28);
    for (int I=0;I<9;++I)
    {
        const double T=I/8.;
        const Point A{S*(2.16+.87*T),-1.15+2.35*T,14.29+.35*T};
        const Point B{S*(4.22+1.12*T),-5.16+5.98*T+Fan,19.91+Rise+4.7*std::sin(T*1.9)};
        const Point Bow{S*.49,-.19,.05};
        Cast(M,I%2 ? Bronze:Tarnish,A,B,Across,Bow,.61,.188,.29,18,14);
        const auto Quill=Plus(Bow,{S*.19,0.,-.04});
        Cast(M,Burnish,A,B,Across,Quill,.061,.038,.4,15,8);
    }
    // Кроющие перья перекрывают основания маховых в два ряда.
    for (int J=0;J<2;++J) for (int I=0;I<6;++I)
    {
        const double T=I/5.;
        const Point A{S*(1.1+.48*J),-.95+1.63*T,12.07+.72*J};
        const Point B{S*(3.42+.58*J),-2.74+4.02*T-.11*J+.36*Fan,15.21+1.8*J+.95*T+.45*Rise};
        Cast(M,(I+J)%3 ? Bronze:Burnish,A,B,Across,{S*.51,.1,.04},.48,.183,.04,12,10);
    }
}

// В углублениях сохраняется тёмная окись. Блеск и оттенок меняются
// вместе по поверхности, общий рисунок проходит через стыки литья.
inline void Age(Mesh& M)
{
    for (auto& V:M.Vertices)
    {
        const auto [X,Y,Z]=V.Position;
        const double Grain=std::sin(4.4*X+.73*Y+Z)+.6*std::cos(3.6*Y-4.7*Z)
            +.41*std::sin(12.*X-7.*Y+6.*Z)+.16*std::sin(35.*Y);
        const double Patch=std::clamp((Grain-1.25-.42*V.Normal[2])*1.17,0.,.86);
        for (int J=0;J<3;++J)
        {
            const double Tint=(Oxide.RGB>>(16-8*J))&255u;
            const double C=std::lerp(V.Color[J]*(1.+.078*Grain),Tint,Patch);
            V.Color[J]=std::uint8_t(std::clamp(C,0.,255.));
        }
        V.UV[0]=float(std::max(-13.,V.UV[0]-.29*Patch));
        V.UV[1]=float(std::min(-12.,V.UV[1]+.52*Patch));
    }
}
}

inline Mesh Slider()
{
    using namespace Bench;
    Mesh M;
    Shell(M,{0.,0.,0.},Axis::Top,3.1,1.4,.39,.27,Nickel);
    Shell(M,{0.,0.,.39},Axis::Top,.48,1.1,.61,.22,Steel);
    Tube(M,Burnish,.137,10,.32,{{-.28,0.,.82},{-.54,.48,.91},{-.42,2.22,.82},
        {.42,2.22,.82},{.54,.48,.91},{.28,0.,.82},{-.28,0.,.82}});
    Shell(M,{0.,2.53,.59},Axis::Top,1.36,1.03,.36,.31,Relief);
    return M;
}

inline Mesh Statuette()
{
    using namespace Bench;
    Mesh M;
    // «Зимородок над Кубеной». На основании две струи расходятся,
    // затем снова встречаются под птицей. Серия 35 повторена на диске.
    M.Part({},Axis::Top,0.,0.,18,{
        {0.,4.79,-90.,Relief},{.18,5.01,-25.,Bronze},{.35,5.06,0.,Burnish},
        {.46,4.96,58.,Bronze},{.51,4.70,81.,Tarnish},{.61,4.62,9.,Relief},
        {1.86,4.62,0.,Relief},{1.98,4.82,-34.,Tarnish},{2.10,4.88,10.,Burnish},
        {2.23,4.77,59.,Bronze},{2.31,4.52,84.,Tarnish},{2.48,3.63,85.,Oxide},
        {2.42,3.36,96.,Bronze},{2.55,3.08,82.,Burnish},{2.62,1.7,88.,Oxide}});
    for (double S:{-1.,1.})
    {
        const Point A{-.54*S,2.44*S,2.06},B{.4*S,-.65*S,11.14};
        Cast(M,Bronze,A,B,{1.,0.,0.},{1.64*S,-2.07*S,-.05},1.16,.66,.27,30,28);
        Cast(M,Burnish,A,B,{1.,0.,0.},{2.79*S,-2.02*S,0.},.19,.17,.24,22,10);
        Cast(M,Tarnish,{0.,1.43*S,2.26},{1.14*S,3.74*S,5.95},{0.,1.,0.},
             {-.05,-.63*S,.08},.72,.48,.39);
        Cast(M,Burnish,{1.05*S,3.56*S,5.2},{.84*S,3.26*S,6.54},{1.,0.,0.},{.1,.1,0.},.26,.28,-.32);
        Wing(M,S);
    }
    const Point Across{1.,0.,0.};
    for (int I=-2;I<=2;++I)
        Cast(M,I%2 ? Tarnish:Bronze,{.6,-1.,11.48},{1.46+.71*I,-5.88+.1*I*I,8.49+.37*I},
             Across,{.07,.08,-.24},.49,.21,.15,14,12);
    Cast(M,Bronze,{.67,-3.4,9.73},{-.76,2.17,14.37},Across,
         {-.1,.07,-.16},1.84,1.69,-.21,28,40);
    Cast(M,Burnish,{-.04,-2.35,9.81},{-1.13,2.32,13.57},Across,
         {-.12,.53,-.61},1.32,.91,-.32,22,26);
    Cast(M,Bronze,{-.34,.21,13.41},{-1.18,3.75,14.24},Across,
         {0.,0.,.27},1.49,1.44,-.11,24,36);
    Cast(M,Tarnish,{-1.12,2.69,14.21},{-2.56,6.21,13.46},Across,{},.44,.45,.74,18,18);
    Cast(M,Burnish,{-1.23,2.78,14.12},{-2.54,6.16,13.38},Across,{-.33,0.,-.23},.09,.09,.43);
    for (double S:{-1.,1.})
    {
        const Point Eye{-.86+1.40*S,2.16+.29*S,14.29};
        const Axis Side=S<0 ? Axis::Face:Axis::Back;
        M.Part(Eye,Side,0.,0.,6,{{-.16,.332,-73,Bronze},{.015,.325,0.,Burnish},
            {.08,.272,66.,Burnish},{.11,.206,52.,Relief},{.14,.087,77.,Relief}});
    }
    Age(M);
    Shell(M,{-4.42,0.,1.23},Axis::Face,2.61,1.17,.27,.14,Burnish);
    GarageMark(M,{-4.69,0.,1.23},.85,Relief);
    for (double Y:{-.99,.99})
        Shell(M,{-4.68,Y,1.23},Axis::Face,.17,.17,.045,.085,Tarnish);
    return M;
}

namespace Bench
{
inline void Screw(Mesh& M,double X,double Y,double Z)
{
    M.Part({X,Y,Z},Axis::Face,0.,0.,5,{{-.025,.18,-90,Trim},{.003,.18,0.,Steel},
        {.016,.155,86.,Nickel},{.023,.125,90.,Alloy},{.021,.059,84.,Ink}});
    Stroke(M,{X-.022,Y,Z},.006,.18,.038,Ink);
    Stroke(M,{X-.022,Y,Z},.006,.038,.18,Ink);
}
inline void Serial(Mesh& M,Point P,double Length,double Height)
{
    const double Step=Length/77.;
    for (int I=0;I<26;++I)
        Stroke(M,{P.X-.003,P.Y+(I-12.5)*3.*Step,P.Z},.009,Step*(1.+.56*((I*I+I/3)%3)),Height,Ink);
}
}

inline Mesh Disk()
{
    using namespace Bench;
    Mesh M;
    // Форм-фактор 2,5", высота 9,5 мм. Вверх по Z — от разъёма.
    Shell(M,{.454,0.,5.},Axis::Face,6.985,10.,.748,.32,Panel,6,.083);
    Shell(M,{-.285,0.,5.},Axis::Face,6.93,9.94,.081,.30,Rubber,5,.03);
    Shell(M,{-.361,0.,5.},Axis::Face,6.94,9.945,.068,.308,Alloy,6,.027);
    M.Part({-.420,0.,6.43},Axis::Face,0.,0.,19,{
        {0.,3.08,-90.,Steel},{.021,3.08,0.,Alloy},{.034,3.012,86.,Alloy},
        {.025,2.93,94.,Steel},{.019,2.87,90.,Alloy},{.043,2.71,84.,Nickel},
        {.043,2.50,90.,Alloy}});
    // Наклейка на штамповке, маркировка ёмкости, идентификатор партии и штрихкод.
    Shell(M,{-.460,0.,5.76},Axis::Face,5.47,6.35,.019,.12,Foil,4);
    Stroke(M,{-.483,0.,8.31},.015,5.45,.732,Ink);
    GarageMark(M,{-.491,-1.79,8.31},.502,Foil);
    Digits(M,{-.491,1.73,8.31},.502,500,3,Foil);
    Serial(M,{-.480,0.,7.24},4.68,.81);
    Digits(M,{-.480,0.,6.39},.277,3500224,8,Ink);
    for (int I=0;I<9;++I)
    {
        const double L=2.05-.12*((I*I+3*I)%7);
        Stroke(M,{-.481,-2.33+.5*L,5.96-.15*I},.008,L,.048,Ink);
        Stroke(M,{-.481,.31+.5*L,5.96-.15*I},.008,L,.048,Steel);
    }
    Serial(M,{-.480,0.,3.58},4.68,.85);
    for (double S:{-1.,1.}) for (double Z:{.52,4.72,9.45}) Screw(M,-.429,3.09*S,Z);
    Screw(M,-.429,1.5,1.54);
    Shell(M,{-.428,-1.21,1.52},Axis::Face,1.31,1.31,.019,.655,Nickel,9);
    Shell(M,{-.443,-1.21,1.52},Axis::Face,.93,.93,.019,.465,Trim,8);
    // Плата на обратной стороне и две отдельные гребёнки питания и данных.
    Shell(M,{.446,0.,1.77},Axis::Back,6.39,3.12,.027,.11,Oxide);
    for (int J:{0,1})
    {
        const double Y=J ? 1.67:-.93;
        const int N=J ? 7:15;
        Shell(M,{.29,Y,.046},Axis::Top,N*.178+.27,.38,.64,.059,Ebony);
        for (int I=0;I<N;++I)
            Stroke(M,{.414,Y+(I-(N-1)*.5)*.178,.022},.132,.104,.043,Gold);
        Shell(M,{.463,Y,1.82},Axis::Back,J ? 1.11:1.51,.91,.028,.061,Ink);
        for (int Pin=-4;Pin<=4;++Pin) for (double S:{-1.,1.})
            Stroke(M,{.48,Y+Pin*.118,1.82+.51*S},.011,.068,.136,Nickel);
    }
    return M;
}

inline Mesh Recorder()
{
    using namespace Bench;
    Mesh M;
    // Разборный корпус, защитный пояс, стереокапсюли в раздельных обоймах.
    Shell(M,{.971,0.,5.02},Axis::Face,4.12,10.04,.94,.54,Bakelite,7,.19);
    Shell(M,{.038,0.,5.02},Axis::Face,4.16,10.04,.16,.52,Steel,6);
    Shell(M,{-.110,0.,5.03},Axis::Face,4.12,10.00,.76,.51,Panel,6,.21);
    for (double S:{-1.,1.})
    {
        const double Y=1.015*S;
        Shell(M,{0.,Y,9.88},Axis::Top,1.81,1.47,.85,.58,Wire,6,.14);
        Shell(M,{0.,Y,10.56},Axis::Top,1.82,1.49,.23,.58,Nickel,6);
        for (int I=0;I<5;++I)
            Shell(M,{-.731,Y,9.99+I*.114},Axis::Face,1.031-.034*std::abs(I-2),.083,.027,.041,Ebony,2);
        for (double X:{-.32,0.,.32})
            Shell(M,{X,Y,10.779},Axis::Top,1.12,.119,.035,.059,Felt,3);
    }
    // Жидкокристаллический экран с полной шкалой времени и индикатором входа.
    Shell(M,{-.853,0.,7.82},Axis::Face,3.63,2.58,.079,.184,Glass,5);
    Shell(M,{-.925,0.,7.82},Axis::Face,3.23,2.08,.021,.084,Lcd);
    Digits(M,{-.946,-.75,7.98},.638,0,2,Ink);
    Digits(M,{-.946,.75,7.98},.638,35,2,Ink);
    for (double Z:{7.856,8.104}) Stroke(M,{-.95,0.,Z},.012,.074,.074,Ink);
    for (int I=0;I<17;++I)
    {
        const double H=.081+I*.012;
        Stroke(M,{-.95,-1.39+.17*I,7.+H*.5},.012,.106,H,I>=14 ? Steel:Ink);
    }
    Stroke(M,{-.95,1.122,8.628},.012,.588,.136,Ink);
    Stroke(M,{-.95,1.417,8.628},.012,.062,.063,Ink);
    // Кольцо навигации, отдельные REC/STOP и клавиши паузы/перемотки.
    M.Part({-.849,0.,3.97},Axis::Face,0.,0.,12,{
        {0.,1.26,-90.,Rubber},{.066,1.28,0.,Steel},{.093,1.19,84.,Nickel},
        {.093,1.13,90.,Panel},{.142,.78,85.,Lip},{.129,.65,95.,Ebony},
        {.149,.57,52.,Steel},{.169,.49,86.,Nickel}});
    for (double S:{-1.,1.})
    {
        Shell(M,{-.856,1.213*S,5.835},Axis::Face,1.11,.67,.156,.334,Bakelite,5);
        Shell(M,{-1.,1.213*S,5.835},Axis::Face,.4,.4,.051,S>0 ? .20:.036,S>0 ? Record:Foil,5);
        Stroke(M,{-1.021,.103*S,3.97},.016,.099,.392,Ink);
        Stroke(M,{-.984,.925*S,3.97},.026,.155,.083,Foil);
        Stroke(M,{-.984,0.,3.97+.925*S},.026,.205,.065,Foil);
    }
    for (int I=-4;I<=4;++I)
        Shell(M,{-.862,0.,1.44+I*.157},Axis::Face,2.86-.053*I*I,.093,.022,.046,Felt,2);
    Shell(M,{.95,0.,2.06},Axis::Back,3.58,3.48,.084,.234,Ink);
    for (int I=0;I<4;++I) Stroke(M,{1.036,0.,2.79+.12*I},.027,1.23,.066,Trim);
    return M;
}

inline Mesh OpenBag()
{
    using namespace Bench;
    Mesh M;
    // Профиль исходной сумки №16. Переходим через верх канта внутрь
    // и ведём подкладку обратно до дна, оставляя сверху сквозной проём.
    constexpr Finish Lining{0x171b13,.95f,.01f},Wet{0x242416,.59f,.01f};
    Shell(M,{0.,0.,0.},Axis::Top,40.,24.,2.,.94,Rubber);
    const auto Begin=M.Vertices.size();
    M.Part({},Axis::Top,14.,6.,10,{
        {1.38,5.,-76.,Welt},{1.83,5.68,-30.,Welt},{2.41,5.87,-5.,Wet},
        {6.23,6.08,-3.,Wet},{8.22,6.13,0.,Canvas},{11.06,6.18,0.,Canvas},
        {13.08,6.11,6.,Canvas},{16.48,5.91,13.,Canvas},{18.71,5.48,10.,Canvas},
        {19.10,5.56,-18.,Welt},{19.47,5.63,10.,Welt},{19.65,5.48,70.,Patina},
        {19.63,5.20,112.,Patina},{19.43,5.09,169.,Welt},{18.71,5.06,178.,Welt},
        {16.37,5.45,190.,Lining},{10.62,5.71,180.,Lining},{5.15,5.54,175.,Lining},
        {2.86,5.19,152.,Lining},{2.29,4.78,104.,Lining},{2.17,3.61,93.,Lining}});
    for (auto I=Begin;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        auto& P=V.Position;
        const double H=P[2]/19.65;
        P[2]+=float(H*H*(.42*std::cos(.37*P[1]+.22*P[0])-.91*std::cos(.17*P[1])));
        P[0]+=float(.11*std::sin(.6*P[1]+.44*P[2])*std::sin(Pi*H));
    }
    // Две половины молнии, ползунок на дальней кромке. Оставляем место
    // для руки между ручками, которые разошлись к наружным стенкам.
    for (double S:{-1.,1.})
    {
        const double X=S*11.66;
        for (int I=-29;I<=29;++I)
        {
            const double Y=.475*I;
            const double H=19.68+.42*std::cos(.37*Y+.22*X)-.91*std::cos(.17*Y);
            Shell(M,{S*11.34,Y,H-.13},Axis::Top,.308,.599,.26,.146,Trim,1);
        }
        Shell(M,{S*11.89,0.,9.2},S>0. ? Axis::Back:Axis::Face,14.,9.,.83,.71,Vinyl);
        if (S>0.)
        {
            Shell(M,{12.7,0.,9.2},Axis::Back,10.,5.3,.17,.49,PosadkaRiver::Props::Linen);
            Serial(M,{12.88,0.,9.2},7.96,3.4);
        }
        else
        {
            // Короткий карман под диктофон. Латунная заклёпка, тесьма и закрепки.
            Shell(M,{-12.71,0.,12.22},Axis::Face,12.93,.53,.14,.26,Welt);
            for (int I=-14;I<=14;++I) Stroke(M,{-12.86,I*.421,12.22},.09,.228,.36,Trim);
            Shell(M,{-12.88,-4.68,12.22},Axis::Face,1.39,.76,.154,.28,Steel);
            Shell(M,{-12.95,-4.68,10.69},Axis::Face,.69,2.99,.17,.341,Tarnish);
            for (int I=-8;I<=8;++I) Stroke(M,{-12.722,.726*I,5.21},.047,.46,.055,Patina);
        }
        for (double Y:{-10.,10.})
        {
            Shell(M,{X,Y,1.38},Axis::Top,3.4,1.35,18.,.43,Welt);
            for (int K=0;K<12;++K) for (double Edge:{-1.,1.})
                Stroke(M,{X+.69*S,Y+Edge*1.32,2.48+K*1.22},.06,.09,.69,Patina);
            Shell(M,{X+.32*S,Y,17.38},Axis::Top,4.,1.,2.5,.38,Steel);
            Shell(M,{X+.78*S,Y,18.34},S>0. ? Axis::Back:Axis::Face,1.2,1.2,.26,.6,Nickel,5);
            Shell(M,{X,Y,19.84},Axis::Top,2.69,2.69,.75,1.345,Vinyl,5);
        }
        Tube(M,Welt,1.18,16,3.21,{{X,-10.,18.95},{X,-10.,22.41},{12.55*S,-7.4,24.28},
            {12.62*S,-3.,24.92+.61*S},{12.62*S,3.,24.92+.61*S},
            {12.55*S,7.38,24.34},{X,10.,22.41},{X,10.,18.95}});
    }
    Shell(M,{-11.34,-12.46,19.996},Axis::Top,3.12,1.13,.41,.42,Nickel);
    return M;
}
}
