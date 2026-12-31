// №64 «Человек за кадром». Из аппаратной по +X виден зал. Плёнка в
// запасных коробках, запись идёт с жёсткого диска №23. Размеры в см UE.
#pragma once
#include "PosadkaCinemaProps.h"
#include "PosadkaStudioSet.h"
#include "PosadkaSuiteSet.h"
#include "PosadkaBronze.h"
#include "PosadkaMarketSet.h"

namespace PosadkaCinema::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaStory::FirstDeck::Detail::Disk;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;
namespace Club=PosadkaDuet::Set::Detail;
namespace Audio=PosadkaStudio::Set::Detail;
constexpr Finish Velvet{0x390908,.95f,.002f},Pale{0xf1dcb2,.73f,.006f},Cyan{0x80edeb,.24f,.012f},
    Slate{0x2c3435,.44f,.33f},Black{0x060808,.72f,.006f},Gold{0xed9f2f,.25f,.75f},
    Lake{0x133536,.63f,.06f},Deep{0x061e24,.47f,.16f},Cherry{0xab1d0d,.44f,.016f},
    AmberLite{0xffbc54,.18f,.017f},Bone{0xead8ac,.32f,.04f},Canvas{0x8c7a63,.93f,.004f};

// Бобина 600 м. Раздельные штампованные щёки с ребром по периметру,
// ступица с прорезью, пять фигурных спиц. Передние и задние щёки
// повернуты одинаково, через пустые сектора виден фон.
inline void Reel(Mesh& M,double X,double Z)
{
    const auto Start=M.Vertices.size();
    for (double S:{-1.,1.})
    {
        const auto Rim=[&](double U,double V)
        {
            const double A=U*2.*Pi,R=17.38+.99*V;
            return Point{1.94*S,R*std::cos(A),S*R*std::sin(A)};
        };
        Drapery(M,100,3,Rim,[](double,double V){return V==0. ? Steel:Nickel;});
        for (double R:{17.38,18.37})
            Drapery(M,100,2,[=](double U,double V)
            {
                const double A=2.*Pi*(R<18. ? U:1.-U);
                return Point{(1.73+.21*V)*S,R*std::cos(A),S*R*std::sin(A)};
            },[](double,double){return Steel;});
        for (int I=0;I<5;++I)
        {
            const auto From=M.Vertices.size();
            Shell(M,{S*1.85,10.67,0.},Axis::Face,14.71,3.37,.16,1.21,Steel,5);
            Tube(M,Nickel,.13,6,0.,{{1.88*S,5.21,0.},{1.88*S,16.79,0.}});
            const double A=2.*Pi*I/5.;
            for (auto J=From;J<M.Vertices.size();++J)
                for (float* V:{M.Vertices[J].Position,M.Vertices[J].Normal})
                {
                    const double Y=V[1],H=V[2];
                    V[1]=float(Y*std::cos(A)-H*std::sin(A));
                    V[2]=float(Y*std::sin(A)+H*std::cos(A));
                }
        }
    }
    M.Part({},Axis::Back,0.,0.,10,
        {{-4.7,1.,-84.,Steel},{-2.,1.65,-12.,Nickel},{-1.96,4.62,-67.,Steel},
         {-1.73,4.71,-8.,Steel},{1.73,4.71,0.,Slate},{1.96,4.62,29.,Nickel},
         {2.09,3.78,83.,Steel},{2.14,2.31,81.,Black},{2.17,1.85,71.,Brass},
         {3.41,1.82,4.,Brass},{3.63,1.47,47.,Gilt}});
    Stroke(M,{3.63,0.,0.},.1,1.41,.31,Black);
    Yaw(M,Start,{X,2.,Z},-90.);
    Tube(M,Slate,2.11,10,6.,{{X,9.,Z},{X,9.,Z-15.},{-137.,9.,160.}});
}

