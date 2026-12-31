// №60. Интерьеры «Севера», см UE. Посадки предметов и точки зрачков
// используют ту же систему, что и камера. MI_1 получает параметры вершин.
#pragma once
#include "PosadkaSuiteProps.h"
#include "PosadkaContractSet.h"
#include "PosadkaStarletRoom.h"

namespace PosadkaSuite::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaContract::Set::Detail::Type;

constexpr Finish Verde{0x073035,.34f,.031f},Depth{0x061718,.22f,.024f},
    Fog{0x5d827d,.66f,.006f},Glaze{0xedcd90,.28f,.36f},Maple{0x6b3c21,.38f,.02f},
    Bronze{0x714625,.38f,.69f},Alabaster{0xd0b899,.29f,.011f},Brushed{0x876037,.41f,.77f},
    Dove{0xd3c9b9,.84f,.001f},Teal{0x174c51,.81f,.007f},Vein{0x997d5d,.56f,.01f},
    Graphite{0x0a1016,.26f,.18f},Tungsten{0xffe2a5,.46f,.01f},Ice{0x8de5dd,.19f,.007f},
    Mid{0x3b6660,.31f,.004f},Stripe{0xca6c26,.27f,.012f},DeepSea{0x0b1932,.24f,.031f},
    Evening{0x263549,.63f,.019f},Burgundy{0x621623,.44f,.004f},DarkCherry{0x300f14,.45f,.015f};

// Литая снежинка с восемью лучами, общий знак стойки и карт.
inline void North(Pen Seal,double R,Finish Dye)
{
    for (int I=0;I<8;++I)
    {
        const double T=I*Pi/4.,B=R*(I%2 ? .76:1.);
        const double C=std::cos(T),S=std::sin(T);
        Seal.Line(R*.075,Dye,{{C*.04*R,S*.04*R},{C*B,S*B}});
        Seal.Line(R*.05,Dye,{{B*(.69*C+.21*S),B*(.69*S-.21*C)},{B*.48*C,B*.48*S},
                                {B*(.69*C-.21*S),B*(.69*S+.21*C)}});
    }
}

inline Mesh Pass(bool Partner)
{
    Mesh M;
    const auto Face=Partner ? Burgundy:Verde;
    const auto Under=Partner ? DarkCherry:Depth;
    Shell(M,{},Axis::Top,8.56,5.4,.103,.33,Dove,7,.033);
    Plaque(M,{0.,0.,.095},8.526,5.36,.055,.32,Face,6,Axis::Top);
    const Pen Stamp{M,{0.,0.,.157},true};
    Stamp.Line(.21,Under,{{-4.17,2.26},{4.16,2.26}});
    Stamp.Line(.062,Glaze,{{-4.16,2.07},{4.16,2.07}});
    Stamp.Line(.058,Glaze,{{-4.16,-.69},{4.16,-.69}});
    North({M,{1.34,-3.28,.158},true},.57,Glaze);
    Type(M,{1.31,.18,.158},U"СЕВЕР",.85,Tungsten);
    Type(M,{-1.6,0.,.158},Partner ? U"СОКОЛОВ":U"ВОРОНОВ",.953,Dove);
    for (int I=0;I<3;++I)
    {
        const double R=.227+.171*I;
        Stamp.Line(.063,Glaze,{{3.21+R*.67,1.29-R*.71},{3.21+R*.94,1.29-R*.34},{3.21+R,1.29},
            {3.21+R*.94,1.29+R*.34},{3.21+R*.67,1.29+R*.71}});
    }
    return M;
}

