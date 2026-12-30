// №33. Роллета в торце вестибюля Room::Desk, размеры в см.
// Рама закреплена на торце, полотно меняет только Z от 0 до Lift.
// Внутреннюю сторону видим от стойки (со стороны +X).
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaCheckout::Set
{
using PosadkaStory::Handset::Mesh;
inline constexpr double Lift=220.;
inline constexpr PosadkaStory::Handset::Point Button{-202.,-120.,125.};

namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
constexpr Finish Petrol{0x102424,.41f,.125f},Paint{0x29443e,.34f,.122f},
    Zinc{0x6b766f,.43f,.69f},Bare{0xa49e89,.28f,.82f},Oxide{0x572610,.78f,.19f},
    Ochre{0xd5930b,.48f,.05f},Seal{0x101012,.69f,.03f},Dirty{0x242c28,.76f,.08f};

// Торцовая шайба с конкретным шлицем. Для заднего ракурса меняем местами
// локальные оси, а не только нормаль треугольника.
inline void Screw(Mesh& M,Point At,double A,double Size=1.)
{
    const auto Begin=M.Vertices.size();
    M.Part(At,Axis::Back,0.,0.,4,{
        {-.03,.61*Size,0.,Trim},{.088,.61*Size,12.,Zinc},{.115,.51*Size,70.,Steel},
        {.119,.402*Size,82.,Trim},{.23,.387*Size,30.,Nickel},{.275,.287*Size,76.,Bare}});
    Stroke(M,{At.X+.278,At.Y,At.Z},.012,.5*Size,.082*Size,Ink);
    Stroke(M,{At.X+.281,At.Y,At.Z},.012,.091*Size,.377*Size,Ink);
    const double C=std::cos(A),S=std::sin(A);
    for (auto I=Begin;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        for (auto* P:{V.Position,V.Normal})
        {
            const double Y=P[1]-(P==V.Position ? At.Y:0.);
            const double Z=P[2]-(P==V.Position ? At.Z:0.);
            P[1]=float(Y*C-Z*S+(P==V.Position ? At.Y:0.));
            P[2]=float(Y*S+Z*C+(P==V.Position ? At.Z:0.));
        }
    }
}

inline void Stop(Mesh& M)
{
    constexpr double Y=Button.Y,Z=Button.Z;
    Shell(M,{-212.74,Y,Z},Axis::Back,15.,23.,.65,1.33,Steel);
    Shell(M,{-212.13,Y,Z},Axis::Back,12.,17.,4.41,1.28,Panel,4,.42);
    Shell(M,{-207.76,Y,Z},Axis::Back,12.35,17.35,.4,1.35,Rubber);
    Shell(M,{-207.38,Y,Z},Axis::Back,12.45,17.45,1.46,1.37,Ochre,4,.34);
    for (double S:{-1.,1.})
    {
        Screw(M,{-212.09,Y,Z+10.*S},S,.83);
        for (double Q:{-1.,1.}) Screw(M,{-205.93,Y+4.87*Q,Z+7.26*S},Q*.32-S,.79);
    }
    // Грибок, надетый на подпружиненный шток. Защитный жёлтый буртик.
    M.Part({-205.94,Y,Z},Axis::Back,0.,0.,10,{
        {0.,4.68,-18.,Seal},{.19,4.72,18.,Seal},{.32,4.53,68.,Zinc},{.36,4.14,82.,Bakelite},
        {.59,4.1,9.,Bakelite},{.71,3.92,65.,Trim},{.76,2.49,89.,Seal},{1.10,2.41,54.,Steel},
        {1.18,2.16,77.,Zinc},{1.23,1.48,82.,Felt},{2.02,1.46,5.,Bakelite},
        {2.11,2.56,-75.,Maroon},{2.36,2.93,-34.,Vermilion},{2.91,3.03,3.,Record},
        {3.47,2.91,28.,Record},{3.79,2.55,65.,Scarlet},{3.92,1.65,82.,Record},{3.94,.58,87.,Record}});
    const auto Label=M.Vertices.size();
    Pen{M,{-.01,-.82,0.}}.Text(U"СТО",1.61,Ink);
    Pen{M,{-.01,1.59,0.}}.Line(.2,Ink,{{0.,-.8},{0.,.8},{.96,.8},{.96,-.8}});
    Yaw(M,Label,{-205.912,Y,Z+6.12},180.);
    // Штамп трётся слева под пальцами. У нижних винтов эмаль шелушится,
    // в лунках проступают матовый грунт и ржавчина.
    const auto Scuffs=M.Vertices.size();
    Noise Chips{1079u};
    for (int I=0;I<54;++I)
    {
        const double U=Chips.Next(),V=Chips.Next(),L=.26+.26*Chips.Next();
        const double Side=I%3 ? -1.:1.;
        const double H=I<29 ? -7.96+1.76*V:-4.63+9.26*V;
        const double Width=I<29 ? 2.76+1.24*U:4.93+.61*U;
        const auto Flake=I%4==1 ? Oxide:I%3==0 ? Dirty:Bare;
        const double Weight=.037+.079*Chips.Next();
        Pen{M,{-.012,Width*Side,H}}.Line(Weight,Flake,{{0.,0.},{L*.45,Weight},{L,Weight*.34}});
    }
    Pen{M,{-.016,0.,-6.12}}.Line(.31,Ink,{{-1.54,.91},{0.,-.73},{1.54,.91}});
    Pen{M,{-.016,0.,-6.12}}.Line(.31,Ink,{{-1.54,-.09},{0.,-1.73},{1.54,-.09}});
    Yaw(M,Scuffs,{-205.908,Y,Z},180.);
    // Кабельная втулка, стальная труба, скобы и гибкое колено к мотору.
    for (double H:{134.3,135.37,136.44})
        Shell(M,{-210.,Y,H},Axis::Top,2.91,2.91,1.08,1.455,Trim,5,.18);
    Tube(M,Zinc,.76,14,0.,{{-210.,Y,137.26},{-210.,Y,214.}});
    for (double H:{148.,193.})
    {
        Tube(M,Steel,.23,10,.64,{{-212.7,Y-2.49,H},{-209.02,Y-1.1,H},
            {-209.02,Y+1.1,H},{-212.7,Y+2.49,H}});
        for (double Q:{-1.,1.}) Screw(M,{-212.68,Y+2.46*Q,H},H-.4*Q,.82);
    }
    Tube(M,Rubber,.71,12,6.,{{-210.,Y,213.8},{-210.,Y,245.},{-210.,-111.,245.}});
    for (int I=0;I<12;++I)
        Shell(M,{-210.,Y,213.81+.48*I},Axis::Top,1.89,1.89,.34,.945,I ? Seal:Steel,3);
}

inline void Portal(Mesh& M)
{
    // 2,08 м между направляющими. Каркас и боковины примыкают к старым стенам.
    for (double S:{-1.,1.})
    {
        Stroke(M,{-218.,157.*S,131.},10.6,100.,262.,Plaster);
        for (int I=0;I<4;++I)
        {
            const double Y=S*(119.5+25.*I);
            Shell(M,{-223.25,Y,131.},Axis::Face,24.8,261.,1.41,.96,I%2 ? Elm:Ash);
            Plaque(M,{-224.59,Y,129.},22.,246.,.63,.88,Lacquer);
            Shell(M,{-212.72,Y,45.},Axis::Back,24.8,90.,1.57,.74,Pine);
            Plaque(M,{-211.22,Y,44.},21.,79.,.51,1.3,Petrol,3,Axis::Back);
        }
        for (double Z:{5.,90.})
            Shell(M,{-212.56,S*159.45,Z},Axis::Back,94.91,Z<6. ? 9.4:3.71,3.08,.68,Elm,3,.33);
        // Две щеки профиля охватывают полотно. Съёмная кромка и ворс
        // трутся вдоль крайних участков каждой ламели.
        for (double D:{-1.,1.})
        {
            const auto A=D<0. ? Axis::Face:Axis::Back;
            Shell(M,{-218.+1.61*D,107.44*S,115.},A,6.88,229.99,4.74,.51,Paint,4,.31);
            Shell(M,{-218.+1.31*D,104.56*S,115.},A,.95,229.98,.42,.22,Seal);
            Shell(M,{-218.+6.29*D,104.64*S,115.},A,.24,229.96,.14,.12,Zinc);
            for (double H:{12.,61.,119.,173.,222.})
            {
                const auto Start=M.Vertices.size();
                Screw(M,{0.,0.,0.},.023*H+S*.51);
                Yaw(M,Start,{-218.+6.34*D,107.31*S,H},D>0. ? 0.:180.);
            }
        }
    }
    // Две половины сервисного кожуха. Между ними остаётся горловина,
    // сверху за потолком скрыт запас полотна.
    for (double S:{-1.,1.})
    {
        const auto A=S<0. ? Axis::Face:Axis::Back;
        Shell(M,{-218.+1.85*S,0.,246.},A,226.,32.,13.22,1.37,Petrol,5,.92);
        Plaque(M,{-218.+15.04*S,0.,246.},222.69,27.9,.34,1.09,Paint,4,A);
        Tube(M,Zinc,.24,9,0.,{{-218.+13.88*S,-112.,230.1},{-218.+13.88*S,112.,230.1}});
        for (double D:{-1.,1.})
        {
            for (int I=-2;I<=2;++I)
            {
                const auto Start=M.Vertices.size();
                Screw(M,{},.23*I+.83*D);
                Yaw(M,Start,{-218.+15.37*S,I*53.,246.+D*11.23},S>0. ? 0.:180.);
            }
        }
        for (int I=0;I<8;++I)
        {
            const double Y=-102.+I*2.62;
            Shell(M,{-218.+15.36*S,Y,246.},A,1.52,11.68,.22,.74,Ink);
            Shell(M,{-218.+15.49*S,Y+.46*S,246.},A,.63,11.82,.59,.31,Paint);
        }
    }
    const auto Mark=M.Vertices.size();
    Pen{M,{0.,0.,0.}}.Text(U"СТАРЛЕТ",9.8,Sheet,.13);
    Pen{M,{0.,-39.,0.}}.Star(6.64,Ochre);
    Pen{M,{0.,39.,0.}}.Star(6.64,Ochre);
    Yaw(M,Mark,{-202.596,0.,246.},180.);
    Pen{M,{-233.404,0.,246.}}.Text(U"МОТЕЛЬ",9.8,Sheet,.13);
}

// Сечение прокатной ламели. Загибы в замке выступают над полкой,
// снизу выпуклый буртик и две продольные канавки. Пыль остаётся в выемках.
inline void Skin(Mesh& M,int Row,double Side)
{
    struct Fold {double Z,X;};
    static constexpr Fold Line[]={{0.,.33},{.12,.49},{.23,.78},{.41,.86},{.55,.82},{.62,.7},
        {.77,.68},{.86,.81},{1.3,.83},{3.72,.96},{5.32,.84},{5.43,.67},{5.57,.68},
        {5.67,.79},{5.85,.83},{5.96,.79},{6.11,.49},{6.2,.33}};
    constexpr unsigned Count=sizeof(Line)/sizeof(Fold);
    static constexpr double Rib[]={-106.32,-104.,-103.1,-92.,-66.,-33.,-21.,-13.,-7.,-2.,6.,22.,48.,76.,97.,103.3,104.,106.32};
    const double H=7.6+Row*6.2;
    const auto Press=[](double Y,double Z)
    {
        // Неглубокая вмятина после старого удара внизу двери.
        const double U=(Y+11.)/10.,V=(Z-49.-.25*Y)/4.1;
        return .26*std::exp(-U*U-V*V);
    };
    unsigned Column=0;
    for (double Y:Rib)
    {
        // Поперечные рёбра нужны лишь вдоль направляющих и у вмятины.
        if ((Row<3 || Row>9) && Y>=-21. && Y<=22. && Y!=-2.) continue;
        for (unsigned J=0;J<Count;++J)
        {
            const auto A=Line[J==0 ? J:J-1],B=Line[J+1==Count ? J:J+1];
            const double Z=H+Line[J].Z;
            const double P=Press(Y,Z);
            const auto N=Unit({Side,-Side*(Press(Y+.1,Z)-P)*10.,
                (A.X-B.X)/(B.Z-A.Z)-Side*(Press(Y,Z+.1)-P)*10.});
            const double Wear=.5+.5*std::sin(Y*7.3+Row*8.12+Side*Y*.341);
            const unsigned R=unsigned(9.*Wear);
            const Finish F{0x41534a+0x010101*R,.391f+.129f*float(Wear),.219f};
            const bool Edge=std::abs(Y)>103.8;
            const auto Surface=J==0 || J+1==Count ? Seal:J==5 || J==12 ? Dirty:
                Edge ? (Row<8 && Wear<.44 ? Oxide:Zinc):Row<3 ? Petrol:F;
            const auto K=Mesh::Index(M.Vertices.size());
            M.Add({-218.+Side*Line[J].X+P,Y,Z},N,Surface);
            if (Column && J)
            {
                const auto L=K-Count;
                if (Side>0.) M.Indices.insert(M.Indices.end(),{L-1,L,K-1,L,K,K-1});
                else M.Indices.insert(M.Indices.end(),{L-1,K-1,L,L,K-1,K});
            }
        }
        ++Column;
    }
}

inline void Sill(Mesh& M)
{
    // Обжимная рейка, сменная резина и два клипсовых отражателя.
    Shell(M,{-219.04,0.,4.47},Axis::Back,212.62,6.26,2.08,.47,Petrol,4,.28);
    Shell(M,{-218.87,0.,.78},Axis::Back,211.5,1.56,1.74,.58,Rubber,4,.37);
    Tube(M,Trim,.14,10,0.,{{-217.03,-103.,1.97},{-217.03,103.,1.97}});
    Tube(M,Steel,.126,10,0.,{{-217.03,-103.,7.07},{-217.03,103.,7.07}});
    for (double S:{-1.,1.}) for (int Side:{0,1})
    {
        const auto Start=M.Vertices.size();
        Shell(M,{-216.97,78.*S,4.5},Axis::Back,31.,4.21,.56,.48,FramePaint);
        Plaque(M,{-216.466,78.*S,4.5},29.7,3.53,.16,.27,Ochre,3,Axis::Back);
        for (int J=-2;J<=2;++J)
        {
            const auto K=Mesh::Index(M.Vertices.size());
            for (double H:{-1.,1.}) for (double D:{-1.,1.})
                M.Add({-216.286,78.*S+J*5.4+H*1.31*S+1.3*D,4.5+1.76*H},{1.,0.,0.},Bakelite);
            M.Indices.insert(M.Indices.end(),{K,K+2,K+1,K+2,K+3,K+1});
        }
        for (double Y:{18.,56.,98.}) Screw(M,{-216.965,S*Y,4.51},Y*.13*S);
        if (Side) Yaw(M,Start,{-436.,0.,0.},180.);
    }
}
// Снаружи камера видит только полосу двора через проём. Тёмный крашеный
// профлист ведёт до углов кадра, внизу подгиб и брызги с мокрого асфальта.
inline void Fence(Mesh& M)
{
    constexpr Finish Slate{0x1a262b,.49f,.32f};
    Stroke(M,{-697.,0.,137.},12.,936.,282.,Dirty);
    Stroke(M,{-687.,0.,12.},10.,936.,34.,Zinc);
    Shell(M,{-686.,0.,28.},Axis::Top,936.,16.,3.4,1.37,Trim,3,.71);
    for (int I=-41;I<=41;++I)
    {
        const double Y=I*11.;
        const double Stain=std::sin(.49*I)+std::sin(1.15*I);
        const double Mud=43.+4.45*Stain;
        const auto SheetMetal=I%11==0 ? Panel:Slate;
        const auto Strip=[&](double U,double V,double X0,double X1,Finish F)
        {
            const auto K=Mesh::Index(M.Vertices.size());
            const auto Normal=Unit({V-U,X0-X1,0.});
            for (double Z:{31.,Mud,282.})
            {
                M.Add({X0,Y+U,Z},Normal,Z<=31. ? Dirty:F);
                M.Add({X1,Y+V,Z},Normal,Z<=31. ? Dirty:F);
            }
            for (auto A:{K,K+2}) M.Indices.insert(M.Indices.end(),{A,A+2,A+1,A+1,A+2,A+3});
        };
        Strip(-5.5,-1.5,-690.,-690.,SheetMetal);
        Strip(-1.5,-.61,-690.,-688.,Lip);
        Strip(-.61,.61,-688.,-688.,SheetMetal);
        Strip(.61,1.5,-688.,-690.,Trim);
        Strip(1.5,5.5,-690.,-690.,SheetMetal);
    }
    for (int I=-2;I<=2;++I)
    {
        const double Y=I*165.+44.;
        Plaque(M,{-688.1,Y,153.5},7.41,245.,5.3,.64,Petrol,2,Axis::Back);
        for (double Z:{49.,258.})
        {
            Plaque(M,{-682.97,Y,Z},10.,7.4,.81,.51,Steel,2,Axis::Back);
            Plaque(M,{-682.2,Y,Z},2.1,2.1,.69,1.05,Nickel,3,Axis::Back);
        }
    }
    Shell(M,{-688.,0.,281.6},Axis::Top,928.,17.,4.8,2.21,Slate,4,.61);
}

inline void Wet(Mesh& M)
{
    constexpr Finish Asphalt{0x131619,.67f,.031f},RoadPaint{0x6a674e,.47f,.008f},
        Pool{0x0b1015,.09f,.012f},Shore{0x0e1214,.29f,.02f};
    Stroke(M,{-460.25,0.,-7.},439.5,939.,4.,Asphalt);
    // Нижний порог и бордюр отделяют двор от приёмной.
    Shell(M,{-247.,0.,-5.},Axis::Top,251.,14.,4.96,.93,Zinc,3,.69);
    for (double X:{-243.,-247.,-251.}) Stroke(M,{X,0.,-.01},1.14,209.,.08,Seal);
    for (int I=-4;I<=4;++I)
        Shell(M,{-659.,102.*I,-5.},Axis::Top,101.79,48.,18.,1.62,I%3 ? Trim:Steel,3,1.24);
    for (double Y:{-134.,134.})
    {
        Noise Breaks{Y>0. ? 713u:920u};
        for (int I=0;I<26;++I)
        {
            const double Length=4.32+5.26*Breaks.Next();
            const double Offset=1.87*Breaks.Next()-.915;
            Stroke(M,{-320.-10.1*I,Y+Offset,-4.984},Length,6.2+Breaks.Next(),.037,RoadPaint);
        }
    }
    // При неровной границе маленькие лужи расходятся от впадин.
    const auto Puddle=[&](Point Centre,double RX,double RY,double Phase)
    {
        const auto K=Mesh::Index(M.Vertices.size());
        M.Add(Centre,{0.,0.,1.},Pool);
        constexpr unsigned Div=36;
        for (unsigned I=0;I<Div;++I)
        {
            const double A=2.*Pi*I/Div;
            const double R=.92+.09*std::cos(3.*A-Phase)+.08*std::sin(5.*A+.23)+.073*std::cos(9.*A);
            for (double S:{.86,1.})
            {
                M.Add(Plus(Centre,{RX*S*R*std::cos(A),RY*S*R*std::sin(A),S==1. ? -.05:0.}),
                    {0.,0.,1.},S==1. ? Shore:Pool);
            }
            const auto A0=K+1+I*2,B0=K+1+((I+1)%Div)*2;
            M.Indices.insert(M.Indices.end(),{K,B0,A0,A0,B0,A0+1,A0+1,B0,B0+1});
        }
    };
    Puddle({-415.,44.,-4.9},62.,72.,.83);
    Puddle({-489.,-61.,-4.9},31.,39.,1.47);
    Puddle({-561.,188.,-4.9},29.,39.,3.42);
    Puddle({-325.,-43.,-4.9},27.,58.,2.73);
}

// С дальнего плана читаются сколы фаски и зазоры между досками.
// В отличие от арматуры у камеры, у досок фаска плоская, без галтелей.
inline void BoardCut(Mesh& M,Point P,Axis A,double W,double H,double D,Finish F)
{
    M.Part(P,A,W*.5-.46,H*.5-.46,1,{{0.,.18,-79.,F},{.28,.46,0.,F},
        {D-.28,.46,0.,F},{D,.18,79.,F}});
}

inline void Crates(Mesh& M)
{
    constexpr Finish Board{0x714727,.79f,.01f},Patch{0x624027,.71f,0.f};
    const auto Begin=M.Vertices.size();
    for (double X:{-34.,0.,34.})
        BoardCut(M,{X,0.,0.},Axis::Top,116.,9.4,9.1,Patch);
    for (int I=-4;I<=4;++I)
        BoardCut(M,{0.,13.2*I,9.1},Axis::Top,11.84,80.,2.2,I%3 ? Board:Scratch);
    const auto Crate=[&](Point At,double A)
    {
        const auto Start=M.Vertices.size();
        for (double S:{-1.,1.}) for (double D:{-1.,1.})
            Stroke(M,{14.75*S,23.7*D,20.},4.5,5.4,40.,Patch);
        for (double S:{-1.,1.})
        {
            for (int I=0;I<4;++I)
            {
                const double Z=5.+10.*I;
                BoardCut(M,{16.84*S,0.,Z},S>0. ? Axis::Back:Axis::Face,57.,9.27,1.64,I==2 ? Patch:Board);
                BoardCut(M,{0.,27.32*S,Z-5.},Axis::Top,1.85,34.,9.65,I==1 ? Grain:Patch);
                Stroke(M,{18.52,23.59*S,Z},.13,.38,.38,Trim);
            }
            Plaque(M,{18.41,12.*S,20.},2.38,40.,.37,.37,Zinc,2,Axis::Back);
        }
        Stroke(M,{0.,0.,39.4},34.,52.,1.18,Patch);
        Yaw(M,Start,At,A);
    };
    Crate({16.,-28.,11.3},-4.);
    Crate({12.,31.,11.3},2.);
    Crate({11.,26.,51.3},-7.);
    Yaw(M,Begin,{-536.,-201.,-5.},-12.);
}

inline void YardLamp(Mesh& M)
{
    constexpr Finish Sodium{0xffcd71,.29f,.01f};
    Shell(M,{-650.,244.,13.},Axis::Top,23.6,24.8,3.2,3.16,Steel);
    Tube(M,Trim,3.63,16,0.,{{-650.,244.,16.},{-650.,244.,253.}});
    for (double Z:{18.,218.,251.})
        Shell(M,{-650.,244.,Z},Axis::Top,9.22,9.22,2.91,4.61,Steel,5,.68);
    Tube(M,Zinc,2.52,15,10.,{{-650.,244.,253.},{-650.,244.,267.},{-594.,227.,267.},{-594.,227.,254.}});
    Tube(M,Wire,.61,9,6.,{{-649.,246.,219.},{-647.,246.,259.},{-600.,232.,265.},{-594.,227.,253.}});
    M.Part({-594.,227.,257.},Axis::Bottom,0.,0.,8,{
        {0.,4.7,-82.,Trim},{2.,6.,-11.,Zinc},{4.8,6.44,-4.,Trim},{9.,17.36,-47.,Petrol},
        {10.86,19.31,-29.,Paint},{11.34,19.4,3.,Zinc},{12.,18.91,66.,Zinc},
        {12.15,12.61,89.,Porcelain},{14.3,10.32,36.,Sodium},{15.92,7.82,65.,Sodium},
        {16.42,5.33,80.,Sodium},{16.64,1.2,87.,Sodium}});
}

}

inline Mesh Frame()
{
    Mesh M;
    Detail::Portal(M);
    Detail::Stop(M);
    Detail::Wet(M);
    Detail::Fence(M);
    Detail::Crates(M);
    Detail::YardLamp(M);
    return M;
}

inline Mesh Shutter()
{
    Mesh M;
    Detail::Sill(M);
    for (int I=0;I<37;++I)
        for (double Side:{-1.,1.}) Detail::Skin(M,I,Side);
    return M;
}
}