// Потёртая молотковая краска на чугунной станине. Под старым фонарём
// установлена цифровая головка с отдельным пылевым фильтром.
inline void Projector(Mesh& M)
{
    Shell(M,{-133.,0.,0.},Axis::Top,54.,71.,7.,4.,Slate,5,1.42);
    M.Part({-133.,0.,6.91},Axis::Top,0.,0.,14,
        {{0.,21.,-76.,Slate},{4.,19.,26.,Lake},{7.,14.3,41.,Deep},{76.,12.6,2.,Lake},
         {78.,14.2,-27.,Slate},{82.,14.2,0.,Steel},{83.,12.,61.,Slate},{103.,12.,0.,Lake}});
    Shell(M,{-128.,0.,109.},Axis::Top,52.,106.,6.,4.,Slate,6,1.16);
    Shell(M,{-129.,0.,115.},Axis::Top,49.,93.,24.,4.1,Deep,7,1.38);
    Shell(M,{-137.,0.,139.},Axis::Top,35.,74.,41.,4.76,Lake,7,1.82);
    Shell(M,{-99.,0.,157.},Axis::Back,31.,34.,11.,4.1,Slate,5,1.);
    for (double S:{-1.,1.})
    {
        for (int I=0;I<9;++I)
            Stroke(M,{-83.,S*13.,118.8+I*1.92},1.71,12.,.78,Black);
        Tube(M,Nickel,1.13,9,6.,{{-118.,S*17.,170.},{-118.,S*23.,170.},{-118.,S*23.,146.},{-118.,S*17.,146.}});
        for (double Z:{144.,170.}) for (double Y:{-12.,12.})
            M.Part({-88.,Y,Z},Axis::Back,0.,0.,4,{{0.,.63,-71.,Steel},{.51,.72,0.,Nickel},{.73,.51,52.,Steel}});
    }
    M.Part({-88.,0.,157.},Axis::Back,0.,0.,16,
        {{0.,12.,-73.,Slate},{2.,12.,0.,Steel},{4.,9.61,45.,Black},{7.,9.61,0.,Nickel},
         {8.,8.81,32.,Slate},{28.,8.81,0.,Black},{29.,9.62,-36.,Trim},{30.,9.77,-5.,Trim},
         {31.,9.41,37.,Nickel},{31.2,8.16,82.,Black},{29.5,7.81,174.,Black},
         {29.2,7.36,130.,Jade},{29.86,6.51,54.,Cyan},{30.53,4.36,72.,Light},{30.74,1.17,83.,Pale}});
    for (int I=0;I<9;++I)
        M.Part({-80.+I*1.72,0.,157.},Axis::Back,0.,0.,9,
            {{0.,8.85,-66.,Trim},{.32,9.13,-24.,Steel},{.87,9.13,0.,Slate},{1.19,8.86,38.,Trim}});
    for (int I=-3;I<=3;++I)
        Stroke(M,{-82.,0.,118.+2.6*I+8.},.61,5.73,.94,I==1 ? Cyan:I==2 ? AmberLite:Black);
    Reel(M,-103.,204.);Reel(M,-158.,204.);
}

inline void Shelves(Mesh& M,double S)
{
    const auto A=M.Vertices.size();
    for (int K=0;K<=4;++K)
        Shell(M,{0.,0.,38.+K*43.},Axis::Top,129.,48.,3.9,1.22,Ash,4,.56);
    for (double Side:{-1.,1.})
        for (double X:{-21.,21.})
            Tube(M,Slate,2.2,10,0.,{{X,Side*62.,0.},{X,Side*62.,219.}});
    Noise G{S>0. ? 783u:541u};
    for (int K=0;K<4;++K)
    {
        const double H=41.9+43.*K;
        for (int I=-1;I<=1;++I)
        {
            const double Y=I*39.;
            if (I==int(S) || (!I && K%2))
            {
                for (int J=-2;J<=2;++J)
                {
                    const double L=27.+4.*G.Next();
                    const auto F=G.Next()>.5 ? Lake:Velvet;
                    Shell(M,{18.,Y+7.51*J,H+L*.5},Axis::Face,7.,L,34.,1.21,F,3,.61);
                    Plaque(M,{-16.,Y+7.51*J,H+18.},5.41,9.11,.28,.74,Canvas);
                    Disk(M,{-16.,Y+7.51*J,H+5.},1.19,.53,Brass);
                }
            }
            else
            {
                const int Count=2+int(G.Next()*4.);
                for (int J=0;J<Count;++J)
                {
                    const Point P{-2.+G.Next()*2.,Y+.62*J,H+5.62*J};
                    const auto F=Shade(J%2 ? Steel:Slate,.59+.47*G.Next());
                    M.Part(P,Axis::Top,0.,0.,9,{{0.,17.41,-72.,F},{.38,17.75,-23.,F},
                        {4.,17.75,0.,F},{4.13,18.03,-33.,Steel},{5.22,18.03,0.,F},
                        {5.53,17.73,36.,Nickel},{5.62,16.78,78.,F}});
                    Stroke(M,Plus(P,{-17.75,0.,2.17}),.18,9.21,2.59,J%3 ? Canvas:Cherry);
                }
            }
        }
    }
    Yaw(M,A,{-200.,S*114.,0.},180.);
}