// Пара комнат на стойке. Номера видны после первого выбора, до перехода
// в номер. До выбора горят две пунктирные строки.
inline Mesh Rooms(int Pick)
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        const double Y=S*7.;
        Type(M,{3.78,Y,.014},S<0 ? U"ВОРОНОВ":U"СОКОЛОВ",1.27,Dove);
        const int Three[]={0x66,0x3f,0x4f},Four[]={0x07,0x3f,0x66};
        for (int I=0;I<3;++I)
        {
            const unsigned Mask=Pick ? (S>0 && Pick==2 ? Four:Three)[I]:0x40;
            const Pen Draw{M,{-.86,Y+3.32*(I-1),.017},true};
            for (int K=0;K<7;++K)
            {
                const Finish On=Pick==2 && S>0 ? Tungsten:Ice;
                const auto Dye=Mask&(1u<<K) ? On:Depth;
                if (K%3==0)
                {
                    const double X=K==0 ? 2.41:K==3 ? -2.41:0.;
                    Draw.Line(.38,Dye,{{-.934,X},{.934,X}});
                }
                else
                {
                    const double U=K<4 ? 1.17:-1.17,Side=K==1 || K==5 ? 1.:-1.;
                    Draw.Line(.385,Dye,{{U,.244*Side},{U,2.19*Side}});
                }
            }
        }
    }
    const Pen Split{M,{0.,0.,.018},true};
    Split.Line(.088,Mid,{{0.,-4.94},{0.,4.94}});
    return M;
}

inline void Terminal(Mesh& M)
{
    Shell(M,{78.,0.,96.},Axis::Top,29.,16.4,2.14,2.13,Rubber,6,.45);
    Shell(M,{78.,0.,97.74},Axis::Top,32.,18.,2.6,2.27,Brushed,7,.49);
    Shell(M,{78.,0.,100.17},Axis::Top,31.72,17.84,.65,2.18,Graphite,6,.23);
    Shell(M,{78.,0.,100.63},Axis::Top,27.62,12.76,.37,1.41,Glass,6,.084);
    for (double D:{-1.,1.}) for (double S:{-1.,1.})
    {
        const Point At{78.+D*7.23,S*14.,100.81};
        Shell(M,At,Axis::Top,.88,.88,.096,.44,Bronze,6);
        Pen{M,Plus(At,{0.,0.,.104}),true}.Line(.104,Rubber,{{-.29,-.11},{.29,.11}});
    }
    for (int I=-4;I<=4;++I)
        Plaque(M,{70.57,I*.77,100.818},.368,.881,.13,.184,Rubber,4,Axis::Top);
    North({M,{85.58,0.,100.837},true},.896,Gilt);
    Tube(M,Graphite,.357,9,2.08,{{86.,11.,97.17},{92.,11.,97.17},{94.,13.,96.48},{104.,13.,96.48},{104.,13.,89.}});
}

inline Mesh Mobile(bool Partner)
{
    Mesh M;
    const auto Body=Partner ? DeepSea:Brushed;
    Shell(M,{},Axis::Top,7.35,14.7,.753,1.03,Body,10,.219);
    Plaque(M,{0.,0.,.7},7.24,14.53,.2,.984,Glass,9,Axis::Top);
    Plaque(M,{0.,0.,.889},6.93,13.37,.011,.831,DeepSea,9,Axis::Top);
    const Pen Draw{M,{0.,0.,.919},true};
    Draw.Line(.1,Ice,{{-1.03,-6.29},{1.03,-6.29}});
    Plaque(M,{6.89,0.,.882},1.64,.135,.028,.062,Trim,4,Axis::Top);
    Plaque(M,{6.89,1.34,.887},.249,.249,.026,.124,Wire,6,Axis::Top);
    for (int J=0;J<4;++J)
        Draw.Line(.083,Dove,{{-2.81+.165*J,5.77},{-2.81+.165*J,5.89+.082*J}});
    Draw.Line(.07,Ice,{{2.66,5.79},{1.84,5.79},{1.84,6.16},{2.66,6.16},{2.66,5.755}});
    Draw.Line(.16,Ice,{{1.95,5.98},{2.44,5.98}});
    Type(M,{4.39,0.,.91},Partner ? U"ЦАРЁВ":U"УТЮГ",.843,Dove);
    for (int J=0;J<3;++J)
    {
        const double X=J==0 ? 2.87:J==1 ? -1.16:-3.64,Y=(J%2 ? 1.:-1.)*(Partner ? -1.:1.);
        const int Rows=J==2 ? 1:2;
        Plaque(M,{X-.26,Y,.899},4.23,Rows*.4+.41,.015,.33,Y>0 ? Teal:Evening,4,Axis::Top);
        for (int I=0;I<Rows;++I)
            Draw.Line(.103,Ice,{{Y-1.71,X-.09-I*.38},{Y+1.54-I*.81-J*.14,X-.09-I*.38}});
    }
    for (double X:{1.55,3.17})
        Shell(M,{X,-3.674,.36},Axis::Face,.16,.36,.048,.058,Bakelite);
    for (double S:{-1.,1.}) for (int I=0;I<6;++I)
        Disk(M,{-7.317,S*(1.21+.289*I),.391},.077,.041,Rubber,3);
    Shell(M,{-7.313,0.,.385},Axis::Face,1.13,.314,.042,.131,Felt);
    return M;
}


