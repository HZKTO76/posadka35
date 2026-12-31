// №74. Левое кресло двухместного борта, инструменты, ночной затон.
// Все элементы создаются один раз. В полёте меняются трансформы и свет.
#pragma once
#include "PosadkaBackwaterProps.h"
#include "PosadkaStudioSet.h"

namespace PosadkaBackwater::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStudio::Set::Detail;
constexpr Finish Dark{0x06111d,.72f,.011f},Paint{0x35424a,.49f,.22f},Zinc{0x7a8783,.38f,.61f},
    Shellac{0x123d41,.52f,.11f},Linen{0x4a544b,.84f,.004f},Headrest{0x352822,.67f,.002f},
    Lake{0x0b2e46,.126f,.03f},Crest{0x8ad7ed,.17f,.03f},Red{0x931f08,.46f,.12f},
    Ochre{0xd89423,.61f,.031f},Porch{0xefc570,.29f,.056f},Haze{0x395574,.96f,.019f};

inline void Frame(Mesh& M)
{
    Stroke(M,{6.,31.,-4.},175.,160.,8.,Rubber);
    Shell(M,{0.,31.,155.},Axis::Top,160.,142.,7.,8.3,Paint,5,2.2);
    Shell(M,{0.,31.,153.},Axis::Top,151.,139.,3.,6.2,Linen,5,1.16);
    Stroke(M,{-63.,31.,74.},4.8,158.,148.,Paint);
    Shell(M,{-60.6,31.,81.},Axis::Back,141.,123.,3.1,16.,Linen,5,.89);
    for (double S:{-1.,1.})
    {
        const double Y=31.+S*78.;
        const auto A=M.Vertices.size();
        Shell(M,{0.,0.,37.},Axis::Face,150.,85.,3.,7.68,Paint,5,.94);
        Shell(M,{-3.,0.,37.},Axis::Face,118.,71.,2.06,6.,Linen,5,.89);
        Shell(M,{-5.,0.,66.},Axis::Face,69.,12.,3.89,3.8,Headrest,5,1.47);
        Tube(M,Steel,.81,9,4.,{{-5.,-7.,57.},{-10.,-7.,57.},{-10.,8.,57.},{-5.,8.,57.}});
        for (double Z:{8.,74.}) for (int I=-6;I<=6;++I)
            Disk(M,{-3.29,I*10.,Z},.59,.26,Zinc,3);
        Yaw(M,A,{8.,Y,0.},90.*S);
        Tube(M,Panel,3.94,12,8.,{{-57.,Y,0.},{-57.,Y,152.},{57.,Y,152.},{92.,Y,80.},{92.,Y,0.}});
        Tube(M,Rubber,1.8,9,6.,{{-29.,Y,77.},{-29.,Y,149.},{56.,Y,149.},{87.,Y,78.},{-30.,Y,78.}});
        Tube(M,Zinc,1.31,9,0.,{{-26.,Y,80.},{-26.,Y,149.}});
        Tube(M,Trim,1.73,9,5.,{{-6.,Y,153.},{-3.,Y-S*31.,153.},{-26.,Y-S*34.,153.}});
        Tube(M,Steel,1.76,10,6.,{{29.,Y,74.},{29.,Y,143.},{25.,Y,149.}});
        Tube(M,Paint,3.74,11,2.,{{-57.,Y,0.},{-57.,Y,152.}});
    }
    Tube(M,Trim,2.18,10,0.,{{89.,31.,98.},{60.,31.,154.}});
    Tube(M,Rubber,1.21,9,0.,{{89.,32.7,98.},{60.,32.7,154.}});
    Tube(M,Rubber,2.22,12,0.,{{60.,-47.,151.},{60.,109.,151.}});
    Tube(M,Bakelite,2.37,12,0.,{{89.,-47.,99.},{89.,109.,99.}});
    for (double Y:{0.,62.})
    {
        Shell(M,{46.,Y,148.},Axis::Top,31.,14.,4.,1.68,Rubber,4,.57);
        Plaque(M,{46.,Y,148.},26.,9.,.78,1.88,Trim,4,Axis::Bottom);
        Plaque(M,{46.,Y,147.2},21.,7.,.74,1.69,Frost,4,Axis::Bottom);
        // Поводок дворника с прижимным ребром под лобовым стеклом.
        Tube(M,Trim,.48,8,2.14,{{91.,Y-22.,99.},{87.,Y-24.,106.},{86.,Y,106.}});
        Tube(M,Rubber,.76,9,0.,{{85.,Y-17.,105.},{85.,Y+21.,105.}});
    }
}