inline Mesh Booth()
{
    Mesh M;
    Stroke(M,{0.,0.,-5.},470.,552.,10.,Slate);
    Stroke(M,{0.,0.,327.},470.,552.,14.,Deep);
    Stroke(M,{-228.,0.,160.},12.,552.,320.,Lake);
    for (double S:{-1.,1.})
    {
        const double Y=S*272.;
        Stroke(M,{0.,Y,160.},470.,8.,320.,Lake);
        for (int J=-3;J<=3;++J)
        {
            for (int I=0;I<3;++I)
            {
                const auto Start=M.Vertices.size();
                const auto F=(I+J)%3 ? Deep:Slate;
                Shell(M,{},Axis::Face,58.6,81.,3.,3.7,F,4,.71);
                Yaw(M,Start,{J*61.,Y-S*4.,66.+86.*I},S*90.);
            }
        }
        Shelves(M,S);
        const double X=-222.;
        for (double U:{43.,186.})
        {
            const double D=S*U;
            M.Part({X,D,178.},Axis::Back,0.,0.,9,
                {{0.,12.,-82.,Brass},{1.1,12.75,-25.,Brass},{2.73,11.46,47.,Dull},
                {3.64,10.55,49.,Lake},{7.9,9.4,19.,AmberLite},{9.4,8.65,34.,Pale},{10.53,6.2,68.,AmberLite}});
            for (int I=-2;I<=2;++I)
                Tube(M,Slate,.44,7,4.,{{X+2.,D+4.*I,169.},{X+12.,D+4.*I,168.},
                    {X+12.,D+4.*I,188.},{X+2.,D+4.*I,187.}});
            Tube(M,Trim,.97,8,0.,{{X+1.1,D,190.},{X+1.1,D,321.}});
        }
        // Окно к экрану. Снизу двуслойная прокладка и желоб от шторки.
        Stroke(M,{228.,S*207.,160.},16.,140.,320.,Lake);
        Stroke(M,{219.,S*134.,157.},4.,9.,159.,Nickel);
        Stroke(M,{217.,S*133.,157.},2.,3.,151.,Black);
    }
    for (double Z:{39.,281.})
    {
        Stroke(M,{228.,0.,Z},16.,277.,78.,Lake);
        Stroke(M,{219.,0.,Z<100. ? 78.:242.},4.,279.,8.,Nickel);
        Stroke(M,{217.,0.,Z<100. ? 81.:239.},2.,277.,3.,Black);
    }
    Tube(M,Brass,2.2,10,13.,{{-221.,-237.,13.},{-221.,-237.,265.},{-221.,226.,265.},{-221.,226.,13.}});
    // Пустые ряды идут вниз к экрану. Из кабины видно спинки и проход.
    Stroke(M,{546.,0.,-140.},620.,745.,18.,Black);
    Stroke(M,{546.,0.,413.},620.,745.,9.,Velvet);
    for (double S:{-1.,1.})
    {
        Stroke(M,{546.,S*370.,136.},620.,10.,552.,Velvet);
        for (int J=0;J<4;++J)
        {
            const double X=266.+92.*J,Z=-9.-22.*J;
            Stroke(M,{X+32.,S*184.,Z-63.},96.,368.,126.,Deep);
            Stroke(M,{X,S*187.,Z+27.},4.,259.,6.,Steel);
            for (int I=0;I<5;++I)
            {
                const double Y=(82.+53.*I)*S;
                Shell(M,{X+4.,Y,Z+61.},Axis::Face,49.,63.,11.,10.,Club::Velvet,4,1.71);
                Shell(M,{X+25.,Y,Z+36.},Axis::Top,48.,42.,9.,4.,Velvet,4,1.98);
                Stroke(M,{X,Y,Z+15.},6.,5.,30.,Trim);
                Stroke(M,{X+18.,Y+25.*S,Z+45.},38.,4.,3.,Ash);
                Tube(M,Brass,.41,7,0.,{{X-7.,Y-15.,Z+85.},{X-7.,Y+15.,Z+85.}});
            }
            Stroke(M,{X,S*56.,Z+.91},23.,5.,1.74,AmberLite);
        }
    }
    return M;
}