// Каменная плита. Повторяющиеся тонкие ветви следуют прожилкам, а не
// локальным осям отдельных предметов. Участки выдачи карточек чистые.
inline void Marble(Mesh& M)
{
    Noise G{1931u};
    const Pen P{M,{70.5,0.,96.011},true};
    for (int I=-9;I<9;++I)
    {
        const double Drift=1.+4.*G.Next(),Origin=I*16.74+8.*G.Next();
        for (int K=0;K<15;++K)
        {
            const double V=K*3.91-29.6;
            const auto VeinY=[&](double H)
            {return Origin+.42*H+2.1*std::sin(Drift*H*.071)+1.52*std::sin(H*.21+.73*I);};
            const double U=VeinY(V),End=VeinY(V+3.91);
            if (V<0. && std::abs(std::abs(U)-46.)<11.) continue;
            P.Line(.036+.079*G.Next(),Shade(Vein,.85+.38*G.Next()),
                {{U,V},{VeinY(V+1.66)+G.Next()*.39,V+1.66},{End,V+3.91}});
            if (G.Next()<.22)
                P.Line(.043,Vein,{{U,V},{U-1.6,V+1.33},{U-1.28,V+2.39},{U-2.68,V+3.65}});
        }
    }
}

inline Mesh Checkin()
{
    Mesh M;
    Shell(M,{70.5,0.,0.},Axis::Top,342.,49.,9.,2.8,Bronze,4,.49);
    Shell(M,{70.5,0.,8.7},Axis::Top,350.,51.,81.,4.1,Verde,5,.84);
    for (int I=-37;I<=37;++I)
    {
        const auto F=I%9 ? (I%3 ? Maple:Ash):Brushed;
        Shell(M,{45.,4.52*I,48.},Axis::Face,4.23,75.,1.61,1.49,F,2,.41);
    }
    Shell(M,{70.5,0.,86.1},Axis::Top,354.,54.,3.,5.,Brass);
    Shell(M,{70.5,0.,89.1},Axis::Top,358.,63.,2.86,5.89,Grain,4,.25);
    Shell(M,{70.5,0.,91.96},Axis::Top,360.,65.,4.04,6.,Alabaster,8,.54);
    Marble(M);
    // Под картой Воронова открывается имя на афише. Соколову выдан
    // один конверт. Дата и загиб клапана видны сразу.
    Plaque(M,{55.,-46.,96.},11.,12.,.022,.28,Graphite,4,Axis::Top);
    Type(M,{54.,-46.,96.03},U"ЦАРЁВ",1.86,Tungsten);
    Type(M,{57.18,-46.,96.03},U"ТУР  35",1.04,Stripe);
    Type(M,{50.41,-46.,96.03},U"12   07",1.12,Ice);
    for (double S:{-1.,1.})
        for (int I=0;I<5;++I)
            Plaque(M,{56.+I*.92,-46.+S*4.67,96.021},.37,I%2 ? .73:.41,.01,.14,Stripe,3,Axis::Top);
    Plaque(M,{55.,46.,96.},13.,11.,.022,.21,Dove,4,Axis::Top);
    Type(M,{54.,46.,96.03},U"НА ДВОИХ",1.43,Verde);
    Pen{M,{55.,46.,96.03},true}.Line(.086,Vein,{{-6.37,5.36},{0.,.47},{6.37,5.36}});
    Terminal(M);
    const auto Before=M.Vertices.size();
    Bell(M);
    Yaw(M,Before,{60.,64.,-9.},0.);
    for (double S:{-1.,1.})
    {
        const double Y=139.*S;
        M.Part({72.,Y,96.},Axis::Top,0.,0.,10,
            {{0.,10.31,-90.,Rubber},{.45,10.88,0.,Bronze},{.93,10.31,49.,Brass},
             {1.66,8.84,56.,Gilt},{2.15,4.21,67.,Brass},{3.37,2.16,36.,Brass},
             {4.96,1.85,9.,Bronze},{5.44,1.19,48.,Gilt},{32.46,1.19,0.,Brass},
             {34.,2.83,-66.,Gilt},{35.21,3.24,0.,Brass},{39.,3.61,23.,Bronze}});
        M.Part({72.,Y,126.},Axis::Top,0.,0.,12,
            {{0.,15.29,-84.,Silk},{.6,15.41,21.,Brass},{1.26,15.16,10.,Brass},
             {22.,9.41,17.,Tungsten},{22.66,9.31,32.,Gilt},{23.,9.02,82.,Brass}});
        for (int I=0;I<12;++I)
        {
            const double A=Pi*I/6.;
            Tube(M,Lace,.133,6,0.,{{72.+15.18*std::cos(A),Y+15.18*std::sin(A),127.},
                                  {72.+9.33*std::cos(A),Y+9.33*std::sin(A),148.33}});
        }
    }
    // Журнал из нескольких книжных блоков, тиснёная рамка и закладка.
    const auto Book=M.Vertices.size();
    Shell(M,{},Axis::Top,24.,31.,.47,1.08,DarkCherry);
    for (int I=0;I<4;++I)
        Shell(M,{0.,0.,.45+I*.38},Axis::Top,23.7-I*.052,30.37,.38,.54,I%2 ? Dove:Paper,3,.045);
    Shell(M,{0.,0.,1.97},Axis::Top,24.,31.,.47,1.08,Burgundy);
    Pen{M,{0.,0.,2.449},true}.Line(.071,Glaze,{{-10.,-14.04},{10.,-14.04},{10.,14.04},{-10.,14.04},{-10.,-14.04}});
    Type(M,{6.,0.,2.451},U"СЕВЕР",2.5,Tungsten);
    North({M,{0.,0.,2.45},true},2.76,Glaze);
    Stroke(M,{-16.,4.,1.42},5.,1.07,.066,Verde);
    Tube(M,DarkCherry,1.18,12,0.,{{-14.3,-11.18,1.22},{14.3,-11.18,1.22}});
    Yaw(M,Book,{68.,-97.,96.},-11.);
    return M;
}

