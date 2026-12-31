// №43 «За стенкой». Сервисный бокс, единицы UE (см).
// Сначала строим стену лицом к −X, затем разворачиваем к камерам.
// Верстак с телефонами и всё, что движется, живёт отдельно от помещения.
#pragma once
#include "PosadkaDawnParcel.h"

namespace PosadkaWall::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaDawn::Parcel::Bench::Print;
constexpr Finish Chalk{0x9c9779,.94f,.002f},Mortar{0x4a4337,.97f,.002f},
    Dusk{0x15191a,.73f,.19f},Slag{0x282320,.92f,.028f},Tar{0x080804,.24f,.03f},
    Ochre{0x703212,.85f,.12f},Rust{0x351609,.82f,.19f},Alloy{0x333d3a,.48f,.59f},
    Duct{0x232d2c,.56f,.42f},Teal{0x103536,.59f,.14f},BottleGreen{0x142322,.72f,.07f},
    Copper{0xae5122,.31f,.81f},Union{0xa96829,.32f,.78f},Flux{0x244536,.81f,.09f},
    LampWhite{0xffebc6,.27f,.006f},LampBlue{0xccdeea,.37f,.04f},
    Poster{0x090e11,.37f,.22f},Rose{0x971006,.41f,.11f},Orange{0xca4109,.39f,.21f},
    Cord{0x7d1708,.54f,.011f},Enamel{0x520c09,.48f,.23f},Spring{0x131818,.33f,.72f};
inline Finish Stain(Finish F,double Bright)
{
    const auto C=[&](int D){return unsigned(std::clamp(((F.RGB>>D)&255u)*Bright,0.,255.))<<D;};
    return {C(16)|C(8)|C(0),F.Rough,F.Metal};
}

// Замасленные следы у станка и на пути домкрата. Граница пятна
// задаётся полярным контуром, блеск зависит от толщины валика.
inline void Pool(Mesh& M,double X,double Y,double R,double W,double Phase)
{
    const auto K=Mesh::Index(M.Vertices.size());
    M.Add({X,Y,.026},{0.,0.,1.},Tar);
    constexpr int N=27;
    for (int J=0;J<2;++J) for (int I=0;I<N;++I)
    {
        const double T=2.*Pi*I/N;
        const double Radius=R*(1.+.16*std::sin(4.*T+Phase)+.11*std::cos(7.*T-Phase))*(J ? 1.:.75);
        const double DX=std::cos(T),DY=std::sin(T);
        M.Add({X+Radius*DX,Y+Radius*W*DY,J ? .012:.027},Unit({.035*DX,.035*DY,1.}),J ? Slag:Tar);
    }
    for (int I=0;I<N;++I)
    {
        const auto A=K+1+I,B=K+1+(I+1)%N;
        M.Indices.insert(M.Indices.end(),{K,B,A,A,B,B+N,A,B+N,A+N});
    }
}
inline void Floor(Mesh& M,Noise& G)
{
    const auto K=Mesh::Index(M.Vertices.size());
    for (int J=0;J<=80;++J) for (int I=0;I<=50;++I)
    {
        const double X=-527.+580.*I/50.,Y=-450.+900.*J/80.;
        const double R=std::hypot(.031*X,(Y-279.)*.023);
        const double Shiny=std::exp(-.55*(R-1.4)*(R-1.4))+.52*std::exp(-.001*Y*Y);
        const double Track=std::exp(-.006*std::pow(std::abs(Y+265.)-72.+X*.033,2));
        const double W=.83+.19*std::sin(X*.04+Y*.073)+.27*G.Next()-.39*Shiny-.38*Track;
        const double A=.085*(G.Next()-.5),B=.093*(G.Next()-.5);
        const Finish Stone{0x43423d,float(.88-.22*Shiny-.16*Track),.009f};
        M.Add({X,Y,0.},Unit({A,B,1.}),Stain(Stone,W));
        if (!I || !J) continue;
        const auto D=K+J*51+I;
        M.Indices.insert(M.Indices.end(),{D-52,D,D-51,D-52,D-1,D});
    }
    for (double X:{-442.,-212.,11.})
    {
        const Pen P{M,{X,0.,.013},true};
        P.Line(.32,Slag,{{-450.,0.},{450.,0.}});
        for (int I=0;I<7;++I)
        {
            const double U=-380.+I*118.+G.Next()*51.,H=7.+G.Next()*21.;
            P.Line(.134,Slag,{{U,0.},{U-1.7,3.},{U+3.,H*.5},{U+7.1,H*.61},{U+3.7,H}});
        }
    }
    Pool(M,-34.,303.,19.,.66,4.);
    Pool(M,-60.,287.,6.,.63,1.);
    Pool(M,-84.,355.,11.,.79,12.);
    for (int I=0;I<15;++I)
    {
        const double X=-97.+I*3.8,Y=233.+G.Next()*27.;
        Pool(M,X,Y,.46+G.Next()*.81,.71,I*2.);
    }
}