// Один и тот же рельеф с вывески №38. На бумаге только графит, на
// перстне цветная эмаль и латунь. Под веткой волна с чека Каспера №37.
inline void Hallmark(Mesh& M,Point P,double R,bool Flat)
{
    const auto Start=M.Vertices.size();
    PosadkaMarket::Set::Detail::Cameo Bird{M,0.};
    Bird.Bird();
    Bird.Mark(175.4,Gilt,.22,{{-3.24,-3.61},{-2.17,-3.33},{-.27,-3.7},{1.16,-3.25},{2.11,-3.58},{3.34,-3.28}});
    const double K=R/33.;
    for (auto I=Start;I<M.Vertices.size();++I)
    {
        auto& V=M.Vertices[I];
        auto* A=V.Position;
        const double X=(A[0]-178.)*K,Y=K*A[1],Z=K*(A[2]-242.4);
        A[0]=float(P.X+(Flat ? Z:X));A[1]=float(P.Y+Y);A[2]=float(P.Z+(Flat ? -.09*X:Z));
        if (Flat)
        {
            auto* N=V.Normal;
            const auto D=PosadkaStory::FirstDeck::Detail::Unit({N[2],N[1],-N[0]/.09});
            N[0]=float(D.X);N[1]=float(D.Y);N[2]=float(D.Z);
            const double Value=double(V.Color[0]+V.Color[1]+V.Color[2])*.19;
            for (int J=0;J<3;++J) V.Color[J]=std::uint8_t(Value+6.*J);
            V.UV[0]=-12.87f;V.UV[1]=-12.01f;
        }
    }
}

inline Mesh Console()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        PosadkaSuite::Set::Detail::Chair(M,50.*S);
        Tube(M,Slate,2.17,10,9.,{{49.,S*82.,0.},{49.,S*82.,68.},{102.,S*82.,68.},{102.,S*82.,0.}});
        Stroke(M,{75.,82.*S,68.},62.,8.,4.,Trim);
    }
    Shell(M,{75.,0.,70.},Axis::Top,186.,74.,3.98,3.27,Elm,6,.78);
    Shell(M,{75.,0.,73.84},Axis::Top,185.,73.89,.16,3.14,Slate,6,.052);
    // Сведение и покадровый просмотр. У пульта отдельный транспорт ленты.
    Shell(M,{63.,0.,74.},Axis::Top,96.,46.,2.41,1.78,Black,6,.43);
    Shell(M,{63.,0.,76.35},Axis::Top,94.92,45.7,.65,1.22,Audio::Foil,5,.21);
    for (double S:{-1.,1.})
    {
        Shell(M,{63.,46.81*S,74.},Axis::Top,2.23,46.,4.1,1.07,Lacquer,6,.62);
        const auto Knobs=M.Vertices.size();
        for (int I=0;I<5;++I)
        {
            Audio::DialKnob(M,74.,S*(38.-7.21*I),I*1.31+S,I%2 ? Cherry:Lake);
            for (double D:{-1.,1.}) Audio::Crosshead(M,{D>0. ? 83.:42.,S*(40.-7.21*I),101.});
        }
        Yaw(M,Knobs,{0.,0.,-24.},0.);
    }
    for (double D:{-1.,1.})
    {
        const double Y=D*31.;
        const Pen Draw{M,{54.,Y,77.027},true};
        for (double S:{-1.,1.})
            for (int J=-6;J<=6;++J)
                Draw.Line(J%3 ? .081:.17,J==6 ? Record:Black,{{S*3.,double(J)},{S*(J%3 ? 4.:5.),double(J)}});
        Plaque(M,{54.,Y,77.},1.56,16.26,.12,.74,Trim,6,Axis::Top);
        Plaque(M,{54.,Y,77.12},.91,15.7,.047,.44,Felt,6,Axis::Top);
        Shell(M,{66.11,Y,77.},Axis::Top,22.,4.56,.091,.23,Bone,3,.031);
        Type(M,{66.11,Y,77.1},D<0. ? U"МУЗЫКА":U"ЗЕРКАЛО",2.3,D<0. ? Cherry:Deep);
        const double U=Y+D*9.;
        Plaque(M,{54.,U,77.},3.21,18.,.41,.51,Bakelite,4,Axis::Top);
        for (int I=0;I<15;++I)
            Stroke(M,{46.37+I*1.09,U,77.41},.84,2.32,.14,I<8 ? Cyan:I<12 ? AmberLite:Cherry);
    }
    Shell(M,{54.,0.,77.},Axis::Top,31.,18.,.83,1.47,Deep,6,.21);
    Plaque(M,{54.,0.,77.83},29.,16.,.11,1.19,Black,5,Axis::Top);
    Type(M,{59.,0.,77.96},U"КАДР  35",2.12,AmberLite);
    Type(M,{48.81,0.,77.96},U"СЕК",1.42,Pale);
    // Салазки под HDD и жгут к корпусу сервера.
    Shell(M,{56.,-66.,74.},Axis::Top,19.,23.,1.87,1.87,Deep,6,.49);
    Shell(M,{56.,-66.,75.8},Axis::Top,11.,14.,.74,1.24,Black,6,.29);
    Tube(M,Wire,.48,9,7.,{{53.,-66.,75.26},{42.,-66.,75.26},{42.,-82.,75.34},
        {107.,-82.,74.55},{113.,-79.,74.55},{120.,-63.,67.},{120.,-59.,1.2}});
    for (double S:{-1.,1.})
        Shell(M,{56.,-66.+4.36*S,76.54},Axis::Top,1.34,12.,.76,.49,Steel,4,.21);
    // Карандашная протирка рельефа на основании зимородка.
    Shell(M,{55.,65.,74.},Axis::Top,22.,25.,.79,.84,Lacquer,5,.19);
    Shell(M,{55.,65.,74.79},Axis::Top,20.,23.,.16,.39,Pale,5,.05);
    Hallmark(M,{55.,65.,74.97},7.82,true);
    Type(M,{46.1,65.,74.97},U"БРОНЗА   35",1.54,Deep);
    Shell(M,{65.,65.,74.96},Axis::Top,9.,2.21,.35,.28,Nickel,4,.11);
    for (double D:{-1.,1.})
        Tube(M,Steel,.14,8,1.44,{{66.61,65.+2.*D,74.7},{66.61,65.+2.*D,76.2},{64.42,65.+2.*D,75.2}});
    return M;
}