inline void Hall(Mesh& M,bool Night)
{
    // Плинтус, двухступенчатый карниз и декоративные стойки стен.
    Stroke(M,{32.,0.,-3.1},590.,545.,6.,Grain);
    Stroke(M,{32.,0.,314.},590.,545.,8.,Night ? Evening:Dove);
    for (int I=0;I<8;++I) for (int J=0;J<8;++J)
        Stroke(M,{-220.+72.*I,-232.75+66.5*J,-.19},71.93,66.42,.38,
               Night ? Shade(Evening,.91+.037*((I+J)%5)):Shade(Vein,.85+.033*((I+3*J)%8)));
    for (int I=0;I<4;++I)
    {
        const double D=I%2 ? 266.:288.,L=I%2 ? 576.:532.;
        const auto Start=M.Vertices.size();
        Stroke(M,{D+3.,0.,155.},6.,L,310.,Night ? Evening:Alabaster);
        Stroke(M,{D-1.,0.,11.},2.11,L,22.,Lacquer);
        Stroke(M,{D-1.17,0.,22.44},2.6,L,.94,Brass);
        Stroke(M,{D-2.,0.,300.},4.,L,19.9,Night ? Grain:Maple);
        Stroke(M,{D-3.,0.,290.},6.,L,1.56,Brushed);
        Stroke(M,{D-7.,0.,305.},7.,L,10.,Night ? Ash:Elm);
        for (int J=-2;J<=2;++J)
            Stroke(M,{D-.47,102.*J,156.},1.06,3.21,266.8,Night ? Ash:Brushed);
        Yaw(M,Start,{32.,0.,0.},90.*I);
    }
}