inline void Wall(Mesh& M,Noise& G)
{
    Stroke(M,{57.4,0.,154.},8.,900.,308.,Mortar);
    // Старый известковый слой над жестяным фартуком.
    const auto Start=Mesh::Index(M.Vertices.size());
    for (int J=0;J<=23;++J) for (int I=0;I<=100;++I)
    {
        const double Y=-450.+9.*I,Z=119.+J*8.;
        const double Dust=std::exp(-J*.27)+.73*std::exp((J-23)*.5);
        const double Leak=std::exp(-.002*std::pow(Y+91.,2))*.39*std::exp(-.036*std::abs(Z-146.));
        const double W=.89+.12*G.Next()-.32*Dust-Leak+.05*std::sin(.061*Y+.034*Z);
        const double A=.095*(G.Next()-.5),B=.085*(G.Next()-.5);
        M.Add({53.+.21*G.Next(),Y,Z},Unit({-1.,A,B}),Stain(Chalk,W));
        if (I && J)
        {
            const auto D=Start+J*101+I;
            M.Indices.insert(M.Indices.end(),{D-102,D-101,D,D-102,D,D-1});
        }
    }
    // Подслой раствора виден вокруг анкеров и от местных сколов у швов.
    for (int I=0;I<38;++I)
    {
        const double Y=I<27 ? -405.+I*30.+G.Next()*17.:-98.+G.Next()*13.;
        const double Z=I<27 ? 122.+G.Next()*7.:139.+G.Next()*33.;
        const double H=.41+G.Next()*1.04,L=1.+G.Next()*4.;
        Pen{M,{52.94,Y,Z}}.Line(H,Stain(Mortar,.94+.34*G.Next()),{{-L,.62},{-L*.42,0.},{0.,.19},{L,.87}});
        Pen{M,{52.89,Y,Z}}.Line(.12,Ivory,{{-L,.75+H*.43},{-L*.42,H*.47},{0.,H*.45+.23}});
    }
    Pen{M,{52.89,94.,220.}}.Line(.19,Slag,{{0.,0.},{2.8,-6.7},{7.6,-8.},{6.2,-11.},{9.,-14.6},
        {8.4,-21.},{12.,-28.},{13.8,-34.7},{21.,-38.1}});
    Pen{M,{52.9,94.,220.}}.Line(.11,Mortar,{{9.,-14.6},{5.2,-16.7},{4.1,-21.},{.8,-23.4}});

    // Гнутый лист с фальцем, винтами и следами от воды под шайбами.
    for (int I=0;I<10;++I)
    {
        const double Y=-405.+90.*I;
        const auto F=Stain(Teal,.78+.3*G.Next());
        Shell(M,{53.4,Y,71.},Axis::Face,89.92,100.,.79,.43,F,2,.22);
        for (int J=-5;J<=5;++J)
            Plaque(M,{52.64,Y+J*7.62,70.},2.56,85.,.58,1.18,Stain(F,1.17),2);
        Stroke(M,{52.13,Y+43.8,71.},1.,1.32,99.8,Alloy);
        for (double Z:{29.,86.,115.})
        {
            const double U=Y+43.8;
            Disk(M,{51.65,U,Z},1.06,.17,Rust,4);
            Disk(M,{51.44,U,Z},.61,.39,Steel,3);
            const double L=2.+G.Next()*6.;
            Pen{M,{52.55,U-1.,Z}}.Line(.26,Ochre,{{0.,0.},{-.06,-L*.73},{-.23,-L}});
        }
    }
    Stroke(M,{51.3,0.,120.},3.4,900.,3.,Alloy);
    Stroke(M,{49.72,0.,121.6},.41,899.,.43,Nickel);
    for (int I=0;I<30;++I)
    {
        const double Y=-435.+I*30.;
        Shell(M,{53.4,Y,10.53},Axis::Face,29.61,20.74,4.7,.73,Stain(Dusk,.65+.5*G.Next()),2,.27);
    }
    Stroke(M,{50.72,0.,21.37},5.36,900.,.76,Trim);
}