// Чёрный портал ограничивает глубину «экрана». Перед ним кресла, за ним
// параллельные планы записи. Оправа с потемневшей амальгамой по краям.
inline Mesh Picture()
{
    Mesh M;
    Stroke(M,{834.,0.,147.},6.,820.,546.,Black);
    for (double S:{-1.,1.})
    {
        Stroke(M,{718.,S*316.,142.},24.,134.,389.,Velvet);
        Stroke(M,{721.,0.,142.+161.*S},19.,518.,102.,Black);
        for (int I=0;I<6;++I)
            Tube(M,Shade(Velvet,.75+.11*I),12.4,16,0.,{{703.,S*(269.+19.*I),-120.},{703.,S*(269.+19.*I),413.}});
    }
    constexpr Finish Fog{0x243439,.84f,.012f};
    Noise GrainDust{6421};
    Drapery(M,62,39,[](double U,double V)
    {
        return Point{817.,(U-.5)*551.,18.+244.*V};
    },[&](double U,double V)
    {
        const double Slats=.079*std::sin(101.*V+6.*U);
        return Shade(Fog,.52-.18*V+.091*GrainDust.Next()+Slats+.23*std::exp(-51.*(U-.23)*(U-.23)));
    });
    // Отражение деревянных жалюзи, перекладины и двух подвесов.
    for (int I=-4;I<=4;++I)
    {
        const double Y=I*57.;
        Stroke(M,{813.,Y,146.},2.,4.,158.,Deep);
        for (int J=0;J<10;++J)
            Stroke(M,{815.,Y+28.,88.+J*15.},2.,51.,5.,Shade(Deep,.36+.23*GrainDust.Next()));
    }
    for (double S:{-1.,1.})
    {
        const double Y=133.*S;
        Tube(M,Wire,1.31,9,0.,{{805.,Y,213.},{805.,Y,244.}});
        M.Part({805.,Y,215.},Axis::Bottom,0.,0.,11,
            {{0.,4.,-77.,Brass},{4.,5.,0.,Brass},{15.,17.,-46.,Deep},{16.,17.,3.,Brass},
             {17.,16.,61.,Gold},{17.41,10.,82.,AmberLite},{20.,7.,53.,Pale}});
        Stroke(M,{744.,S*269.,146.},9.,93.,238.,Lake);
        Stroke(M,{744.,0.,146.+100.*S},9.,449.,42.,Deep);
        const double Z=146.+79.*S;
        for (int I=0;I<3;++I)
        {
            Tube(M,I==0 ? Brass:I==1 ? Gold:Trim,1.85,12,0.,{{737.,-225.,Z+S*I*4.},{737.,225.,Z+S*I*4.}});
            Tube(M,I==0 ? Brass:I==1 ? Gold:Trim,1.85,12,0.,{{737.,S*(224.+I*4.),65.},{737.,S*(224.+I*4.),227.}});
        }
        for (int I=0;I<24;++I)
        {
            const double D=1.+8.*GrainDust.Next();
            Stroke(M,{742.,S*(223.-.42*D),77.+6.*I},.81,D,2.4,Shade(Fog,.61+.51*GrainDust.Next()));
        }
    }
    // Контрольная строка кассеты, индикатор паузы и время — поверх кадра.
    Type(M,{737.,-156.,47.},U"КАМЕРА  02",10.7,Pale,false);
    Type(M,{737.,121.,47.},U"00  0",13.4,Cyan,false);
    for (double Z:{44.,50.}) Disk(M,{737.,134.,Z},1.18,.53,Cyan);
    Disk(M,{737.,176.,41.},1.41,.41,Cyan);
    return M;
}