inline void PilotSeat(Mesh& M)
{
    for (double S:{-1.,1.})
    {
        const double Y=S*20.;
        Stroke(M,{8.,Y,2.3},68.,4.5,4.6,Zinc);
        Tube(M,Steel,1.95,9,4.,{{-7.,Y,4.},{-7.,Y,34.},{25.,Y,34.},{25.,Y,4.}});
        Tube(M,Trim,1.76,9,8.,{{-15.,Y,28.},{-22.,Y,126.}});
        Tube(M,Paper,.19,6,7.,{{-17.,Y,49.},{-17.,Y,97.},{-16.,Y*.75,106.}});
    }
    Shell(M,{6.,0.,32.},Axis::Top,53.,48.,4.,4.19,Paint,5,1.18);
    Shell(M,{6.,0.,36.},Axis::Top,52.,47.,8.,4.78,Headrest,6,3.19);
    Shell(M,{-22.,0.,75.},Axis::Back,49.,69.,8.,6.96,Headrest,6,3.04);
    for (int J=-3;J<=3;++J)
        Shell(M,{-15.7,J*5.81,83.},Axis::Back,5.79,48.,2.4,2.48,Leather,5,1.09);
    Shell(M,{-23.,0.,117.},Axis::Back,33.,29.,9.,6.,Headrest,6,3.5);
    Shell(M,{-14.2,0.,117.},Axis::Back,31.,26.,1.98,5.9,Leather,6,.91);
    Tube(M,Paper,.17,6,3.,{{-14.,-14.,105.},{-14.,-14.,129.},{-14.,14.,129.},{-14.,14.,105.}});
}