inline void Plate(Mesh& M)
{
    // Знак клуба на старой эмалированной номерной подложке.
    Shell(M,{52.92,4.,182.},Axis::Face,84.,39.,2.1,3.,Alloy,4,.4);
    Plaque(M,{50.82,4.,182.},82.3,37.8,.73,2.56,Porcelain);
    Shell(M,{50.1,4.,182.},Axis::Face,80.,35.5,.45,2.1,Poster,4);
    Print(M,{49.56,-4.15,187.3},U"БПА",16.8,Ivory,false,1);
    Print(M,{49.56,28.1,187.3},U"Н",16.8,Rose,false,1);
    Print(M,{49.56,4.,171.4},U"ХАРОВСК",6.8,Ivory,false);
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
    {
        const double Y=4.+37.51*S,Z=182.+15.2*D;
        Disk(M,{49.7,Y,Z},.83,.41,Nickel,4);
        Pen{M,{49.21,Y,Z}}.Line(.15,Wire,{{-.41,.28},{.4,-.27}});
    }
}

inline void Gauge(Mesh& M)
{
    // Манометр на кронштейне, шкала до 12 бар, зона отключения реле.
    constexpr double Y=-108.,Z=177.;
    M.Part({52.92,Y,Z},Axis::Face,0.,0.,12,{{0.,10.,-58.,Slag},{1.32,10.,23.,Alloy},
        {1.9,8.62,54.,Alloy},{6.44,8.62,0.,Wire},{6.96,9.22,-32.,Nickel},
        {7.89,9.22,14.,Steel},{8.21,8.8,42.,Nickel},{8.21,8.09,86.,Trim},{7.8,7.85,101.,Bakelite}});
    Disk(M,{45.18,Y,Z},7.84,.27,Porcelain,11);
    const Pen Paint{M,{44.86,Y,Z}};
    for (int I=0;I<=48;++I)
    {
        const double A=(225.-5.625*I)*Pi/180.,U=std::cos(A),V=std::sin(A);
        const double R=I%4==0 ? 5.91:6.55;
        Paint.Line(I%4==0 ? .177:.084,I>36 ? Rose:Ink,{{R*U,R*V},{7.22*U,7.22*V}});
    }
    Pen{M,{44.85,Y,Z+4.76}}.Text(U"6",1.23,Ink);
    Pen{M,{44.85,Y-3.46,Z-3.08}}.Text(U"0",1.28,Ink);
    Pen{M,{44.85,Y+3.18,Z-3.11}}.Text(U"12",1.16,Ink);
    Print(M,{44.86,Y,Z-1.95},U"БАР",.83,Ink,false);
    Pen{M,{44.72,Y,Z}}.Line(.23,Rose,{{-1.73,-1.36},{5.09,3.98}});
    Disk(M,{44.88,Y,Z},.74,.49,Brass,5);
    Tube(M,Union,1.62,14,0.,{{48.,Y,158.},{48.,Y,169.}});
    M.Part({48.,Y,160.},Axis::Top,0.,0.,3,{{0.,2.4,-68.,Brass},{4.3,2.4,72.,Gilt}});
}