inline Mesh Envelope()
{
    Mesh M;
    constexpr Finish Kraft{0xb77439,.81f,.001f},Flax{0xf4c88f,.86f,.002f},Banknote{0xa6bd9b,.94f,.001f};
    Shell(M,{},Axis::Face,167.,69.,3.91,1.49,Kraft,6,.63);
    // Видны срез пачки, широкая защитная полоса и несколько торчащих купюр.
    for (int I=0;I<5;++I)
    {
        const Point P{-1.1-I*.29,-11.+.91*I,32.3-I*1.3};
        Shell(M,P,Axis::Face,106.,28.,.21,.96,I%2 ? Banknote:Pale,5,.09);
        Stroke(M,Plus(P,{-.23,6.,10.27}),.12,74.,.91,Lake);
        Stroke(M,Plus(P,{-.23,22.,9.21}),.12,5.,7.,Deep);
        Type(M,Plus(P,{-.27,-41.,10.23}),U"5000",4.26,Deep,false);
    }
    Shell(M,{-3.93,-6.,-3.},Axis::Face,120.,30.,.41,1.87,Flax,6,.14);
    Type(M,{-4.39,-6.,-3.},U"ПРИСТАНЬ",12.77,Deep,false);
    Pen{M,{-4.47,-6.,-3.}}.Line(.55,Velvet,{{-56.,-11.},{56.,-11.},{56.,11.},{-56.,11.},{-56.,-11.}});
    Pen{M,{-3.97,0.,0.}}.Line(.51,Grain,{{-81.,29.},{-60.,15.},{60.,15.},{81.,29.}});
    for (int I=0;I<42;++I)
        Stroke(M,{-3.98,-80.+I*3.88,-30.},.06,1.87,.49,Flax);
    return M;
}

inline void Signet(Mesh& M)
{
    const auto Start=M.Vertices.size();
    M.Part({},Axis::Back,0.,0.,13,
        {{-4.31,6.17,-79.,Brass},{-4.06,7.15,-46.,Gold},{-3.61,7.34,-11.,Gold},
         {-3.16,7.16,34.,Dull},{-2.72,7.38,-32.,Gilt},{2.72,7.38,0.,Gold},
         {3.16,7.16,32.,Dull},{3.61,7.34,-32.,Gilt},{4.06,7.15,11.,Gold},{4.31,6.17,76.,Brass}});
    Yaw(M,Start,{0.,-23.,-6.},90.);
    Shell(M,{-5.3,-23.,-6.},Axis::Face,15.81,13.74,4.21,5.27,Gold,8,.93);
    Shell(M,{-9.31,-23.,-6.},Axis::Face,16.16,14.13,1.71,5.41,Brass,8,.43);
    Plaque(M,{-11.,-23.,-6.},15.7,13.87,.72,5.4,Gold,9);
    constexpr Finish Onyx{0x010509,.34f,.08f};
    Plaque(M,{-11.72,-23.,-6.},13.59,12.18,.39,4.8,Onyx,13);
    Hallmark(M,{-12.14,-23.,-6.},5.93,false);
    for (double S:{-1.,1.}) for (int I=-2;I<=2;++I)
        Disk(M,{-9.2,-23.+S*7.38,-6.+1.64*I},.39,1.21,Gilt);
}