inline Mesh Foyer()
{
    Mesh M;
    Hall(M,false);
    // Фон виден из-за стойки. Глубина пазов даёт тень на табличках
    // и кромках. Панели разворачиваются вместе с буквами.
    const auto Back=M.Vertices.size();
    Shell(M,{256.,0.,155.},Axis::Face,197.,270.,6.,4.,Verde,5,.81);
    for (int I=-13;I<=13;++I)
        Shell(M,{250.,I*6.99,155.},Axis::Face,6.68,267.,2.57,2.64,I%3 ? Verde:Jade,3,.73);
    Shell(M,{247.94,0.,177.},Axis::Face,175.,104.,3.,14.,Brass,8,.94);
    Shell(M,{245.13,0.,177.},Axis::Face,171.74,101.,3.,13.,Depth,8,.46);
    North({M,{242.08,0.,201.}},18.,Glaze);
    Type(M,{242.07,0.,163.},U"СЕВЕР",24.62,Tungsten,false);
    for (double S:{-1.,1.})
    {
        Stroke(M,{243.,S*109.,156.},25.8,18.,267.,Maple);
        Stroke(M,{230.,S*109.,156.},1.42,13.,267.,Dull);
        Stroke(M,{229.,S*109.,156.},.74,3.8,267.,Light);
        Shell(M,{255.,S*177.,149.},Axis::Face,105.,118.,7.6,4.,Ash,4,.8);
        Shell(M,{248.,S*177.,149.},Axis::Face,100.,112.,1.68,2.7,Brass,5,.47);
        for (int I=0;I<3;++I) for (int J=0;J<4;++J)
        {
            const double Y=S*177.+(J-1.5)*24.,Z=115.+I*34.;
            Stroke(M,{246.,Y,Z},1.,23.,33.,Depth);
            Stroke(M,{241.,Y,Z-15.},10.,23.,1.58,Maple);
            Stroke(M,{241.,Y-11.,Z},10.,1.,33.,Elm);
            const int Flat=(I==2 ? 7:I+3)*100+(S>0. ? 5:1)+J;
            const char32_t Code[]={char32_t(U'0'+Flat/100),U'0',char32_t(U'0'+Flat%10)};
            Plaque(M,{235.96,Y,Z-14.13},17.,5.,.41,.62,Brushed);
            Type(M,{235.54,Y,Z-14.13},std::u32string_view(Code,3),3.24,Dove,false);
            Tube(M,Brass,.52,7,.89,{{245.71,Y,Z+9.},{239.54,Y,Z+9.},{238.81,Y,Z+10.81}});
            if (Flat==403 || Flat==704 || Flat%7==0) continue;
            SplitRing(M,{241.,Y,Z+7.},2.62,.171,false);
            Plaque(M,{241.76,Y,Z-2.42},7.3,15.5,.98,3.64,Flat%2 ? Burgundy:Verde,5);
            Disk(M,{240.8,Y,Z+4.26},.81,.43,Brass,4);
            North({M,{240.73,Y,Z-3.02}},2.42,Glaze);
        }
    }
    Yaw(M,Back,{},180.);
    return M;
}