inline void Gauge(Mesh& M,double Y,double Z,int N)
{
    const Point P{64.,Y,Z};
    const auto Pt=[&](double D,double A,double R){return Point{64.-D,Y+R*std::sin(A),Z+R*std::cos(A)};};
    M.Part(P,Axis::Face,0.,0.,12,{{0.,8.1,-55.,Steel},{.65,8.3,0.,Trim},{.96,7.97,63.,Zinc},
        {1.74,7.98,0.,Bakelite},{1.98,7.64,53.,Ink},{2.26,7.31,37.,Glass}});
    Disk(M,{61.74,Y,Z},7.1,.18,Dark,10);
    for (int J=0;J<36;++J)
    {
        const double A=J*Pi/18.;
        Tube(M,J==26 ? Rose:J%3 ? Paper:Cream,J%3 ? .066:.11,5,0.,
            {Pt(2.52,A,J%3 ? 6.48:6.02),Pt(2.52,A,6.97)});
    }
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
        Disk(M,{64.,Y+S*6.72,Z+D*6.78},.45,.38,Steel,3);
    if (!N)
    {
        // Неподвижный силуэт самолёта поверх вращающегося диска.
        for (double S:{-1.,1.})
            Tube(M,Lemon,.17,7,.29,{{60.16,4.76*S,Z},{60.16,S*1.91,Z},{60.16,S*1.34,Z-.76},{60.16,0.,Z+.32}});
        return;
    }
    const double A=.62+N*1.36;
    Tube(M,Cream,.13,7,0.,{Pt(2.89,A,-1.5),Pt(2.89,A,5.79)});
    Tube(M,Rose,.145,7,0.,{Pt(2.89,A,4.12),Pt(2.89,A,5.84)});
    Disk(M,{61.31,Y,Z},.75,.52,Zinc,4);
    Disk(M,{60.84,Y,Z},.5,.26,Glass,4);
    Type(M,{61.4,Y,Z-2.53},N==1 ? U"КМ":U"М",1.32,Paper,false);
}
inline void Dashboard(Mesh& M)
{
    Shell(M,{92.,31.,79.},Axis::Face,155.,42.,27.,6.31,Shellac,6,1.39);
    Shell(M,{65.,31.,81.},Axis::Face,148.,39.,1.1,4.,Paint,5,.39);
    Shell(M,{76.,31.,100.},Axis::Top,158.,33.,3.24,4.66,Panel,6,1.17);
    Tube(M,Rubber,1.41,12,0.,{{59.,-43.,101.},{59.,105.,101.}});
    for (int I=-1;I<=1;++I) Gauge(M,I*18.8,92.,I==0 ? 0:I<0 ? 1:2);
    // Колонка штурвала и гофрированный пыльник.
    Disk(M,{64.,0.,82.},3.52,18.,Steel,6);
    for (int I=0;I<6;++I) Disk(M,{63.-1.51*I,0.,82.},4.11-.14*I,1.28,Rubber,6);
    for (double S:{-1.,1.})
    {
        Tube(M,Steel,1.52,10,6.,{{74.,15.*S,5.},{74.,15.*S,14.},{64.,15.*S,21.}});
        Shell(M,{64.,15.*S,18.},Axis::Face,16.,12.,1.69,1.92,Rubber,5,.47);
        for (int J=-3;J<=3;++J) Tube(M,Panel,.39,6,0.,{{62.,9.*S,18.+J*1.3},{62.,21.*S,18.+J*1.3}});
        for (int J=0;J<4;++J)
        {
            const double Y=S*(9.+J*5.17);
            Disk(M,{64.,Y,74.},1.54,1.3,Trim,4);
            Tube(M,Steel,.42,7,0.,{{62.8,Y,74.},{59.,Y,75.}});
            Tube(M,J==3 ? Record:Cream,.75,8,0.,{{59.4,Y,74.},{58.47,Y,75.6}});
        }
    }
    Type(M,{63.81,-18.,66.},U"СОСНЫ  35",2.12,Cream,false);
    Shell(M,{64.,37.,88.},Axis::Face,18.,21.,2.1,1.42,Ebony,5,.63);
    Plaque(M,{61.91,37.,94.7},15.,5.1,.46,.71,Glass);
    Type(M,{61.4,37.,94.7},U"127.5",2.27,Ice,false);
    Type(M,{61.83,38.,90.},U"СВЯЗЬ",1.32,Cream,false);
    Disk(M,{61.87,32.,90.},1.31,.67,Trim,6);
    for (double Y:{33.,41.})
    {
        Disk(M,{61.94,Y,83.8},2.82,1.09,Zinc,6);
        Disk(M,{60.97,Y,83.8},2.35,2.17,Bakelite,7);
        Stroke(M,{58.74,Y,85.04},.19,.34,1.7,Cream);
    }
    for (int J=0;J<18;++J) Stroke(M,{63.81,51.+2.61*J,91.},.34,1.42,10.64,Glass);
    Tube(M,Wire,.46,9,4.,{{63.,43.,78.},{55.,43.,77.},{59.,43.,49.},{79.,49.,18.}});
}
inline void Yoke(Mesh& M)
{
    Disk(M,{3.,0.,0.},4.52,6.11,Bakelite,9);
    Disk(M,{-3.,0.,0.},3.96,.57,Zinc,7);
    Disk(M,{-3.54,0.,0.},3.54,.67,Glass,7);
    Type(M,{-4.26,0.,0.},U"35",2.17,Paper,false);
    for (double S:{-1.,1.})
    {
        Tube(M,Paint,1.76,10,0.,{{0.,0.,0.},{0.,16.*S,-6.}});
        Tube(M,Bakelite,2.16,12,0.,{{0.,16.*S,-5.1},{0.,16.*S,5.16}});
        for (int J=0;J<5;++J)
            Tube(M,Rubber,2.28,10,0.,{{0.,16.*S,-3.+J*1.52},{0.,16.*S,-2.41+J*1.52}});
        Shell(M,{0.,15.*S,4.1},Axis::Top,8.81,6.2,2.43,2.81,Rubber,6,.99);
        Shell(M,{0.,14.*S,6.5},Axis::Top,4.31,3.11,1.,1.21,S<0. ? Trim:Record,5,.27);
    }
}
inline void Belts(Mesh& M)
{
    // Две мягкие лямки с прошитыми краями. Начало координат у пряжки.
    for (double S:{-1.,1.})
    {
        const auto At=[&](double U,double V)
        {
            const double D=std::max(0.,(V-.76)/.24);
            // Уводим ткань на 5 мм к груди между защёлкой и плечом.
            const double Inset=.50*std::clamp(V/.10,0.,1.)*std::clamp((.79-V)/.20,0.,1.);
            return Point{.35+2.52*std::sin(4.*V)-32.*D*D-Inset,
                S*(3.+12.*V)+(U-.5)*4.78,2.+32.*V+4.89*std::sin(V*2.3)-7.*D*D};
        };
        Drapery(M,13,32,[&](double U,double V){return At(1.-U,V);},[&](double U,double V)
        {
            return Shade(U<.13 || U>.87 ? Linen:Weave,.91+.09*std::sin(V*54.7+U*3.));
        });
        for (double U:{.03,.97})
            for (int J=0;J<20;++J)
                Tube(M,Linen,.12,5,0.,{At(U,.05*J),At(U,.05*(J+1))});
        const auto G=At(.5,.34);
        Shell(M,G,Axis::Back,6.32,4.61,.62,.58,Zinc,4,.22);
        Shell(M,Plus(G,{.49,0.,0.}),Axis::Back,5.11,2.94,.38,.49,Weave,4,.15);
        Tube(M,Steel,.44,7,0.,{{G.X+.91,G.Y-3.,G.Z},{G.X+.91,G.Y+3.,G.Z}});
        Tube(M,Weave,2.56,10,5.,{{0.,S*3.,.32},{2.,S*18.,-3.},{-2.,S*21.,-16.}});
    }
    Shell(M,{-1.,0.,-1.8},Axis::Back,14.,8.1,7.7,1.47,Panel,6,1.1);
    Shell(M,{6.61,0.,-1.8},Axis::Back,13.5,7.4,.69,1.41,Zinc,5,.27);
    Shell(M,{7.29,0.,-1.8},Axis::Back,12.94,6.89,.53,1.34,Bakelite,5,.17);
    Shell(M,{5.,0.,1.32},Axis::Top,13.,8.6,1.19,1.,Trim,5,.4);
    const auto Begin=M.Vertices.size();
    Type(M,{0.,0.,0.},U"ЗАМОК",1.48,Cream,false);
    Yaw(M,Begin,{7.86,0.,-2.38},180.);
}
inline void Meter(Mesh& M)
{
    Disk(M,{.36,0.,0.},5.76,.28,Cobalt,11);
    for (int I=0;I<24;++I)
    {
        const double A=I*Pi/24.;
        const double B=(I+1)*Pi/24.;
        const auto K=Mesh::Index(M.Vertices.size());
        for (double U:{A,B}) M.Add({0.,5.74*std::cos(U),-5.74*std::sin(U)},{-1.,0.,0.},Oxide);
        M.Add({0.,0.,0.},{-1.,0.,0.},Oxide);
        M.Indices.insert(M.Indices.end(),{K,K+2,K+1});
    }
    for (int J=-3;J<=3;++J)
        Stroke(M,{-.07,0.,J*1.41},.11,J==0 ? 11.51:J%2 ? 2.:4.,.14,WarmWhite);
}