inline void Air(Mesh& M)
{
    // Медь Ø22 выходит из стены, поворачивает за правым плечом.
    // Тройники, пайка, обжимные скобы и переход на армированный рукав.
    Tube(M,Copper,1.1,19,6.,{{53.,-91.,251.},{45.,-91.,251.},{45.,-91.,151.},
        {45.,-113.,151.},{45.,-174.,151.}});
    Disk(M,{53.,-91.,251.},4.3,1.,Slag,6);
    Disk(M,{52.,-91.,251.},3.42,.7,Steel,6);
    for (double H:{162.,196.,233.})
    {
        M.Part({45.,-91.,H},Axis::Top,0.,0.,6,{{0.,1.49,-53.,Copper},{.7,1.56,12.,Flux},
            {1.8,1.73,-14.,Union},{2.09,1.89,23.,Brass},{4.18,1.89,0.,Brass},
            {4.61,1.45,49.,Gilt},{5.51,1.36,27.,Copper}});
        Stroke(M,{49.6,-91.,H+1.6},6.8,1.73,1.36,Alloy);
        Plaque(M,{53.,-91.,H+1.6},8.,4.18,1.1,.72,Duct);
        for (double S:{-1.,1.}) Disk(M,{51.9,-91.+S*2.92,H+1.6},.63,.51,Nickel,3);
    }
    for (double Y:{-108.,-158.,-173.})
    {
        Tube(M,Union,1.92,14,0.,{{45.,Y-2.67,151.},{45.,Y+2.67,151.}});
        for (double S:{-1.,1.})
            Tube(M,Copper,1.53,14,0.,{{45.,Y+2.64*S,151.},{45.,Y+3.71*S,151.}});
    }
    Tube(M,Union,1.41,14,3.,{{45.,-108.,151.},{45.,-108.,156.},{48.,-108.,159.}});
    Tube(M,Copper,1.12,12,0.,{{45.,-158.,125.},{45.,-158.,151.}});
    M.Part({45.,-158.,126.},Axis::Top,0.,0.,6,{{0.,2.37,-69.,Union},{4.,2.41,0.,Union},
        {5.1,3.,11.,Steel},{12.2,3.,0.,Steel},{12.52,2.38,56.,Nickel},{14.,1.86,39.,Brass}});
    Tube(M,Nickel,.89,12,0.,{{45.,-158.,134.},{38.,-158.,134.}});
    Plaque(M,{38.,-163.72,134.},15.,2.58,1.41,1.1,Rose,4);
    Disk(M,{36.66,-158.,134.},.91,.51,Steel,4);
    // Настенный держатель. Ось катушки вдоль X, шаг больше диаметра шланга.
    Shell(M,{53.,-210.,167.},Axis::Face,21.,66.,3.5,2.11,Duct);
    Tube(M,Alloy,2.94,18,0.,{{49.5,-210.,192.},{30.,-210.,192.}});
    Disk(M,{31.,-210.,192.},5.6,1.75,Steel,8);
    Tube(M,Cord,.98,12,11.,{{45.,-175.7,151.},{45.,-186.,151.},{45.,-188.,174.}});
    constexpr int Segments=320,Radial=10;
    const auto K=Mesh::Index(M.Vertices.size());
    for (int I=0;I<=Segments;++I)
    {
        const double T=I*2.*Pi/64.,X=45.-I*.036;
        const double U=std::cos(T),V=std::sin(T);
        for (int J=0;J<=Radial;++J)
        {
            const double A=J*2.*Pi/Radial,H=std::cos(A),R=std::sin(A);
            const Point N{H,U*R,V*R};
            M.Add(Plus({X,-210.+22.*U,174.+22.*V},Scale(N,.98)),N,J==3 ? Orange:Cord);
            if (!I || !J) continue;
            const auto D=K+I*(Radial+1)+J;
            M.Indices.insert(M.Indices.end(),{D-12,D-1,D,D-12,D,D-11});
        }
    }
    Tube(M,Cord,.98,13,11.,{{33.48,-188.,174.},{33.,-185.,137.},{29.,-211.,113.},{29.,-211.,94.}});
    M.Part({29.,-211.,94.},Axis::Bottom,0.,0.,5,{{0.,1.4,-63.,Spring},{5.,1.4,0.,Spring},
        {5.7,1.65,-17.,Nickel},{12.,1.65,0.,Union},{12.5,1.38,42.,Brass}});
    Tube(M,Nickel,.64,11,2.4,{{29.,-211.,81.6},{29.,-211.,76.},{29.,-215.,74.}});
    Tube(M,Brass,1.26,14,0.,{{29.,-214.,74.5},{29.,-217.,73.}});
    Gauge(M);
}