// Пара кроватей с высоким стёганым изголовьем. Ткань свисает со стороны
// прохода, отдельный кант повторяет волну покрывала.
inline void Linen(Mesh& M,double Y)
{
    Shell(M,{-142.,Y,0.},Axis::Top,112.,205.,31.,6.,Grain,5,.82);
    Shell(M,{-142.,Y,30.5},Axis::Top,110.,203.,21.,6.,Dove,6,3.49);
    Shell(M,{-244.,Y,79.},Axis::Face,132.,149.,4.,3.4,Elm,4,.96);
    Shell(M,{-245.,Y,83.},Axis::Back,127.,137.,3.,3.31,Brushed,4,.38);
    for (int I=-3;I<=3;++I)
        Shell(M,{-242.,Y+17.5*I,95.},Axis::Back,17.46,105.,7.,6.12,Teal,5,2.98);
    const auto Quilt=[&](double U,double V)
    {
        const double A=2.*U-1.,B=2.*V-1.;
        const double Drop=std::max(0.,std::abs(A)-.82);
        const double Ripple=.86*std::sin(A*19.+B*3.)+.42*std::cos(B*6.-A*8.)+.35*std::sin(A*43.-B*5.);
        return Point{-117.+74.*V*2.-74.,Y+65.*A-std::copysign(244.*Drop*Drop,A),
            54.+Ripple-618.*Drop*Drop};
    };
    // Координата U поперёк, V вдоль. Нормаль Cross(dV,dU) вверх.
    Drapery(M,62,36,Quilt,[&](double U,double V)
    {
        const bool Band=V>.65 && V<.92;
        const double T=.98+.036*std::cos(17.*V+U*5.);
        return Shade(Band ? Burgundy:Dove,T);
    });
    for (double U:{.046,.951})
        for (int K=0;K<9;++K)
            Tube(M,Lace,.23,5,0.,{Quilt(U,K/9.),Quilt(U,(K+1)/9.)});
    for (int I:{-1,1})
    {
        const auto First=M.Vertices.size();
        Shell(M,{},Axis::Top,49.,37.,12.,8.,Dove,6,5.73);
        Shell(M,{0.,0.,5.86},Axis::Top,49.41,37.45,.39,8.11,Lace,5,.15);
        Yaw(M,First,{-213.,Y+I*25.6,51.48},2.4*I);
    }
}

inline void Drapes(Mesh& M)
{
    // Окно смотрит в сторону железной дороги. Низкие окна на другом
    // берегу, отдельные лампы и отражения за складками штор.
    Stroke(M,{-252.,0.,164.},3.,164.,211.,DeepSea);
    Noise G{615u};
    for (int I=-7;I<=7;++I)
    {
        const double H=23.+23.*G.Next();
        Stroke(M,{-249.92,10.41*I,62.+H*.5},1.28,10.36,H,Graphite);
        for (int J=0;J<3;++J)
            if (G.Next()>.44)
                Stroke(M,{-249.03,10.41*I+1.63,68.+9.*J},.58,2.44,3.08,J==1 ? Ice:Tungsten);
    }
    for (double Z:{58.,230.,268.}) Stroke(M,{-244.,0.,Z},10.,160.,6.,Ash);
    for (int K=-1;K<=1;++K) Stroke(M,{-243.,74.*K,163.},10.3,6.,211.,Maple);
    Stroke(M,{-238.,0.,57.},20.,169.,8.,Alabaster);
    Tube(M,Gilt,1.37,12,0.,{{-218.,-117.,279.},{-218.,117.,279.}});
    for (int K:{-1,1})
    {
        const auto Fold=[&](double U,double V)
        {
            const double F=U*Pi*(12.+K)+.281*std::sin(V*7.+U*11.)+.71*std::cos(U*19.);
            return .82*std::cos(F)+.21*std::cos(F*2.18+V*17.);
        };
        Drapery(M,105,24,[&](double U,double V)
        {
            const double H=V*266.,F=Fold(U,V),B=std::pow(1.-V,2.);
            return Point{-218.+(5.3+2.5*B)*F,K*(72.-6.*B)+(0.5-U)*(67.+9.*B),5.+H+1.21*F};
        },[&](double U,double V)
        {
            return Shade(U<.026 || U>.974 ? Lace:Evening,.81+.29*Fold(U,V)+.09*std::sin(13.*V-11.*U));
        });
        for (int I=-2;I<=2;++I)
        {
            const auto First=M.Vertices.size();
            SplitRing(M,{},3.29,.368,false);
            Yaw(M,First,{-218.,72.*K+I*14.,278.3},90.);
            Stroke(M,{-218.,72.*K+I*14.,273.3},1.22,3.91,6.3,Evening);
        }
    }
}