inline void Water(Mesh& M)
{
    // Поле повторяется через 18 м. Граничные строки имеют одинаковую
    // высоту и производную. Гребни и мелкая рябь отражают огни берега.
    Drapery(M,94,180,[](double U,double V)
    {
        const double A=12.*Pi*V,B=2.*Pi*U;
        return Point{10800.*(V-.5),6300.*(U-.5),
            3.26*std::sin(3.*A+.69*std::sin(B*5.))+2.3*std::sin(A+B*14.)+1.1*std::cos(5.*A-B*17.)};
    },[](double U,double V)
    {
        const double A=12.*Pi*V,B=2.*Pi*U;
        const double Light=.94+.19*std::sin(3.*A+B*5.)+.12*std::sin(13.*B-A)+.22*std::cos(6.*A+B*14.);
        return Shade(Lake,Light+.31*std::cos(A+B*15.));
    });
    Stroke(M,{0.,0.,-26.},39900.,14600.,9.,Lake);
}
inline void SkyWall(Mesh& M)
{
    // Бесшовное кольцо с туманом у горизонта.
    Drapery(M,96,12,[](double U,double V)
    {
        const double A=U*Pi*2.;
        return Point{6710.*std::cos(A),6710.*std::sin(A),-2790.+10500.*V};
    },[](double U,double V)
    {
        const double H=V-.391;
        return Shade(Haze,.28+.92*std::exp(-74.*H*H)+.09*std::cos(Pi*U*14.));
    });
    Stroke(M,{0.,0.,7472.},14100.,14100.,32.,Dark);
}
inline void Shore(Mesh& M,bool Mechanic)
{
    Noise R{7473};
    // За рабочими корпусами у воды видны фермы, трубы и водонапорная башня.
    for (int I=-8;I<=8;++I)
    {
        const double X=4290.+716.*R.Next(),Y=478.*I,H=614.+826.*R.Next();
        Stroke(M,{X,Y,H*.5},411.,491.,H,Shade(Paint,.38+.21*R.Next()));
        Stroke(M,{X,Y,H+6.},431.,511.,26.,Panel);
        if (I%3) Tube(M,Trim,5.,6,0.,{{X,Y,H},{X,Y,H+139.}});
    }
    for (double Y:{-1354.,-1135.})
    {
        const double X=4310.,H=Y< -1200. ? 2381.:2087.;
        Tube(M,Panel,51.,9,0.,{{X,Y,600.},{X,Y,H}});
        for (int J=0;J<5;++J) Tube(M,J%2 ? Cream:Red,52.,9,0.,
            {{X,Y,H-96.*J},{X,Y,H-96.*(J+1)}});
        Stroke(M,{X,Y,H+11.},33.,33.,29.,Rose);
    }
    for (double S:{-1.,1.})
    {
        Tube(M,Trim,11.,8,0.,{{3897.,2111.+S*178.,76.},{3897.,2111.+S*126.,1446.}});
        for (int I=0;I<4;++I)
            Tube(M,Steel,6.,6,0.,{{3897.,2111.+S*133.,821.+143.*I},{3897.,2111.-S*133.,964.+143.*I}});
    }
    M.Part({3897.,2111.,1446.},Axis::Top,0.,0.,8,{{0.,123.,-35.,Panel},
        {61.,206.,-22.,Zinc},{298.,206.,0.,Paint},{321.,222.,53.,Trim},{399.,11.,53.,Zinc}});

    for (int I=-5;I<=5;++I)
    {
        const double X=3210.+506.*R.Next(),Y=662.*I,H=706.+514.*R.Next();
        Stroke(M,{X,Y,H*.5},390.,631.,H,Shade(I%2 ? Headrest:Paint,.77+.57*R.Next()));
        Stroke(M,{X,Y,H},423.,662.,32.,Panel);
        if (I%2)
        {
            Tube(M,Zinc,13.,7,0.,{{X-207.,Y-288.,34.},{X-207.,Y-288.,H}});
            Stroke(M,{X-41.,Y-113.,H+48.},74.,174.,86.,Zinc);
            Stroke(M,{X-41.,Y-113.,H+101.},97.,187.,22.,Panel);
        }
        for (int J=0;J<3;++J)
        {
            const double Z=H-159.-229.*J;
            Stroke(M,{X-203.,Y,Z-78.},27.,636.,13.,Zinc);
            for (int L=-2;L<=2;++L)
            {
                const double Q=Y+106.*L;
                Stroke(M,{X-199.,Q,Z},12.,84.,128.,Dark);
                Stroke(M,{X-207.,Q,Z},6.,72.,112.,R.Next()<.46 ? R.Next()<.39 ? Ice:Porch:Glass);
                Stroke(M,{X-212.,Q,Z},6.,8.,116.,Paint);
            }
        }
    }
    for (double S:{-1.,1.})
    {
        Stroke(M,{0.,S*2010.,49.},10400.,834.,127.,Paint);
        for (int J=-9;J<=9;++J)
        {
            const double X=J*472.,Y=S*1790.,H=248.+239.*R.Next();
            Stroke(M,{X,Y,85.+H*.5},446.,318.,H,Shade(J%3 ? Panel:Shellac,.82+.51*R.Next()));
            Stroke(M,{X,Y,89.+H},468.,342.,19.,Zinc);
            if (J%2)
            {
                Tube(M,Trim,5.,7,24.,{{X,S*1581.,67.},{X,S*1581.,504.},{X,S*1492.,504.}});
                Stroke(M,{X,S*1492.,496.},45.,54.,21.,J%3 ? Lemon:Ice);
            }
            for (int K=-3;K<=3;++K)
                Stroke(M,{X+56.*K,Y-S*163.,H+5.},39.,4.,63.,R.Next()<.46 ? Porch:Dark);
            Stroke(M,{X,Y-S*168.,H-41.},423.,36.,11.,Trim);
        }
    }
    Stroke(M,{2751.,-1151.,123.},457.,861.,308.,Panel);
    for (int J=0;J<5;++J) Stroke(M,{2521.,-799.-161.*J,211.},17.,69.,47.,J%2 ? Cream:Red);
    if (Mechanic)
    {
        // Служебный универсал на бетонном оголовке. Шины стоят на Z=277.
        Shell(M,{2720.,-967.,312.},Axis::Top,179.,403.,57.,13.,Red,5,8.);
        Shell(M,{2771.,-967.,367.},Axis::Top,163.,242.,48.,18.,Glass,5,13.);
        Shell(M,{2771.,-967.,411.},Axis::Top,160.,239.,9.,18.,Red,5,3.);
        Stroke(M,{2518.,-967.,323.},18.,177.,17.,Rubber);
        Stroke(M,{2518.,-967.,349.},6.,93.,23.,Dark);
        for (int J=0;J<3;++J) Stroke(M,{2514.,-967.,342.+6.*J},3.,84.,2.,Trim);
        Stroke(M,{2508.,-967.,323.},4.,53.,12.,Cream);
        for (double S:{-1.,1.})
        {
            Disk(M,{2520.,-967.+S*66.,350.},15.,5.,Trim,6);
            Stroke(M,{2657.,-967.+S*75.,389.},11.,12.,49.,Red);
            Stroke(M,{2764.,-967.+S*80.,389.},13.,8.,49.,Panel);
            Stroke(M,{2672.,-967.+S*95.,372.},19.,24.,13.,Rubber);
            Tube(M,Panel,3.,8,4.,{{2677.,-967.+S*57.,416.},{2681.,-967.+S*57.,426.},
                 {2868.,-967.+S*57.,426.},{2872.,-967.+S*57.,416.}});
            for (double X:{2598.,2848.})
            {
                const auto K=M.Vertices.size();
                const Point Hub{X,-967.+S*76.,308.};
                Disk(M,Plus(Hub,{10.,0.,0.}),31.,22.,Rubber,7);
                Disk(M,Plus(Hub,{-11.,0.,0.}),18.,2.,Trim,6);
                Disk(M,Plus(Hub,{-13.,0.,0.}),7.,2.,Panel,5);
                Yaw(M,K,Hub,-90.*S);
            }
        }
    }
    else
    {
        Stroke(M,{2479.,1104.,14.},391.,694.,58.,Headrest);
        for (int I=0;I<99;++I)
        {
            Point P{2320.+311.*R.Next(),797.+612.*R.Next(),41.};
            Tube(M,Linen,5.,5,0.,{P,Plus(P,{18.,25.*R.Next()-19.,121.+126.*R.Next()})});
        }
    }
}
inline void Landing(Mesh& M,int I)
{
    Noise R{743};
    // Неподвижные сваи стоят за законцовкой. Две консоли опираются
    // на поперечные балки. Продольные швы не сходятся в одну линию.
    for (int J=0;J<16;++J)
    {
        const double X=58.+J*19.,Y=Edge-6.-21.*R.Next();
        const auto Wood=Shade(Elm,.63+.68*R.Next());
        if (I==Pier)
        {
            Stroke(M,{X,(Y-1120.)*.5,Top},18.6,1120.+Y,8.,Wood);
            continue;
        }
        if ((I==NearDeck)!=(J<8)) continue;
        const double Start=Y-Edge+1.,End=-150.-Edge;
        Stroke(M,{X,(Start+End)*.5,0.},18.6,End-Start,8.,Wood);
        for (double At:{-173.,-386.,-584.})
            Tube(M,Steel,1.03,7,0.,{{X,At-Edge,3.9},{X,At-Edge,4.63}});
        for (double S:{-1.,1.})
            Stroke(M,{X+S*7.9,Start+11.,2.},1.3,20.,1.1,Shade(Wood,1.35));
    }
    if (I!=Pier)
    {
        const double X=I==NearDeck ? 124.5:276.5;
        for (double Y:{-173.,-386.,-584.})
            Stroke(M,{X,Y-Edge,-11.},151.,17.,14.,Grain);
        return;
    }
    for (int J=0;J<3;++J) for (double X:{64.,334.})
    {
        const double Y=-681.-195.*J;
        Tube(M,Grain,9.16,10,0.,{{X,Y,-31.},{X,Y,162.}});
        Tube(M,Trim,9.44,12,0.,{{X,Y,127.},{X,Y,139.}});
        Tube(M,Ochre,9.55,12,0.,{{X,Y,161.},{X,Y,164.}});
    }
    Tube(M,Steel,4.16,10,14.,{{96.,-655.,7.},{96.,-655.,181.},{143.,-655.,181.},{143.,-655.,6.}});
    for (int J=0;J<5;++J) Tube(M,Zinc,2.12,9,0.,{{96.,-655.,25.+26.*J},{143.,-655.,25.+26.*J}});
}
inline void FoilWing(Mesh& M)
{
    // Закруглённый носок, гнутый лист, линия закрылка и полоса у законцовки.
    const auto Profile=[](double U,double V)
    {
        const double A=2.*Pi*U;
        const double Chord=64.-18.*V;
        return Point{Chord*std::cos(A)-11.*V,-511.*V,
            6.8*std::sin(A)*(1.+.35*std::cos(A))+.9*std::cos(A)+V*9.};
    };
    Drapery(M,60,63,[&](double U,double V){return Profile(1.-U,V);},[](double U,double V)
    {
        if (V>.903 || (V>.79 && V<.843)) return Red;
        return Shade(Zinc,.95+.046*std::sin(26.*U+11.*V));
    });
    for (int J=0;J<8;++J)
    {
        const double V=.06+.113*J;
        Tube(M,Trim,.24,6,0.,{Profile(.043,V),Profile(.19,V)});
        for (int I=1;I<14;++I)
        {
            auto P=Profile(I*.03,V);
            Tube(M,Trim,.42,5,0.,{{P.X,P.Y,P.Z-.26},{P.X,P.Y,P.Z+.19}});
        }
    }
    Tube(M,Panel,.58,7,0.,{Profile(.341,.09),Profile(.341,.97)});
    Tube(M,Rose,2.75,10,0.,{{-13.,-511.,9.},{11.,-511.,9.}});
}
inline void SplashCloud(Mesh& M)
{
    Noise R{498};
    for (int J=0;J<174;++J)
    {
        const double D=.44+1.52*R.Next();
        const Point P{141.*R.Next()-73.,181.*R.Next()-119.,93.*R.Next()-51.};
        M.Part(P,Axis::Top,0.,0.,4,{{-2.28*D,.22*D,-69.,Crest},{-.84*D,D,-13.,Crest},
            {.64*D,.87*D,14.,Crest},{D*1.67,.14*D,49.,Frost}});
    }
}
inline void Rain(Mesh& M)
{
    Noise R{921};
    for (int J=0;J<146;++J)
    {
        const double Y=149.*R.Next()-44.,Z=105.+44.*R.Next();
        const double R0=.061+R.Next()*.29;
        const Point P{89.-(Z-98.)*.52,Y,Z};
        Tube(M,J%3 ? Haze:Crest,R0,6,0.,{P,Plus(P,{1.24*R0,.26*R0,-2.37*R0})});
    }
}
}