inline void Supply(Mesh& M)
{
    // Отсечной кран под отводом питает пресс. У каждой опоры видны
    // башмак, скоба и шпилька. Масловлагоотделитель перед быстросъёмом.
    Tube(M,Copper,1.11,15,8.,{{45.,-158.,126.},{45.,-158.,99.},{45.,339.,99.},{45.,339.,68.}});
    for (double Y:{-139.,-61.,18.,96.,174.,252.,321.})
    {
        Stroke(M,{49.2,Y,99.},6.6,1.6,8.,Dusk);
        Tube(M,Steel,1.51,13,0.,{{45.,Y-1.34,99.},{45.,Y+1.34,99.}});
        for (double S:{-1.,1.}) Disk(M,{45.91,Y,99.+2.91*S},.55,.39,Steel,4);
    }
    for (double Y:{-108.,52.,286.})
    {
        Tube(M,Union,1.6,13,0.,{{45.,Y-2.09,99.},{45.,Y+2.09,99.}});
        for (double S:{-1.,1.})
            Tube(M,Flux,1.32,13,0.,{{45.,Y+2.09*S,99.},{45.,Y+2.5*S,99.}});
    }
    M.Part({45.,339.,48.},Axis::Top,0.,0.,7,{{0.,1.3,-61.,Brass},{2.,1.45,5.,Brass},
        {3.2,3.15,-49.,Spring},{13.,3.11,0.,Alloy},{14.,4.5,-42.,Orange},
        {18.,4.47,1.,Enamel},{19.6,1.52,65.,Copper},{21.,1.52,0.,Union}});
    Tube(M,Wire,1.18,14,8.,{{45.,339.,48.},{45.,339.,29.},{35.,346.,16.},{14.,341.,16.},
        {14.,336.,45.},{18.,316.,45.}});
    Tube(M,Union,1.84,16,0.,{{17.96,316.,45.},{17.,321.,45.}});
}

inline void Wear(Mesh& M,Noise& G)
{
    // Потёртости под шлангом и около ручек. Пятна по границе старого
    // крепления трубы, тёмные подтеки с открытых саморезов.
    for (int I=0;I<57;++I)
    {
        const double A=G.Next()*2.*Pi,R=22.+(G.Next()-.5)*11.;
        const double Y=-210.+R*std::cos(A),Z=174.+R*std::sin(A);
        const double C=std::cos(A),S=std::sin(A);
        const Pen P{M,{52.93,Y,Z}};
        P.Line(.12+G.Next()*.31,I%4 ? Mortar:Slag,{{-S*2.,C*2.},{0.,0.},{S*2.38,-C*2.38}});
    }
    for (double Side:{-1.,1.})
    {
        for (int I=0;I<24;++I)
        {
            const double Y=171.+Side*(3.+G.Next()*9.),Z=134.+G.Next()*19.;
            Pen{M,{29.65,Y,Z}}.Line(.05+G.Next()*.22,I%3 ? Trim:Dusk,{{-.78,.3},{.41,-.14},{1.84,.2}});
        }
    }
    for (double U:{-119.,-41.,34.,107.,254.})
    {
        const double H=135.+83.*G.Next();
        Disk(M,{53.03,U,H},1.03,.21,Ochre,5);
        Disk(M,{52.8,U,H},.48,.11,Slag,5);
        for (int I=0;I<6;++I)
        {
            const double Y=U-.89+G.Next()*1.69,L=4.+G.Next()*11.;
            Pen{M,{52.98,Y,H}}.Line(.051+.13*G.Next(),I%3 ? Mortar:Ochre,
                {{0.,-.6},{.07,-L*.28},{-.22,-L*.71},{.1,-L}});
        }
    }
    for (int I=0;I<138;++I)
    {
        const int N=int(G.Next()*10.);
        const double Y=-405.+90.*N+(int(G.Next()*10.)-5.)*7.62+3.32;
        const double Z=38.+G.Next()*75.;
        Pen{M,{52.54,Y,Z}}.Line(.053+G.Next()*.19,I%4 ? Duct:Steel,{{0.,0.},{.28,-1.},{1.02,-2.3}});
    }
    for (double Y:{-138.,91.})
    {
        Disk(M,{53.,Y,136.},3.22,.33,Dusk,6);
        Disk(M,{52.63,Y,136.},2.72,.39,Alloy,6);
        for (double S:{-1.,1.}) Disk(M,{52.2,Y+S*1.01,136.},.37,.13,Wire,3);
    }
}
inline void LightBox(Mesh& M)
{
    for (double S:{-1.,1.})
        Tube(M,Trim,.36,10,0.,{{-46.,33.+S*51.,267.},{-46.,33.+S*51.,304.}});
    Shell(M,{-46.,33.,264.},Axis::Top,124.,19.,4.,2.16,Alloy,4,.58);
    Shell(M,{-46.,33.,264.},Axis::Bottom,121.,17.,1.,1.43,Ivory,3,.4);
    for (double Side:{-1.,1.})
    {
        const double X=-46.+Side*4.;
        Tube(M,Side>0. ? LampWhite:LampBlue,1.85,22,0.,{{X,-24.,260.},{X,90.,260.}});
        for (double S:{-1.,1.})
        {
            const double Y=33.+S*57.;
            Tube(M,Trim,2.,16,0.,{{X,Y,260.},{X,Y+S*1.7,260.}});
            Plaque(M,{X,Y+S*2.1,257.9},1.12,4.4,5.2,.44,Bakelite,3,Axis::Top);
        }
    }
    Tube(M,Wire,.59,9,6.,{{-46.,33.,268.},{-46.,33.,292.},{51.,33.,292.},{51.,219.,292.}});
    for (double Y:{60.,121.,192.}) Plaque(M,{53.,Y,292.},1.38,5.4,2.7,.47,Alloy);
}