inline void FloorLamp(Mesh& M,double Y)
{
    // Матовая колба, полупрозрачный вид передаёт цвет тёплой ткани.
    M.Part({-161.,Y,0.},Axis::Top,0.,0.,11,
        {{0.,16.,-85.,Rubber},{.83,16.61,5.,Brass},{3.12,16.,26.,Bronze},
         {3.64,15.,68.,Gilt},{4.31,3.54,72.,Brass},{5.47,2.17,62.,Brass},
         {8.41,1.58,17.,Bronze},{130.,1.58,0.,Brass},{132.,2.31,-33.,Gilt},
         {138.,2.11,0.,Brass},{144.,5.64,16.,Bronze}});
    M.Part({-161.,Y,134.},Axis::Top,0.,0.,11,
        {{0.,22.,-81.,Lace},{.91,22.1,5.,Brass},{35.,15.64,11.,Tungsten},{35.91,15.47,29.,Brass}});
    for (int I=0;I<18;++I)
    {
        const double A=I*Pi/9.;
        Tube(M,Lace,.149,6,0.,{{-161.+22.*std::cos(A),Y+22.*std::sin(A),134.91},
                              {-161.+15.61*std::cos(A),Y+15.61*std::sin(A),169.14}});
    }
}

inline Mesh Apartment()
{
    Mesh M;
    Hall(M,true);
    Drapes(M);
    Linen(M,-180.);Linen(M,180.);
    FloorLamp(M,94.);
    // Прикроватная тумба со второй стороны сохраняет разницу фонов
    // при монтаже переписки с двух этажей.
    Shell(M,{-158.,-88.,0.},Axis::Top,54.,48.,64.,4.6,Elm,5,1.56);
    Shell(M,{-158.,-88.,63.},Axis::Top,56.,49.,3.64,4.61,Maple,5,.28);
    for (int I=0;I<2;++I)
    {
        Shell(M,{-135.,-88.,23.+I*26.},Axis::Back,47.,24.,2.7,2.1,Ash,5,.57);
        Tube(M,Brass,.61,7,1.54,{{-132.42,-93.,26.+I*26.},{-128.96,-93.,26.+I*26.},
            {-128.96,-83.,26.+I*26.},{-132.42,-83.,26.+I*26.}});
    }
    Shell(M,{-158.,-88.,66.64},Axis::Top,28.,14.,12.,2.68,Bakelite,6,.83);
    const auto Mark=M.Vertices.size();
    Type(M,{0.,0.,0.},U"04  17",3.78,Stripe,false);
    for (double Z:{-.79,.79}) Pen{M,{0.,0.,Z}}.Line(.44,Stripe,{{-.22,0.},{.22,0.}});
    Yaw(M,Mark,{-150.97,-88.,72.4},180.);
    return M;
}