inline Mesh Piece(const Take& V,int I)
{
    using namespace Detail;
    Mesh M;
    switch (I)
    {
    case Cabin:Frame(M);break;
    case Seat:PilotSeat(M);break;
    case PanelBox:Dashboard(M);break;
    case Wheel:Yoke(M);break;
    case Harness:Belts(M);break;
    case Clasp:
        Shell(M,{},Axis::Top,4.36,6.61,1.2,.51,Record,5,.22);
        for (int J=-2;J<=2;++J) Stroke(M,{J*.79,0.,1.2},.23,3.91,.07,Red);
        break;
    case Warning:Shell(M,{},Axis::Top,2.41,1.98,.67,.61,Lemon,5,.21);break;
    case Attitude:Meter(M);break;
    case River:Water(M);break;
    case Banks:Shore(M,V.Mechanic);break;
    case Pier:case NearDeck:case FarDeck:Landing(M,I);break;
    case Wing:FoilWing(M);break;
    case RadioLamp:Disk(M,{},.98,.59,Ice,6);break;
    case Plume:SplashCloud(M);break;
    case Streaks:Rain(M);break;
    case Sky:SkyWall(M);break;
    case Headlights:
        for (double Y:{-1036.,-898.}) Disk(M,{2514.,Y,350.},13.,4.,WarmWhite,6);
        break;
    default:break;
    }
    if (Turn({},I)==90.) Yaw(M,0,{},-90.);
    return M;
}
}