// Обратная сторона ладони. Каждый палец идёт вдоль оси Y. Поперечник
// уменьшается за суставом, ногтевые ложа находятся на выпуклой стороне.
inline Mesh Hand(bool Mayor)
{
    constexpr Finish Skin{0x8f4930,.66f,.011f},Nail{0xae6a59,.35f,.011f};
    const auto Coat=Mayor ? Deep:Velvet;
    Mesh M;
    const auto Joint=[](double V,double D){return std::exp(-D*D*V*V);};
    const auto Smooth=[](double S)
    {
        const double K=std::clamp(S,0.,1.);
        return K*K*(3.-2.*K);
    };
    for (int I=0;I<4;++I)
    {
        constexpr double Span[]={39.,51.,58.,53.},Spread[]={-9.,-4.,3.,10.};
        const double Z=(I-1.5)*12.,Length=Span[I];
        const double Width=I==0 ? 4.92:I==2 ? 6.:5.64;
        // На каждой стороне кисти четыре полосы от запястья до
        // межпальцевой складки. Соседние полосы имеют общие границы
        // вплоть до Y=-16, где они образуют четыре окружности.
        for (double S:{-1.,1.})
        {
            Drapery(M,20,48,[&](double U,double V)
            {
                const double T=S<0. ? U:1.-U;
                const double A=Pi*(T-.5),B=Pi*((I+T)*.25-.5);
                const double H=std::cos(A),Y=50.-66.*V;
                const double R=.63+.37*Smooth(V*1.56);
                const double D=22.91*R*std::sin(B)+1.5*(1.-V);
                const double F=Smooth((V-.68)/.32);
                // Сухожилия и округлые костяшки. Дистальный край
                // совпадает с началом пальца по позиции и нормали.
                const double K=.68*std::cos(2.*Pi*(D/R/12.+.5))*Joint(V-.64,4.);
                const double Bump=(.79*Joint(Y+6.8,.31)-.15*Joint(Y+11.,1.7))*H*H;
                const double X=(8.74*R+K)*std::cos(B);
                return Point{S*((1.-F)*X+F*6.*H+Bump),Y,(1.-F)*D+F*(Z+6.*std::sin(A))};
            },[&](double U,double V)
            {
                const double H=std::sin(Pi*U),Y=50.-66.*V;
                const double Lines=.18*Joint(Y+8.75+.5*H,1.1)+.21*Joint(Y+11.05-.31*H,1.18);
                const double F=Smooth((V-.83)/.17);
                return Shade(Skin,(1.-F)*(.86+.07*H-Lines*H)+F*(.82+.21*std::cos(U*2.*Pi)));
            });
        }
        const double Root=7./Length;
        const auto Finger=[&](double U,double V)
        {
            const double A=-U*2.*Pi;
            const double R=Width*(.98-.29*V+.11*Joint(V-.44,14.)+.07*Joint(V-.73,16.)+
                .13*Joint(V-.11,12.)+.06*Joint(V-.89,15.))*std::sqrt(1.-.994*std::pow(V,26.));
            const double Lift=11.2*PosadkaFace::Ramp(float(V),.28f,.95f)-1.69*Joint(V-.38,7.);
            const double K=Smooth((V-Root)/.146);
            const double Radius=6.+K*(R-6.);
            return Point{K*Lift+Radius*std::cos(A),-9.-V*Length,Z+Radius*std::sin(A)+K*Spread[I]*V*V};
        };
        const auto Along=[&](double T){return Root+(1.-Root)*T;};
        Drapery(M,40,61,[&](double U,double T){return Finger(U,Along(T));},[&](double U,double T)
        {
            const double V=Along(T);
            const double A=2.*Pi*U,D=.009*std::cos(A);
            const double Creases=.36*Joint(V-.448+D,88.)+.19*Joint(V-.494+D,104.)+
                .32*Joint(V-.747+D,81.)+.18*Joint(V-.707+D,95.);
            return Shade(Skin,.82+.12*T-.21*std::cos(2.*A)-Creases);
        });
        // Ногтевое ложе повторяет кривизну подушечки. Лунка и светлый торец.
        Drapery(M,17,14,[&](double U,double V)
        {
            const double Side=U*2.-1.;
            auto P=Finger(.5+.116*Side,.797+.173*V+Side*Side*(.026-.058*V));
            P.X-=.08+.12*std::sin(Pi*V)*(1.-Side*Side);
            return P;
        },[&](double U,double V)
        {
            return Shade(Nail,V>.92 ? 1.52:V<.21 ? 1.16:.89+.11*std::sin(Pi*U));
        });
    }
    // Большой палец охватывает торец, огибая пачку с обратной стороны.
    Drapery(M,32,36,[&](double U,double V)
    {
        const double A=-U*2.*Pi;
        const double K=1.-V,R=(8.71-3.28*V+.91*Joint(V-.53,11.))*std::sqrt(1.-.994*std::pow(V,23.));
        return Point{3.+24.*(1.-K*K*K*K)+R*std::cos(A),11.-48.*V,
            12.+14.*V+13.*std::sin(Pi*V)+R*std::sin(A)};
    },[&](double,double V){return Shade(Skin,.73+.18*V-.22*Joint(V-.57,44.));});
    const auto Cuff=M.Vertices.size();
    M.Part({},Axis::Back,0.,0.,11,{{0.,16.81,-89.,Pale},{1.42,18.73,-19.,Bone},
        {15.29,19.36,-1.,Pale},{15.71,21.92,-41.,Coat},{24.21,23.41,-11.,Coat},
        {32.44,22.41,12.,Coat},{41.18,24.72,-18.,Coat},{257.,29.,-2.,Coat}});
    Yaw(M,Cuff,{0.,44.,0.},90.);
    Disk(M,{-18.33,51.,0.},2.71,1.26,Gold,10);
    Disk(M,{-19.58,51.,0.},1.81,.22,Lake,8);
    for (int J=0;J<3;++J) Disk(M,{-23.4-.69*J,74.+10.*J,2.},3.39,1.72,Black,8);
    if (Mayor) Signet(M);
    else
        for (auto& V:M.Vertices) for (auto* P:{V.Position,V.Normal})
        {P[1]=-P[1];P[2]=-P[2];}
    return M;
}