inline void TyrePress(Mesh& M)
{
    const auto K=M.Vertices.size();
    // Стационарный шиномонтажный станок. Поворотный стол с самоцентрирующимся
    // зажимом, стойка монтажной головки и ряд педалей пневмораспределителя.
    Shell(M,{0.,0.,0.},Axis::Top,83.,89.,7.,3.,Dusk,4,.92);
    Shell(M,{0.,0.,7.},Axis::Top,74.,77.,62.,4.,Enamel,4,1.25);
    Shell(M,{-38.42,0.,38.},Axis::Face,56.,41.,1.57,2.34,Alloy,4);
    for (int J=-4;J<=4;++J)
    {
        Plaque(M,{-40.,0.,39.+J*3.36},46.,1.49,1.96,.71,Dusk,3);
        Stroke(M,{-42.,0.,39.54+J*3.36},.21,45.,.17,Steel);
    }
    for (double Side:{-1.,1.}) for (double H:{21.,56.}) Disk(M,{-40.,Side*25.6,H},.72,.41,Nickel,4);
    for (int I=-1;I<=1;++I)
    {
        const double Y=15.*I;
        Tube(M,Trim,1.56,12,0.,{{-37.,Y,12.},{-57.,Y,7.}});
        Shell(M,{-55.,Y,7.},Axis::Top,10.,13.,2.24,.68,Rubber);
        for (int J=-3;J<=3;++J) Stroke(M,{-55.+J*1.57,Y,9.36},.53,9.,.41,Wire);
    }
    M.Part({0.,0.,69.},Axis::Top,0.,0.,15,{{0.,19.,-18.,Dusk},{4.,15.,37.,Steel},
        {7.,15.,0.,Steel},{9.,27.,-41.,Trim},{12.,28.,21.,Alloy},{12.55,27.38,55.,Steel},
        {12.57,13.,89.,Nickel},{12.9,12.47,78.,Alloy},{13.,6.,88.,Trim},{14.1,5.,49.,Wire}});
    for (int I=0;I<4;++I)
    {
        const auto Begin=M.Vertices.size();
        Stroke(M,{18.,0.,82.},19.,6.1,.93,Dusk);
        Shell(M,{18.,0.,82.49},Axis::Top,5.,18.2,.86,.53,Nickel);
        Shell(M,{23.,0.,83.29},Axis::Top,10.,8.8,4.,1.1,Spring);
        Shell(M,{25.4,0.,87.23},Axis::Top,8.3,3.47,4.,.84,Steel);
        Stroke(M,{23.2,0.,89.86},1.54,8.72,1.1,Nickel);
        for (double S:{-1.,1.})
            M.Part({15.,S*8.3,81.54},Axis::Top,0.,0.,3,{{0.,1.31,-57.,Steel},{.71,1.27,42.,Spring}});
        Yaw(M,Begin,{},17.+I*90.);
    }
    Shell(M,{33.,0.,69.},Axis::Top,12.,10.,111.,1.4,Enamel);
    for (double H:{98.,154.}) Shell(M,{33.,0.,H},Axis::Top,14.,12.,5.,1.4,Steel);
    Shell(M,{39.,0.,174.},Axis::Face,10.,10.,61.,1.3,Enamel);
    M.Part({-16.,0.,124.},Axis::Top,0.,0.,8,{{0.,1.93,-37.,Steel},{46.,1.96,0.,Nickel},
        {48.,3.16,-43.,Spring},{55.,3.16,0.,Wire},{58.,2.31,23.,Trim},{74.,2.31,0.,Steel}});
    Shell(M,{-16.,0.,119.},Axis::Top,16.,6.8,5.,2.,Steel);
    Tube(M,Nickel,1.48,12,6.,{{-16.,-6.,121.},{-16.,-11.,117.},{-9.,-14.,116.}});
    Tube(M,Wire,1.14,13,10.,{{31.,0.,84.},{21.,-14.,102.},{30.,-12.,149.},{22.,-14.,182.},
        {0.,-12.,183.},{-17.,-4.,174.}});
    Yaw(M,K,{0.,284.,0.},-29.);
}

