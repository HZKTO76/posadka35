// №44. Боковые ворота с окном выдачи. Единицы UE (см), лицом к −X.
// У лотка своё начало координат. Вся связка перемещается вместе с ним.
#pragma once
#include "PosadkaWallSet.h"

namespace PosadkaLatch::Set
{
using PosadkaStory::Handset::Mesh;
namespace Metal
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaWall::Set::Detail::Stain;
using PosadkaDawn::Parcel::Bench::Print;

constexpr Finish Paint{0x103538,.52f,.16f},Faded{0x1d4545,.63f,.13f},Deep{0x09262a,.59f,.08f},
    Bare{0x6e7772,.37f,.83f},Pitted{0x333c3b,.62f,.52f},Zinc{0x58635f,.47f,.71f},
    Oxide{0x54240d,.8f,.14f},Dust{0x43392f,.88f,.034f},Grommet{0x161919,.74f,.009f},
    Red{0xb60b05,.34f,.028f},Card{0xf3e0bc,.68f,.011f},Cut{0xb3b6ad,.22f,.91f},
    BrassCut{0xc2994a,.28f,.87f},Grease{0x191712,.25f,.032f};

// Верхний край развальцовки, крест на шлице и окислившаяся шайба.
inline void Bolt(Mesh& M,Point P,Axis A,Finish F)
{
    M.Part(P,A,0.,0.,5,{{0.,.6,-55.,Pitted},{.085,.59,44.,Pitted},
        {.112,.44,88.,Bare},{.267,.42,22.,F},{.346,.28,75.,F}});
    const Pen Head{M,Plus(P,A==Axis::Top ? Point{0.,0.,.351}:Point{-.351,0.,0.}),A==Axis::Top};
    Head.Line(.071,Wire,{{-.196,-.107},{.196,.107}});
    Head.Line(.071,Wire,{{.107,-.196},{-.107,.196}});
}

inline void Door(Mesh& M)
{
    // Проём проходит насквозь, рамка и отбойник находятся снаружи его сечения.
    Shell(M,{71.,106.5,50.35},Axis::Face,187.,100.7,7.,.66,Paint);
    Shell(M,{71.,106.5,171.5},Axis::Face,187.,127.,7.,.66,Faded);
    Shell(M,{71.,40.5,104.35},Axis::Face,55.,7.42,7.,.33,Paint);
    Shell(M,{71.,146.,104.35},Axis::Face,108.,7.42,7.,.33,Paint);
    for (int J=0;J<13;++J)
    {
        const double Y=19.+J*14.5;
        const Finish PanelTint=Stain(Paint,.87+.18*std::cos(2.6*J));
        for (double Z:{49.,172.})
        {
            const double H=Z<50. ? 82.:110.;
            Shell(M,{64.01,Y,Z},Axis::Face,5.,H,1.18,.52,PanelTint,3,.36);
            Plaque(M,{62.85,Y,Z},1.7,H-.72,.26,.31,Deep);
        }
    }
    for (double Z:{4.5,95.,112.,231.})
    {
        Shell(M,{64.1,106.5,Z},Axis::Face,186.7,7.75,1.77,.59,Deep);
        for (double Y:{17.,48.,112.,164.,196.}) Bolt(M,{62.34,Y,Z},Axis::Face,Bare);
    }
    // Торец створки с двумя петлями, штифтом и гайкой.
    for (double H:{24.,184.})
    {
        Shell(M,{62.86,22.,H},Axis::Face,17.,27.,.98,.63,Pitted);
        for (int I=-1;I<=1;++I)
            M.Part({60.9,15.7,H+I*8.6-4.17},Axis::Top,0.,0.,7,{
                {0.,1.53,-71.,Zinc},{.19,1.7,-16.,Zinc},{8.12,1.7,9.,Pitted},{8.34,1.59,69.,Bare}});
        Tube(M,Bare,.76,16,0.,{{60.9,15.7,H-13.9},{60.9,15.7,H+13.9}});
        for (double Z:{H-11.,H,H+11.}) Bolt(M,{61.89,27.,Z},Axis::Face,Steel);
    }
    // Переговорная решётка. Углублённый чёрный стакан, горизонтальные жалюзи.
    Disk(M,{62.8,50.,150.},9.,1.04,Deep);
    Disk(M,{61.8,50.,150.},8.51,.46,Bare);
    Disk(M,{61.37,50.,150.},7.72,.41,Rubber);
    for (int I=-5;I<=5;++I)
    {
        const double H=I*1.37;
        const double W=std::sqrt(7.84*7.84-H*H);
        Shell(M,{61.07,50.,150.+H},Axis::Face,2.*W,.85,1.07,.32,Pitted);
        Tube(M,Zinc,.095,8,0.,{{60.,50.-W+.32,150.28+H},{60.,50.+W-.32,150.28+H}});
    }
    for (double U:{-6.,6.}) for (double V:{-5.5,5.5}) Bolt(M,{61.34,50.+U,150.+V},Axis::Face,Bare);
    // Табличка над окном.
    Shell(M,{62.77,80.,126.},Axis::Face,31.,15.,.77,1.14,Deep);
    Plaque(M,{62.,80.,126.},30.,14.,.23,.93,Ivory);
    Plaque(M,{61.77,80.,126.},29.,13.,.08,.64,Paint);
    Print(M,{61.67,80.,128.72},U"ВЫДАЧА",3.44,Card,false);
    Print(M,{61.67,80.,122.9},U"КЛЮЧЕЙ",3.37,Card,false);
    for (double V:{-12.84,12.84}) Bolt(M,{61.68,80.+V,126.},Axis::Face,Zinc);
    // Глухой приёмник за створкой исключает просвет в пустоту.
    Stroke(M,{83.,80.,108.6},24.,25.,1.3,Deep);
    for (double S:{-1.,1.}) Stroke(M,{83.,80.+S*12.6,104.38},24.,1.2,8.2,Deep);
    Stroke(M,{94.35,80.,104.38},1.32,24.,8.2,Wire);
    Shell(M,{64.,80.,108.88},Axis::Face,28.1,1.88,3.44,.42,Bare);
    for (double S:{-1.,1.})
    {
        Shell(M,{64.,80.+S*12.86,104.44},Axis::Face,1.96,7.18,3.44,.42,Zinc);
        Bolt(M,{60.56,80.+S*12.86,104.65},Axis::Face,Bare);
    }
}

inline void Countertop(Mesh& M)
{
    for (double X:{33.,58.}) for (double Y:{22.,95.})
    {
        Shell(M,{X,Y,.06},Axis::Top,5.4,5.4,2.4,.6,Rubber);
        Shell(M,{X,Y,2.37},Axis::Top,4.3,4.3,95.5,.46,Deep);
        for (double Z:{3.,88.}) Shell(M,{X,Y,Z},Axis::Top,4.7,4.7,1.,.51,Zinc);
    }
    for (double X:{33.,58.})
    {
        Shell(M,{X,58.5,21.},Axis::Top,70.,3.,3.,.4,Paint);
        Shell(M,{X,58.5,93.},Axis::Top,70.,3.8,4.,.4,Paint);
    }
    Shell(M,{45.6,58.5,97.},Axis::Top,80.6,30.8,3.4,1.5,Pitted);
    Shell(M,{45.6,58.5,100.35},Axis::Top,81.,31.2,.55,1.59,Zinc,5,.14);
    Shell(M,{77.4,80.,100.39},Axis::Top,23.85,33.4,.50,.25,Pitted);
    // Направляющие. Следы хода лотка вдоль них, ржавчина только у болтов.
    Noise G{4421};
    for (double S:{-1.,1.})
    {
        const double Y=80.+S*11.27;
        Shell(M,{62.6,Y,100.89},Axis::Top,.8,58.,1.68,.29,Pitted);
        Shell(M,{62.6,Y,102.57},Axis::Top,.81,58.,.11,.18,Bare);
        for (double X:{34.7,58.,89.5}) Bolt(M,{X,Y,102.68},Axis::Top,Trim);
        for (int J=0;J<15;++J)
        {
            const double U=S*(9.2+G.Next()*1.47),V=36.+G.Next()*13.;
            Pen{M,{0.,80.,100.916},true}.Line(.019+.042*G.Next(),J%3 ? Bare:Grease,
                {{U,V},{U+.047,V+5.2},{U+.034,V+12.6}});
        }
        // Лыжи под лотком, рабочая плоскость z=101.
        Shell(M,{62.6,80.+S*8.7,100.89},Axis::Top,.84,58.,.11,.2,Grease);
    }
    for (double X:{33.,58.}) for (double Y:{21.,64.,96.})
    {
        Bolt(M,{X,Y,100.89},Axis::Top,Bare);
        if (X>40. && Y<90.) continue;
        for (int I=0;I<10;++I)
        {
            const double U=G.Next()-.5,V=G.Next()+.2;
            Pen{M,{X,Y,100.915},true}.Line(.047+.119*G.Next(),I%4 ? Oxide:Dust,{{U,V},{U+.16,V+.92*G.Next()+.18}});
        }
    }
    // Приваренный пятак. Грани зачищены, в середине отполирован руками.
    M.Part({44.,55.,100.9},Axis::Top,0.,0.,14,{{0.,5.41,-72.,Pitted},{.17,5.52,0.,Pitted},
        {.39,5.45,36.,Pitted},{.43,5.31,83.,Oxide},{.52,5.26,0.,Bare},
        {1.06,5.26,0.,Steel},{1.2,5.17,46.,Bare},{1.28,5.03,89.,Nickel},
        {1.28,4.9,90.,Pitted},{1.28,4.75,90.,Zinc},{1.28,3.57,90.,Bare},
        {1.28,3.34,90.,Steel},{1.28,3.17,90.,Bare}});
    for (int I=0;I<72;++I)
    {
        const double T=I*Pi/36.;
        const double R=5.44+.14*G.Next();
        const auto Start=M.Vertices.size();
        Plaque(M,{R,0.,100.901},.99,.54,.24+.16*G.Next(),.26,Stain(Pitted,.82+.47*G.Next()),3,Axis::Top);
        Yaw(M,Start,{44.,55.,0.},180.*T/Pi);
    }
    Pen{M,{44.,35.,100.917},true}.Text(U"35",6.,Deep,.07);
    for (int I=0;I<65;++I)
    {
        const double U=G.Next()*18.-9.,V=G.Next()*10.-5.;
        Pen{M,{44.,35.,100.924},true}.Line(.033+.083*G.Next(),I%4 ? Zinc:Pitted,
            {{U,V},{U+.54,V+.18},{U+.75+G.Next()*1.3,V+.13}});
    }
}

// Полый оголовок ключа с эксцентричным отверстием и двумя фасками.
inline void Bow(Mesh& M,Finish F,Finish Edge)
{
    struct Loop {double Centre,Radius,Z,Cos,Sin;Finish Tint;};
    const Loop Rings[]={
        {2.42,.416,0.,0.,-1.,F},{2.86,.978,0.,0.,-1.,F},{2.86,1.02,.035,.76,-.65,Edge},
        {2.86,1.02,.185,.76,.65,Edge},{2.86,.978,.22,0.,1.,Edge},{2.86,.92,.22,0.,1.,F},
        {2.42,.439,.22,0.,1.,F},{2.42,.38,.179,-.81,.58,Edge},
        {2.42,.38,.036,-.81,-.58,Edge},{2.42,.416,0.,0.,-1.,F}};
    constexpr unsigned N=40;
    const auto K=Mesh::Index(M.Vertices.size());
    for (const auto& Row:Rings)
        for (unsigned I=0;I<N;++I)
        {
            const double T=2.*Pi*I/N,C=std::cos(T),S=std::sin(T);
            M.Add({Row.Centre+Row.Radius*C,Row.Radius*S,Row.Z},Unit({Row.Cos*C,Row.Cos*S,Row.Sin}),Row.Tint);
        }
    for (unsigned J=1;J<std::size(Rings);++J)
        for (unsigned I=0;I<N;++I)
        {
            const auto A=K+N*(J-1)+I,B=K+N*(J-1)+(I+1)%N;
            M.Indices.insert(M.Indices.end(),{A,A+N,B,B,A+N,B+N});
        }
}

// Гребёнка образует края самого полотна. Кромки блестят на каждом зубце.
// Поперечное сечение с бороздкой тянется от плеча к кончику.
inline void Blade(Mesh& M,int Kind,Finish F,Finish Edge)
{
    constexpr double Cuts[][5]={{.11,.27,.05,.19,.30},{.32,.13,.21,.04,.16},{.13,.14,.31,.19,.07}};
    const auto K=Mesh::Index(M.Vertices.size());
    constexpr unsigned N=12;
    const auto Slice=[&](double X,double Height)
    {
        const double H=Height;
        const Point P[]={{X,-.405,.03},{X,-.37,.011},{X,H-.025,.011},{X,H,.042},
                         {X,H,.178},{X,H-.025,.213},{X,.024,.213},{X,-.019,.154},
                         {X,-.127,.154},{X,-.17,.213},{X,-.37,.213},{X,-.405,.176}};
        static_assert(std::size(P)==N);
        const auto Start=Mesh::Index(M.Vertices.size());
        for (unsigned I=0;I<N;++I)
        {
            const auto L=Minus(P[(I+1)%N],P[(I+N-1)%N]);
            M.Add(P[I],Unit({0.,L.Z,-L.Y}),I==7 || I==8 ? Pitted:I==1 || I==5 || I==10 ? F:Edge);
            if (Start==K) continue;
            const auto A=Start-N+I,B=Start-N+(I+1)%N;
            M.Indices.insert(M.Indices.end(),{A,A+N,B,B,A+N,B+N});
        }
    };
    const auto Cap=[&](Mesh::Index Base,double Sign)
    {
        const auto C=Mesh::Index(M.Vertices.size());
        const Point Normal{Sign,0.,0.};
        M.Add({M.Vertices[Base].Position[0],-.073,.041},Normal,F);
        for (unsigned I=0;I<N;++I)
        {
            const auto [X,Y,Z]=M.Vertices[Base+I].Position;
            M.Add({X,Y,Z},Normal,Edge);
            const auto A=C+1+I,B=C+1+(I+1)%N;
            M.Indices.insert(M.Indices.end(),{C,Sign>0. ? B:A,Sign>0. ? A:B});
        }
    };
    Slice(3.65,.47);
    Slice(4.14,.47);Slice(4.22,.399);
    const double Pitch=Kind==0 ? .59:Kind==1 ? .52:.624;
    for (int I=0;I<5;++I)
    {
        const double X=4.33+Pitch*I,H=.4-Cuts[Kind][I];
        Slice(X,.4);Slice(X+.32*Pitch,H);Slice(X+.46*Pitch,H);Slice(X+.83*Pitch,.4);
    }
    Slice(4.35+5.*Pitch,.36);Slice(4.59+5.*Pitch,.088);
    Cap(Mesh::Index(M.Vertices.size())-N,1.);
    Cap(K,-1.);
}

inline void Link(Mesh& M)
{
    // Зазор у конца проволоки сделан на наружной стороне.
    Tube(M,Cut,.054,10,.26,{{1.03,0.,1.13},{1.03,0.,.598},{2.42,0.,.598},
        {2.42,0.,1.485},{1.03,0.,1.485},{1.03,0.,1.146}});
}

inline void Key(Mesh& M,int Kind,double Degrees)
{
    const auto Start=M.Vertices.size();
    Link(M);
    const auto Body=M.Vertices.size();
    const auto Color=Kind==0 ? Brass:Kind==1 ? Steel:Pitted;
    const auto Edge=Kind==0 ? BrassCut:Cut;
    Bow(M,Color,Edge);
    Blade(M,Kind,Color,Edge);
    for (double X:{3.07,3.26,3.45})
        Plaque(M,{X,0.,.208},.91-(X-3.)*.71,.09,.065,.041,Edge,3,Axis::Top);
    const double Tip=Kind==0 ? 7.54:Kind==1 ? 7.19:7.71;
    // Связка на мягкой вставке. Зацеп приподнимает головку над вкладышем.
    for (auto J=Body;J<M.Vertices.size();++J)
    {
        auto& V=M.Vertices[J];
        V.Position[2]+=float(.515+.049*(Tip-V.Position[0]));
        const Point N=Unit({V.Normal[0]+.049*V.Normal[2],V.Normal[1],V.Normal[2]});
        V.Normal[0]=float(N.X);V.Normal[1]=float(N.Y);V.Normal[2]=float(N.Z);
    }
    Yaw(M,Start,{},Degrees);
}

inline void Tag(Mesh& M)
{
    const auto Start=M.Vertices.size();
    Link(M);
    Yaw(M,Start,{},90.);
    // Две опоры, входная перемычка и втулка вокруг отверстия.
    Shell(M,{0.,5.87,.52},Axis::Top,5.57,2.65,.43,.35,Red,6);
    Shell(M,{0.,5.87,.94},Axis::Top,5.18,2.04,.071,.27,Maroon,5);
    Plaque(M,{0.,5.87,1.011},4.91,1.79,.05,.18,Card,5,Axis::Top);
    Print(M,{0.,5.87,1.069},U"ВОРОТА",.785,Ink,true,1);
    for (double S:{-1.,1.})
        Shell(M,{S*.513,2.817,.713},Axis::Top,1.24,.42,.181,.17,Red);
    const auto K=M.Vertices.size();
    Bow(M,Red,BrassCut);
    for (auto J=K;J<M.Vertices.size();++J)
    {
        auto& V=M.Vertices[J];
        V.Position[0]=.75f*(V.Position[0]-2.42f)+2.42f;
        V.Position[1]*=.75f; V.Position[2]+=.7f;
    }
    Yaw(M,K,{},90.);
}

// Два витка заводного кольца из проволоки 1,2 мм.
inline void Coil(Mesh& M)
{
    constexpr unsigned N=12;
    for (unsigned I=0;I<=142;++I)
    {
        const double T=I*2.*Pi/72.,C=std::cos(T),S=std::sin(T);
        const Point P{1.455*C,1.455*S,.981+.137*I/72.};
        const auto K=Mesh::Index(M.Vertices.size());
        for (unsigned J=0;J<N;++J)
        {
            const double A=J*2.*Pi/N;
            const Point U{C*std::cos(A),S*std::cos(A),std::sin(A)};
            M.Add(Plus(P,Scale(U,.06)),U,J==2 || J==3 ? Cut:Bare);
            if (!I) continue;
            const auto B=K+J,D=K+(J+1)%N;
            M.Indices.insert(M.Indices.end(),{B-N,D-N,B,B,D-N,D});
        }
    }
}
}