// Семисегментные знакоместа. Две копии индикатора принадлежат одной
// секции, поэтому счётчик на пульте всегда совпадает с экранным.
inline Mesh Digit(bool Tenths,int N)
{
    Mesh M;
    constexpr int Mask[]={63,6,91,79,102,109,125,7,127,111};
    for (bool Flat:{false,true})
    {
        const Point P=Flat ? Point{54.,Tenths ? 3.1:-3.1,77.967}:Point{737.,Tenths ? 187.:164.,47.};
        const Pen Draw{M,P,Flat};
        const double H=Flat ? 4.43:14.3;
        const auto Segment=[&](int I,double A,double B,double C,double D)
        {
            if (Mask[N]&(1<<I)) Draw.Line(H*.103,Cyan,{{H*A,H*B},{H*C,H*D}});
        };
        Segment(0,-.25,.5,.25,.5);Segment(1,.3,.44,.3,.06);Segment(2,.3,-.06,.3,-.44);
        Segment(3,-.25,-.5,.25,-.5);Segment(4,-.3,-.44,-.3,-.06);
        Segment(5,-.3,.06,-.3,.44);Segment(6,-.25,0.,.25,0.);
        if (Flat && Tenths) Draw.Line(.53,Cyan,{{-3.3,-2.},{-2.8,-2.}});
    }
    return M;
}
}
inline Mesh Piece(const Take&,int Item)
{
    using namespace Detail;
    Mesh M;
    switch (Item)
    {
    case Hall:return Booth();
    case Machine:Projector(M);break;
    case Table:return Console();
    case Screen:return Picture();
    case Packet:return Envelope();
    case Signer:case Giver:return Hand(Item==Signer);
    case PosadkaCinema::Disk:
        M=PosadkaStarlet::Find::Disk();
        for (auto& V:M.Vertices)
        {
            for (int I=0;I<3;++I) V.Color[I]=std::uint8_t(V.Color[I]*.64);
            V.UV[0]=std::min(V.UV[0],-12.57f);
        }
        break;
    case Music:case Mirror:return PosadkaStudio::Set::Slider();
    case Glint:
        Pen{M,{}}.Line(.14,Pale,{{-.57,-1.71},{.57,1.71}});
        Pen{M,{}}.Line(.13,Pale,{{-.91,.3},{.91,-.3}});
        Detail::Disk(M,{},.21,.13,Light);
        break;
    case Stop:
        for (double Y:{-5.,5.}) Stroke(M,{737.,Y,47.},.5,6.44,14.5,AmberLite);
        break;
    case Cursor:
        Shell(M,{},Axis::Top,3.71,7.21,.61,1.78,AmberLite,7,.27);
        break;
    default:
        if (Item>=Unit && Item<Total) return Digit(Item>=Decimal,Item>=Decimal ? Item-Decimal:Item-Unit);
    }
    return M;
}
}