inline void Cabinet(Mesh& M)
{
    Shell(M,{53.,171.,160.},Axis::Face,108.,84.,21.,3.1,Dusk,4,.68);
    for (double S:{-1.,1.})
    {
        const double Y=171.+26.37*S;
        Shell(M,{31.97,Y,160.},Axis::Face,52.31,82.,2.27,1.9,Alloy,3,.47);
        Plaque(M,{29.61,Y,176.},43.,37.,.94,1.26,Duct);
        for (int J=0;J<5;++J)
            Plaque(M,{28.68,Y,165.+J*5.5},35.,1.3,1.13,.61,Wire,2);
        for (double H:{135.,188.})
            Tube(M,Nickel,.91,11,0.,{{30.4,Y+25.83*S,H},{30.4,Y+25.83*S,H+6.2}});
        const double P=171.+S*5.7;
        Tube(M,Steel,.89,11,3.,{{29.8,P,137.},{24.,P,137.},{24.,P,150.},{29.8,P,150.}});
    }
    Plaque(M,{29.6,200.,136.},32.,15.,.36,.65,Wire);
    Print(M,{29.14,200.,136.},U"14 02",5.,Ivory,false);
}

inline void Structure(Mesh& M)
{
    Stroke(M,{-237.,0.,307.},580.,900.,8.,Mortar);
    Stroke(M,{-531.,0.,151.5},8.,900.,303.,Alloy);
    for (double S:{-1.,1.})
    {
        Stroke(M,{-237.,S*454.,151.5},580.,8.,303.,Dusk);
        for (int J=0;J<24;++J)
            Stroke(M,{-515.+J*24.,S*447.,151.5},5.8,6.,303.,J%2 ? Trim:Alloy);
        Stroke(M,{-235.,S*443.,90.},578.,4.,9.,Wire);
        for (int J=0;J<16;++J)
            Stroke(M,{-525.,S*224.,9.4+J*18.8},4.4,444.,18.15,J%4==0 ? Duct:Alloy);
        Stroke(M,{-522.,S*4.51,151.},4.6,8.,302.,Wire);
    }
    for (int J=0;J<6;++J)
    {
        const double Y=-400.+J*160.;
        Stroke(M,{-237.,Y,297.},580.,2.41,12.,Alloy);
        Stroke(M,{-237.,Y,290.},580.,13.,2.51,Spring);
    }
}
}
inline Mesh Stage()
{
    Mesh M;
    PosadkaStarlet::Room::Craft::Noise G{43107};
    Detail::Floor(M,G);
    Detail::Structure(M);
    Detail::Wall(M,G);
    Detail::Plate(M);
    Detail::Air(M);
    Detail::Supply(M);
    Detail::Wear(M,G);
    Detail::Cabinet(M);
    Detail::TyrePress(M);
    Detail::LightBox(M);
    for (auto& V:M.Vertices)
        for (auto* P:{V.Position,V.Normal}) {P[0]=-P[0];P[1]=-P[1];}
    return M;
}
}