inline void Chair(Mesh& M,double Y)
{
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
    {
        const Point P{7.+S*18.8,Y+19.*D,0.};
        M.Part(P,Axis::Top,0.,0.,6,
            {{0.,1.69,-88.,Rubber},{1.13,1.81,0.,Rubber},{4.53,1.93,0.,Brass},
             {30.,2.24,0.,Elm},{34.,2.86,-6.,Maple}});
    }
    Shell(M,{7.,Y,33.},Axis::Top,47.,44.,5.,3.1,Grain,6,.94);
    Shell(M,{7.,Y,38.},Axis::Top,48.,44.,6.,4.11,Teal,7,2.69);
    Shell(M,{-15.,Y,71.},Axis::Face,45.,78.,3.92,5.42,Ash,6,.92);
    Shell(M,{-15.33,Y,85.},Axis::Back,41.,42.,2.68,6.84,Teal,6,.92);
    for (int I=-1;I<=1;++I)
        Tube(M,Gilt,.16,7,0.,{{-14.88,Y+I*12.,40.},{-14.88,Y+I*12.,61.}});
    for (int I=-6;I<=6;++I) Disk(M,{-18.83,Y+I*2.76,106.6},.41,.27,Brass,3);
}

inline Mesh WritingTable()
{
    Mesh M;
    for (double S:{-1.,1.})
    {
        Chair(M,S*50.);
        for (double X:{45.,96.})
        {
            M.Part({X,S*75.,0.},Axis::Top,0.,0.,7,
                {{0.,2.71,-82.,Felt},{.92,3.04,0.,Brass},{4.91,2.91,0.,Bronze},
                 {5.7,2.66,33.,Brass},{53.,2.82,0.,Ash},{64.,3.67,-9.,Maple},{70.,3.67,0.,Elm}});
        }
        Stroke(M,{70.5,S*75.,66.8},51.,3.7,6.31,Grain);
    }
    Shell(M,{70.5,0.,70.},Axis::Top,159.,64.,1.77,3.61,Elm,5,.34);
    Shell(M,{70.5,0.,71.61},Axis::Top,160.,65.,.71,3.76,Dull,5,.27);
    Shell(M,{70.5,0.,72.32},Axis::Top,160.,65.,1.68,3.96,Ash,6,.57);
    // Прожилки орехового шпона и короткие царапины у бокового торца.
    Noise G{10041u};
    const Pen GrainLine{M,{70.5,0.,74.013},true};
    for (int I=0;I<171;++I)
    {
        const double V=G.Next()*59.-29.5,U=G.Next()*136.-68.;
        const double L=.47+G.Next()*8.21,Drift=.02+.39*G.Next();
        if (V< -9. && std::abs(std::abs(U)-45.)<18.) continue;
        GrainLine.Line(.035+.07*G.Next(),I%5 ? Shade(Ash,.77):Shade(Maple,.91),
            {{U-L,V},{U-.41*L,V+Drift},{U+.17*L,V+Drift*.87},{U+L,V-.14}});
    }
    // Чашки на подставках за пределами движения кистей над столом.
    for (double S:{-1.,1.})
    {
        const Point P{83.,S*65.,74.};
        M.Part(P,Axis::Top,0.,0.,11,
            {{0.,6.34,-90.,Welt},{.21,6.61,0.,Vinyl},{.49,6.44,66.,Welt},
             {.53,3.46,90.,Welt},{1.,3.62,0.,Porcelain},{10.74,4.22,0.,Porcelain},
             {11.14,4.04,61.,Dove},{11.,3.81,135.,Porcelain},
             {9.71,3.72,179.,Porcelain},{9.64,3.67,91.,Grain}});
        Tube(M,Porcelain,.58,8,1.56,{{83.,S*68.71,82.84},{83.,S*72.37,82.84},
             {83.,S*72.1,78.32},{83.,S*68.48,77.84}});
    }
    return M;
}
}

inline Mesh Piece(const Take&,int Item)
{
    switch (Item)
    {
    case DeskShell:return Detail::Foyer();
    case SuiteShell:return Detail::Apartment();
    case Counter:return Detail::Checkin();
    case Table:return Detail::WritingTable();
    case VCard:case SCard:return Detail::Pass(Item==SCard);
    case Offer:case Together:case Apart:return Detail::Rooms(Item-Offer);
    case VPhone:case SPhone:return Detail::Mobile(Item==SPhone);
    default:return {};
    }
}
}