inline Mesh Stage(){return PosadkaWall::Set::Stage();}
inline Mesh Counter()
{
    Mesh M;
    Metal::Door(M);
    Metal::Countertop(M);
    return M;
}
inline Mesh Tray()
{
    using namespace Metal;
    Mesh M;
    Shell(M,{0.,0.,0.},Axis::Top,20.8,19.3,.37,.83,Steel,6,.11);
    Plaque(M,{0.,0.,.37},19.97,18.41,.14,.72,Grommet,6,Axis::Top);
    for (double S:{-1.,1.})
    {
        Shell(M,{0.,S*10.18,.33},Axis::Top,.38,18.76,2.28,.18,Zinc,5);
        Shell(M,{S*9.41,0.,.33},Axis::Top,20.21,.38,2.28,.18,Zinc,5);
        Tube(M,Bare,.2,15,.54,{{S*9.41,-9.41,2.58},{S*9.41,0.,2.58},{S*9.41,9.41,2.58}});
        Tube(M,Bare,.2,15,.54,{{-9.39,S*10.18,2.58},{0.,S*10.18,2.58},{9.39,S*10.18,2.58}});
    }
    Coil(M);
    Key(M,0,-14.);
    Key(M,1,-93.);
    Key(M,2,164.);
    Tag(M);
    return M;
}
}
