// №79. Путевая будка, кушетка и билет в см UE. Вид в сторону окна
// от +X. На билете верх строки обращён к +X, корешок справа (+Y).
#pragma once
#include "PosadkaHaltProps.h"
#include "PosadkaContractSet.h"

namespace PosadkaHalt::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Shade;
using PosadkaDuet::Set::Detail::Drapery;

constexpr Finish Card{0xe8cf96,.89f,.001f},Pulp{0x986532,.98f,.001f},PrintRed{0x760e0b,.71f,.003f},
    PrintBlue{0x031329,.67f,.005f},Faded{0x9e7450,.87f,.003f},IvoryInk{0xffeec4,.73f,.001f},
    Ticking{0x193432,.88f,.002f},Piping{0x0b1a19,.69f,.009f},Thread{0x897e5a,.97f,.001f},
    Oak{0x46200e,.55f,.007f},Splinter{0x815336,.87f,.003f},Bark{0x1d100b,.77f,.007f},
    Soot{0x090e10,.89f,.074f},CastIron{0x202222,.66f,.55f},Rust{0x65220d,.83f,.16f},
    Teal{0x0c3135,.64f,.06f},OilPaint{0x244848,.51f,.031f},Lime{0x928160,.92f,.001f},
    Putty{0xbab48e,.67f,.016f},Glow{0xffbe5f,.29f,.012f},Ember{0xeb3904,.54f,.02f};

inline void Admit(Mesh& M,bool Counterfoil)
{
    // Отрывная часть соединена с основой только бумажными перемычками.
    // На обеих сторонах картона видны заломы вдоль сгиба и потёртые края.
    Noise Fibre{791};
    const auto Leaf=[&](double From,double To,double Left,double Right,int NX,int NY)
    {
        const auto At=[&](int I,int J,double Z)
        {
            const double X=From+I*(To-From)/NX,Y=Left+J*(Right-Left)/NY;
            const double Curl=std::max(0.,std::abs(X)+std::abs(Y)-9.);
            const double Fold=std::max(0.,1.-std::abs(X*.69+Y-7.76)*5.);
            return Point{X,Y,Z+Curl*Curl*(Y>0. ? .054:.08)-.009*Fold};
        };
        const auto EdgeSide=[&](int A,int B,int C,int D)
        {
            const auto K=Mesh::Index(M.Vertices.size());
            const Point P=At(A,B,-.02),Q=At(C,D,-.02);
            const Point N=Unit(Cross(Minus(Q,P),{0.,0.,1.}));
            M.Add(P,N,Pulp);M.Add(Q,N,Pulp);
            M.Add(At(C,D,.02),N,Paper);M.Add(At(A,B,.02),N,Paper);
            M.Indices.insert(M.Indices.end(),{K,K+2,K+1,K,K+3,K+2});
        };
        for (int J=0;J<=NY;++J) for (int I=0;I<=NX;++I)
        {
            const auto K=Mesh::Index(M.Vertices.size());
            const Point N=Unit(Cross(Minus(At(I+1,J,0.),At(I-1,J,0.)),
                                     Minus(At(I,J+1,0.),At(I,J-1,0.))));
            const Point P=At(I,J,.02);
            const double L=std::min(3.-std::abs(P.X),7.-std::abs(P.Y));
            const double Tint=(.938+.068*Fibre.Next())*(1.-.27*std::exp(-11.*L));
            M.Add(P,N,Shade(Card,Tint));
            M.Add(At(I,J,-.02),Scale(N,-1.),Shade(Paper,Tint));
            if (!I || !J) continue;
            const auto A=K-2*(NX+1);
            M.Indices.insert(M.Indices.end(),{A-2,K,A,A-2,K-2,K,A-1,A+1,K+1,A-1,K+1,K-1});
        }
        for (int I=0;I<NX;++I)
        {
            if (NX>1 && (!Counterfoil || I%3)) EdgeSide(I,0,I+1,0);
            if (Counterfoil || NX==1 || I%3) EdgeSide(I+1,NY,I,NY);
        }
        for (int J=0;J<NY;++J)
        {
            EdgeSide(0,J+1,0,J);
            EdgeSide(NX,J,NX,J+1);
        }
    };
    const Pen InkLine{M,{0.,0.,.024},true};
    if (Counterfoil)
    {
        Leaf(-3.,3.,4.39,7.,60,23);
        // Контрольная полоса с отверстиями киноплёнки и номером бланка.
        InkLine.Line(.069,PrintBlue,{{4.81,-2.52},{4.81,2.52},{6.55,2.52},{6.55,-2.52},{4.78,-2.52}});
        for (int I=-6;I<=6;++I) for (double Y:{4.99,6.37})
            InkLine.Line(.197,PrintBlue,{{Y-.088,I*.36},{Y+.088,I*.36}});
        const auto Stub=M.Vertices.size();
        Type(M,{.249,0.,.027},U"КИНО",.393,PrintRed);
        Type(M,{-.278,0.,.027},U"035217",.325,PrintBlue);
        Yaw(M,Stub,{0.,5.68,0.},-90.);
    }
    else
    {
        Leaf(-3.,3.,-7.,4.31,60,73);
        for (int J=0;J<20;++J) Leaf(-3.+J*.3,-2.9+J*.3,4.31,4.39,1,1);
        InkLine.Line(.065,PrintRed,{{-6.62,-2.6},{-6.62,2.6},{3.93,2.6},{3.93,-2.6},{-6.65,-2.6}});
        InkLine.Line(1.37,PrintRed,{{-6.62,1.92},{3.93,1.92}});
        InkLine.Line(.037,Faded,{{-6.6,1.10},{3.91,1.10}});
        InkLine.Line(.067,PrintRed,{{-6.6,-1.11},{3.91,-1.11}});
        // Ограничиваем острые выносы в стыках штрихов кеглем строки.
        const auto Name=M.Vertices.size();
        Type(M,{1.93,-1.34,.029},U"ПРЕМЬЕРА",.755,IvoryInk);
        for (auto I=Name;I<M.Vertices.size();++I)
            M.Vertices[I].Position[0]=std::min(2.36f,M.Vertices[I].Position[0]);
        for (double S:{-1.,1.})
        {
            Pen{M,{1.94,-1.34+4.12*S,.029},true}.Star(.384,IvoryInk);
            InkLine.Line(.047,Faded,{{-1.34+S*2.38,-1.8},{-1.34+S*4.87,-1.8}});
            InkLine.Line(.022,Faded,{{-1.34+S*2.38,-1.93},{-1.34+S*4.87,-1.93}});
        }
        const auto Seat=M.Vertices.size();
        Pen{M,{-.029,-2.64,.027},true}.Text(U"МЕСТО",1.49,PrintBlue,0.,.175);
        for (auto I=Seat;I<M.Vertices.size();++I)
            M.Vertices[I].Position[0]=std::min(.848f,M.Vertices[I].Position[0]);
        Pen{M,{0.,2.49,.027},true}.Text(U"2",1.64,PrintRed,0.,.207);
        Type(M,{-1.88,-1.34,.027},U"ЦАРЁВ",.821,PrintBlue);
    }
    // Дорожки смятых волокон тянутся от краёв вглубь билета.
    for (int I=0;I<199;++I)
    {
        const double Y=-6.62+13.18*Fibre.Next(),X=(I%2 ? 1.:-1.)*(2.94-.52*Fibre.Next());
        if ((Y>4.35)!=Counterfoil || std::abs(Y-4.35)<.25 || std::abs(Y)+std::abs(X)>8.83) continue;
        InkLine.Line(.005+.021*Fibre.Next(),I%4 ? Paper:Pulp,{{Y,X},{Y+.048,X*.98},{Y+.126,X*.972}});
    }
    if (Counterfoil) return;
    for (double D:{0.,.025})
        Pen{M,{0.,0.,.031},true}.Line(.016,D==0. ? Faded:IvoryInk,
            {{-5.64+D,-2.94},{-5.21+D,-2.03},{-4.89+D,-1.33},{-4.69+D,-.97}});
}

inline void Daybed(Mesh& M)
{
    // Латунные подпятники на точёных ножках. Две поперечины входят
    // в гнёзда продольных царг. Шурупы прикрыты штампованными шайбами.
    for (double S:{-1.,1.})
    {
        const double X=51.+S*29.;
        for (double Y:{-90.,90.})
        {
            M.Part({X,Y,0.},Axis::Top,0.,0.,9,{{0.,2.17,-75.,Rubber},{.46,2.33,0.,Rubber},
                {.51,2.39,-48.,Dull},{2.65,2.52,0.,Brass},{2.83,2.39,52.,Brass},
                {15.,2.77,-3.,Oak},{16.1,3.14,-8.,Ash},{16.32,3.23,10.,Ash},
                {16.89,2.93,54.,Oak},{17.3,2.53,69.,Grain},{18.4,2.72,-22.,Oak},
                {21.8,3.96,-13.,Oak},{22.4,4.,24.,Ash},{23.,3.83,54.,Ash},{41.,3.75,0.,Oak}});
        }
        Shell(M,{X,0.,25.},Axis::Top,173.,5.5,14.,.63,Oak,6,.43);
        Shell(M,{51.,S*90.,25.},Axis::Top,5.5,51.5,14.,.63,Oak,6,.43);
    }
    Shell(M,{51.,0.,39.},Axis::Top,196.,69.,3.1,4.1,Bark,9,.57);
    for (double Y:{-90.,90.}) for (double Z:{28.,36.})
    {
        M.Part({83.51,Y,Z},Axis::Back,0.,0.,5,{{0.,.99,-53.,Rust},{.25,.94,23.,Dull},
            {.32,.72,74.,Dull},{.54,.64,28.,Brass},{.61,.49,62.,Brass}});
        Stroke(M,{84.13,Y,Z},.044,.85,.122,Bark);
    }
    Noise Wear{793};
    const auto Wood=M.Vertices.size();
    for (int I=0;I<121;++I)
    {
        const double Y=-75.+150.*Wear.Next(),Z=25.6+12.8*Wear.Next(),W=.58+7.*Wear.Next();
        Pen{M,{-82.775,Y,Z}}.Line(.073+.117*Wear.Next(),I%5 ? Grain:Splinter,
            {{-W,.12},{-.64*W,.09},{.37*W,-.024},{W,0.}});
    }
    Yaw(M,Wood,{},180.);

    // Горизонтальный кант с двойным швом. Мягкий верх имеет отдельную
    // сетку. Контакт с телом на Z=62, к торцам наполнитель примят.
    M.Part({51.,0.,0.},Axis::Top,94.,30.,11,{
        {42.1,3.1,-90.,Piping},{42.47,4.17,-52.,Piping},{43.6,5.31,-32.,Ticking},
        {44.52,5.54,-9.,Ticking},{44.8,5.93,-34.,Piping},{45.05,6.,0.,Piping},
        {45.32,5.94,34.,Piping},{45.48,5.67,72.,Piping},{46.,5.76,-5.,Ticking},
        {50.1,5.98,0.,Ticking},{55.9,5.79,6.,Ticking},{56.17,5.93,-44.,Piping},
        {56.42,6.,0.,Piping},{56.69,5.92,41.,Piping},{56.84,5.69,70.,Piping},
        {57.51,5.47,19.,Ticking},{58.68,4.87,37.,Ticking},{59.68,3.88,53.,Ticking},
        {60.12,3.1,64.,Ticking}});
    const auto Shape=[](double U,double V)
    {
        const double X=2.*V-1.,Y=2.*U-1.,R=std::max(0.,std::abs(X)*33.1-30.);
        const double W=94.+std::sqrt(std::max(0.,3.1*3.1-R*R));
        const double Fold=.17*std::sin(Y*95.+X*13.)+.072*std::sin(192.*Y-X*21.);
        const double Base=(1.-std::pow(X,8))*(1.-std::pow(Y,20));
        return Point{51.+33.1*X,W*Y,60.12+Base*(1.88-std::pow(X,6)*(.25+Fold))};
    };
    Drapery(M,222,64,Shape,[&](double U,double V)
    {
        const double Tuft=.5+.5*std::sin(118.*U+12.*V+2.4*std::cos(32.*V+43.*U));
        const double Selvedge=std::pow(2.*V-1.,6);
        return Shade(Ticking,.92+.11*Wear.Next()+.16*Tuft+.24*Tuft*Selvedge);
    });
    for (int I=-98;I<=98;++I)
        for (double Z:{45.89,55.64}) Tube(M,I%17 ? Seam:Thread,.057,6,0.,
            {{86.76,I*.94-.284,Z},{86.76,I*.94+.284,Z+.031}});
    // Латка на боковине пришита крупными стежками через старый кант.
    Shell(M,{86.67,-62.,50.6},Axis::Back,15.3,7.3,.324,.84,Shade(Ticking,.78),5,.13);
    for (double S:{-1.,1.})
    {
        const double Z=50.6+S*3.15;
        for (int I=-7;I<=7;++I)
        {
            const double Y=-62.+I*.93;
            Tube(M,Thread,.055,6,0.,{{86.94,Y-.28,Z},{86.94,Y+.23,Z+.09}});
        }
        for (int I=-3;I<=3;++I)
        {
            const double Y=-62.+S*7.04,H=50.6+I*.89;
            Tube(M,Thread,.06,6,0.,{{86.94,Y,H-.32},{86.94,Y+.12,H+.34}});
        }
    }
    for (int I=-29;I<=29;++I)
        for (double Y:{-99.8,99.8}) Tube(M,Seam,.061,6,0.,{{50.72+I,Y,55.64},{51.27+I,Y,55.67}});
}

inline void Floor(Mesh& M)
{
    // Половицы вдоль прохода. Шляпки гвоздей рядами над лагами.
    // Краска на выпуклых волокнах стёрта сильнее между дверью и окном.
    Stroke(M,{70.,0.,-5.},501.,472.,4.,Bark);
    Noise Scuff{7903};
    constexpr double Step=470./31.;
    for (int J=-15;J<=15;++J)
    {
        const double Y=J*Step;
        const auto Tint=Shade(Oak,.61+.55*Scuff.Next());
        Shell(M,{70.,Y,-3.2},Axis::Top,Step-.105,500.,3.2,.49,Tint,2,.31);
        for (int I=0;I<35;++I)
        {
            const double X=-143.+421.*Scuff.Next(),U=6.8*(Scuff.Next()*2.-1.);
            const double W=2.4+30.*Scuff.Next(),Run=.07+.29*Scuff.Next();
            auto Tone=Shade(I%6 ? Grain:Splinter,.62+.34*Scuff.Next());
            if (std::abs(Y)<87. && X>91. && !(I%4)) Tone=Shade(Splinter,.81);
            Pen{M,{X,Y+U,.009+.0006*I},true}.Line(.057+Scuff.Next()*.23,Tone,
                {{0.,-W},{Run*.67,-W*.14},{Run,.32*W},{0.,W}});
        }
        for (int I=0;I<7;++I)
        {
            const double X=-162.+I*76.+1.9*Scuff.Next();
            Pen{M,{X,Y+(I%2 ? -3.1:3.1),.036},true}.Line(.55,Soot,{{-.29,0.},{.29,0.}});
        }
    }
    Stroke(M,{70.,0.,268.},512.,479.,8.,Bark);
    for (int J=-11;J<=11;++J)
        Stroke(M,{70.+21.7*J,0.,263.4},21.48,471.,1.29,Shade(Oak,.64+.24*Scuff.Next()));
    for (double X:{-158.,-49.,61.,172.,281.})
        Shell(M,{X,0.,251.},Axis::Top,470.,9.,12.,.81,Grain,3,.44);
}

enum class Opening { Solid,Window,Door };
inline void Lining(Mesh& M,Point At,double Width,double Angle,Opening Gap=Opening::Solid)
{
    const auto Start=M.Vertices.size();
    Noise Wear{unsigned(796+Angle)};
    const auto Board=[&](double Left,double Right,double Z)
    {
        const double Y=.5*(Right+Left),W=Right-Left;
        const auto Tint=Shade(Z<90. ? OilPaint:Lime,.72+.24*Wear.Next());
        Shell(M,{0.,Y,Z},Axis::Back,W,11.92,6.,.47,Tint,2,.37);
        for (int K=0;K<3+W/37.;++K)
        {
            const double U=Left+W*(.092+.816*Wear.Next()),V=Z+(Wear.Next()-.5)*10.8;
            const double L=(.12+Wear.Next())*std::min(15.,W*.066);
            Pen{M,{-.024-.00072*K,U,V}}.Line(.075+Wear.Next()*.27,
                K%4 ? Shade(Tint,.57+.18*Wear.Next()):Splinter,
                {{-L,0.},{-.41*L,.08},{.21*L,.187},{L,-.046}});
        }
    };
    // В пазах между досками видна тёмная основа, а не небо.
    if (Gap==Opening::Window)
    {
        Stroke(M,{6.21,0.,42.},.61,Width,84.,Bark);
        Stroke(M,{6.21,0.,240.},.61,Width,48.,Bark);
        Stroke(M,{6.21,-Width*.25-67.,150.},.61,Width*.5-134.,132.,Bark);
        Stroke(M,{6.21,Width*.25+52.,150.},.61,Width*.5-104.,132.,Bark);
    }
    else if (Gap==Opening::Door)
    {
        Stroke(M,{6.21,53.,240.},.61,110.,48.,Bark);
        Stroke(M,{6.21,-Width*.25-1.,132.},.61,Width*.5-2.,264.,Bark);
        Stroke(M,{6.21,Width*.25+54.,132.},.61,Width*.5-108.,264.,Bark);
    }
    else Stroke(M,{6.21,0.,132.},.61,Width,264.,Bark);
    for (int J=0;J<22;++J)
    {
        const double Z=J*12.+6.;
        if (Gap==Opening::Door && J<18)
        {
            Board(-Width*.5,-2.,Z);
            Board(108.,Width*.5,Z);
        }
        else if (Gap==Opening::Window && J>=7 && J<18)
        {
            Board(-Width*.5,-134.,Z);
            Board(104.,Width*.5,Z);
        }
        else Board(-Width*.5,Width*.5,Z);
    }
    const auto Skirting=[&](double L,double R)
    {
        const double Y=.5*(L+R);
        Shell(M,{-3.,Y,5.2},Axis::Back,R-L,10.4,3.12,.51,Bark,2,.44);
        Shell(M,{-3.4,Y,10.6},Axis::Back,R-L,2.16,3.6,.83,Ash,3,.53);
    };
    const auto Rail=[&](double L,double R)
    {
        Shell(M,{-2.9,.5*(L+R),84.},Axis::Back,R-L,4.9,3.1,.74,Teal,3,.37);
    };
    if (Gap==Opening::Door)
    {
        Skirting(-Width*.5,-2.);Skirting(108.,Width*.5);
        Rail(-Width*.5,-2.);Rail(108.,Width*.5);
    }
    else
    {
        Skirting(-Width*.5,Width*.5);
        if (Gap==Opening::Window){Rail(-Width*.5,-134.);Rail(104.,Width*.5);}
        else Rail(-Width*.5,Width*.5);
    }
    for (double S:{-1.,1.})
    {
        const double Y=S*(Width*.5-3.7);
        Shell(M,{-6.58,Y,135.},Axis::Back,7.6,249.,6.75,.72,Oak,3,.47);
        for (int J=0;J<14;++J)
            Pen{M,{-6.61,Y+3.1*S,J*16.+24.}}.Line(.27,Splinter,{{0.,-2.},{.19,0.},{0.,3.6}});
    }
    Yaw(M,Start,At,Angle);
}

inline void Sash(Mesh& M)
{
    // Три створки с утопленными штапиками, петлями, форточками и
    // шпингалетами. Вид на путь не перекрыт непрозрачным материалом.
    for (double Z:{84.,216.})
    {
        Shell(M,{-187.,15.,Z},Axis::Back,254.,9.6,11.,.71,Putty,4,.57);
        Shell(M,{-177.,15.,Z},Axis::Back,258.,12.,2.71,.61,Lime,3,.35);
    }
    for (double Y:{-104.,134.})
        Shell(M,{-187.,Y,150.},Axis::Back,11.96,132.,12.71,.68,Lime,3,.37);
    Shell(M,{-174.,15.,78.5},Axis::Top,261.,27.,4.8,1.83,Teal,6,.51);
    Shell(M,{-173.7,15.,82.87},Axis::Top,261.,27.61,1.2,1.87,OilPaint,6,.43);
    Noise Rain{799};
    for (double Y:{-60.,15.,90.})
    {
        for (double S:{-1.,1.})
        {
            const double U=Y+S*34.79;
            Shell(M,{-186.,U,150.},Axis::Back,5.32,126.,9.9,.54,Putty,3,.42);
            Stroke(M,{-183.,U-3.62*S,150.},2.3,2.29,122.,Splinter);
            for (double Z:{103.,196.})
            {
                Stroke(M,{-175.97,U,Z},.44,4.1,7.5,CastIron);
                M.Part({-175.36,U+1.77*S,Z-4.3},Axis::Top,0.,0.,4,
                    {{0.,.56,-61.,Steel},{.44,.74,0.,Trim},{7.92,.73,0.,Steel},{8.47,.56,52.,Trim}});
            }
        }
        for (double Z:{90.,174.,210.})
        {
            Stroke(M,{-183.,Y,Z},3.73,63.42,8.64,Bark);
            Shell(M,{-186.2,Y,Z},Axis::Back,64.37,6.2,9.9,.51,Putty,3,.39);
        }
        const auto Chips=M.Vertices.size();
        for (int J=0;J<24;++J)
        {
            const double Z=91.+114.*Rain.Next(),U=Y+(J%2 ? -1.:1.)*(33.+3.1*Rain.Next());
            Pen{M,{176.04,-U,Z}}.Line(.41+Rain.Next()*.22,J%3 ? Splinter:Ash,{{0.,-2.1},{.34,0.},{.21,2.3}});
        }
        Yaw(M,Chips,{},180.);
        Stroke(M,{-175.79,Y+34.,139.},.51,3.76,9.8,Dull);
        Tube(M,Brass,.84,11,1.64,{{-175.66,Y+34.,139.},{-171.,Y+34.,139.},{-171.,Y+34.,130.}});
        // Ручейки на стекле собираются у нижнего штапика, сохнут полосами.
        const auto Wet=M.Vertices.size();
        for (int J=0;J<36;++J)
        {
            const double U=Y+(Rain.Next()-.5)*60.,H=3.+Rain.Next()*18.;
            const double Z=J%3 ? 94.:176.;
            Pen{M,{181.52,-U,Z}}.Line(.13+.22*Rain.Next(),J%4 ? Finish{0x344b54,.16f,.06f}:Seam,
                {{0.,0.},{.11,H*.54},{.057,H*.81},{.27,H}});
        }
        Yaw(M,Wet,{},180.);
    }
}

inline void Stove(Mesh& M)
{
    // Буржуйка, колосники, петли и задвижка поддувала. Отступ от
    // обшивки защищён листом жести. Огарки видны сквозь щель дверцы.
    const auto Begin=M.Vertices.size();
    Shell(M,{0.,0.,0.},Axis::Top,83.,71.,1.1,2.1,Trim,5,.23);
    Shell(M,{-35.,0.,75.},Axis::Back,77.,148.,1.72,1.5,CastIron,4,.32);
    for (double S:{-1.,1.}) for (double X:{-18.,18.})
    {
        Shell(M,{X,18.*S,1.1},Axis::Top,5.76,6.12,13.1,1.31,Soot,4,.34);
        Shell(M,{X,18.*S,1.1},Axis::Top,7.28,7.59,1.7,.92,Rust,4,.45);
    }
    M.Part({},Axis::Top,18.,17.,8,{{13.,6.,-70.,Soot},{13.7,7.,-21.,CastIron},
        {15.3,7.,0.,CastIron},{16.,6.34,55.,Soot},{16.46,5.47,75.,Rust},
        {68.3,5.47,.0,CastIron},{69.,6.71,-67.,CastIron},{69.56,7.3,-24.,Steel},
        {71.22,7.29,12.,Trim},{71.91,6.62,71.,Soot}});
    for (double Z:{26.,50.})
    {
        const double H=Z<30. ? 11.:25.;
        Shell(M,{22.35,0.,Z},Axis::Back,36.,H+2.7,2.4,1.78,Soot,5,.47);
        Shell(M,{24.65,0.,Z},Axis::Back,33.,H,1.39,1.81,Rust,4,.37);
        Shell(M,{25.92,0.,Z},Axis::Back,31.8,H-1.63,1.22,1.35,CastIron,4,.43);
        for (double D:{-1.,1.})
            M.Part({25.13,-16.9,Z+D*.28*H},Axis::Top,0.,0.,5,
                {{-2.,1.,-40.,Trim},{1.72,1.,0.,Steel},{2.1,.72,45.,Trim}});
        Tube(M,Trim,1.14,12,2.48,{{26.9,12.,Z},{31.,12.,Z},{31.,21.,Z}});
        for (int I=-3;I<=3;++I)
        {
            const double Y=3.4*I-2.;
            Shell(M,{27.,Y,Z},Axis::Back,1.72,H*.59,.42,.82,Soot,4);
            Shell(M,{27.33,Y,Z-H*.13},Axis::Back,1.28,H*.24,.14,.61,I%3 ? Ember:Amber,4);
        }
    }
    for (int K=0;K<5;++K)
    {
        const double Z=71.91+K*39.;
        M.Part({-13.,0.,Z},Axis::Top,0.,0.,10,{{0.,7.4,-44.,Soot},{.3,7.66,-12.,Rust},
            {2.7,7.65,0.,CastIron},{3.16,7.2,56.,CastIron},{39.,7.2,0.,Soot}});
    }
    // Эмалированный чайник с завальцованным ободком и дугой ручки.
    M.Part({8.,4.,71.91},Axis::Top,0.,0.,9,{{0.,7.2,-71.,Soot},{.91,8.4,-30.,Soot},
        {3.,8.82,-7.,Teal},{9.,8.26,12.,OilPaint},{12.,6.3,41.,OilPaint},{12.8,5.,66.,Teal},
        {13.04,5.15,12.,Nickel},{13.48,5.07,62.,Steel},{14.09,4.1,65.,OilPaint},
        {14.57,1.01,84.,OilPaint},{15.88,.87,0.,Bakelite},{16.4,1.78,-41.,Bakelite},{17.,1.7,66.,Bakelite}});
    Tube(M,Trim,.57,12,6.,{{8.,-3.,81.},{8.,-6.,94.},{8.,14.,94.},{8.,11.,81.}});
    Tube(M,Bakelite,1.12,15,.0,{{8.,-.82,94.},{8.,8.82,94.}});
    Tube(M,OilPaint,1.9,18,3.,{{8.,-2.,77.},{8.,-8.,79.},{8.,-10.,85.}});
    Yaw(M,Begin,{-140.,-173.,0.},0.);
}

inline void Fittings(Mesh& M)
{
    // Двухцветная эмалевая табличка на четырёх винтах. Буквы обращены
    // в комнату, читаются с прохода на фоне старой побелки.
    const auto Board=M.Vertices.size();
    Shell(M,{179.94,-181.,165.},Axis::Face,52.,67.,2.15,4.65,CastIron,7,.52);
    Shell(M,{177.83,-181.,165.},Axis::Face,50.8,65.55,.74,4.37,Putty,7,.17);
    Plaque(M,{177.16,-181.,165.},46.63,61.7,.31,3.3,Teal,6);
    const Pen Letter{M,{176.79,-181.,159.6}};
    Letter.Text(U"7",37.,IvoryInk,.027,.181);
    Type(M,{176.79,-181.,187.},U"ПОСТ",7.54,IvoryInk,false);
    for (double S:{-1.,1.}) for (double D:{-1.,1.})
    {
        const double Y=-181.+S*21.63,Z=165.+D*28.67;
        M.Part({176.94,Y,Z},Axis::Face,0.,0.,4,
            {{0.,1.28,-11.,Rust},{.67,1.18,36.,Trim},{1.01,.77,63.,Steel}});
        Pen{M,{175.92,Y,Z}}.Line(.23,Ebony,{{-.6,.29},{.6,-.29}});
    }
    Noise Oxide{797};
    for (int K=0;K<58;++K)
    {
        const double Y=-181.+(K%2 ? 1.:-1.)*(22.51+2.21*Oxide.Next()),Z=140.+51.*Oxide.Next();
        Pen{M,{176.77,Y,Z}}.Line(.21+.56*Oxide.Next(),K%4 ? Rust:Trim,
            {{0.,0.},{.41,-.64},{.53,-1.12}});
    }
    Yaw(M,Board,{},180.);

    // Выключатель старого образца. Под потолком провод зажат керамическими роликами.
    Tube(M,Rubber,.64,10,5.,{{-176.,212.,137.},{-176.,212.,236.},{-176.,229.,236.},
        {-35.,229.,236.},{-35.,229.,193.}});
    Tube(M,Wire,.73,10,4.,{{-176.,212.,236.},{-176.,-229.,236.},
        {237.,-229.,236.},{237.,-229.,146.}});
    for (int K=-5;K<=5;++K)
    {
        M.Part({-180.,K*39.,236.},Axis::Back,0.,0.,5,
            {{0.,2.3,-49.,Putty},{1.37,2.2,18.,Porcelain},{2.44,1.31,63.,Porcelain},
            {4.,1.26,0.,Putty},{4.3,1.74,-51.,Porcelain},{5.17,1.56,57.,Porcelain}});
    }
    M.Part({-180.,212.,135.},Axis::Back,0.,0.,8,
        {{0.,6.,-47.,Oak},{1.74,5.81,28.,Ash},{2.,5.29,69.,Putty},
        {4.91,4.73,28.,Porcelain},{5.68,3.84,63.,Porcelain},{6.03,2.8,84.,Bakelite}});
    Tube(M,Bakelite,1.11,14,.0,{{-174.2,212.,135.},{-171.11,212.,131.}});

    // Подвес с эмалированным козырьком, опаловое стекло за стальной клеткой.
    const auto Lamp=M.Vertices.size();
    Shell(M,{234.98,0.,194.},Axis::Face,14.,24.,4.8,3.32,CastIron,4,.62);
    Tube(M,Trim,1.62,16,4.,{{231.,0.,198.},{213.,0.,198.},{213.,0.,192.}});
    M.Part({213.,0.,198.},Axis::Bottom,0.,0.,10,
        {{2.,3.6,-41.,Soot},{8.,4.35,-12.,CastIron},{9.1,5.29,-39.,Steel},
        {11.7,10.78,-67.,Teal},{12.3,11.08,-9.,Teal},{12.89,11.02,37.,Nickel},
        {13.02,5.74,84.,Porcelain},{14.,5.24,14.,Glow},{21.,5.14,0.,Glow},
        {22.68,4.88,24.,Glow},{24.,4.08,43.,Light},{25.23,2.22,64.,Light},{25.7,.48,87.,Glow}});
    for (double Z:{175.,182.})
        M.Part({213.,0.,Z},Axis::Top,0.,0.,8,
            {{0.,5.41,-54.,Trim},{.31,5.54,0.,Steel},{.59,5.33,64.,Trim}});
    for (int I=0;I<4;++I)
    {
        const auto Guard=M.Vertices.size();
        Tube(M,CastIron,.23,7,4.77,{{0.,-5.72,185.},{0.,-5.72,171.7},{0.,5.72,171.7},{0.,5.72,185.}});
        Yaw(M,Guard,{213.,0.,0.},I*45.);
    }
    Yaw(M,Lamp,{-35.,0.,0.},90.);
}

// Наружные петли в одной системе с полотном. Средняя втулка и её
// карта вращаются, верхняя и нижняя закреплены на правом косяке.
inline void Hinges(Mesh& M,bool Moving)
{
    for (double Z:{24.,103.,180.})
    {
        if (Moving)
        {
            Shell(M,{314.72,95.,Z},Axis::Back,6.6,11.8,.47,.53,CastIron);
            Stroke(M,{315.38,98.14,Z},.56,1.72,4.46,Trim);
            Tube(M,Steel,.86,24,0.,{{316.,99.,Z-2.26},{316.,99.,Z+2.26}});
            for (double H:{Z-3.8,Z+3.8})
                Tube(M,Dull,.48,12,0.,{{315.18,93.34,H},{315.41,93.34,H}});
        }
        else
        {
            Stroke(M,{319.93,99.86,Z},6.1,.48,11.9,CastIron);
            for (double Sign:{-1.,1.})
            {
                const double H=Z+4.07*Sign;
                Stroke(M,{316.8,99.62,H},1.54,.61,3.28,Trim);
                Tube(M,Steel,.87,24,0.,{{316.,99.,H-1.7},{316.,99.,H+1.7}});
                Tube(M,Dull,.48,12,0.,{{321.6,99.31,H},{321.6,99.64,H}});
                Tube(M,Brass,.94,24,0.,{{316.,99.,Z+5.75*Sign},{316.,99.,Z+6.07*Sign}});
            }
        }
    }
}

inline void Leaf(Mesh& M)
{
    // Закрытое положение в см. Сдвиг в систему оси на торце — в конце.
    const auto First=M.Vertices.size();
    Shell(M,{314.8,52.25,102.325},Axis::Face,91.5,203.35,4.86,.49,Oak,4,.18);
    Shell(M,{310.1,52.25,102.4},Axis::Face,91.32,202.96,1.91,.67,Teal,3,.23);
    for (double Z:{52.,153.}) for (double Y:{32.,74.})
    {
        Shell(M,{308.29,Y,Z},Axis::Face,36.,87.,1.85,1.27,OilPaint,3,.51);
        Shell(M,{306.76,Y,Z},Axis::Face,30.,81.,1.6,1.1,Teal,3,.47);
    }
    // На обратной стороне видны штапики и карта петель.
    Shell(M,{314.63,52.25,102.4},Axis::Back,89.6,201.2,.26,.53,Teal);
    for (double Z:{52.,153.})
    {
        Shell(M,{314.86,52.25,Z},Axis::Back,71.,86.,.69,.93,OilPaint);
        Shell(M,{315.51,52.25,Z},Axis::Back,66.,81.,.34,.83,Teal);
    }
    Hinges(M,true);

    // Накладной замок. Латунная розетка остаётся на коробке при нажиме.
    Shell(M,{310.,13.,95.},Axis::Face,13.2,18.,9.,1.54,CastIron,5,.67);
    M.Part({301.06,13.,98.},Axis::Face,0.,0.,10,
        {{0.,2.74,-51.,Dull},{.28,2.74,17.,Brass},{.52,2.51,69.,Brass},
         {.59,2.17,88.,Gilt},{.64,1.72,38.,Brass},{.8,1.63,76.,Dull},{.82,1.47,87.,Soot}});
    for (double Y:{8.14,17.86}) for (double Z:{88.,102.})
    {
        Disk(M,{301.05,Y,Z},.58,.29,Steel,5);
        Pen{M,{300.75,Y,Z}}.Line(.13,Soot,{{-.37,-.16},{.37,.16}});
    }
    Disk(M,{301.04,13.,90.9},1.73,.34,Dull);
    Disk(M,{300.73,13.,91.41},.52,.08,Ebony);
    Stroke(M,{300.66,13.,90.44},.084,.43,1.46,Ebony);
    Stroke(M,{309.6,6.41,95.},6.1,.28,16.2,Trim);
    Stroke(M,{310.2,6.23,98.},2.9,.18,3.17,Brass);
    Yaw(M,First,{-316.,-99.,0.},0.);
}

inline void Handle(Mesh& M)
{
    // Потомок замка. При yaw 90° ось -Y смотрит к двери, +X вдоль хвата.
    Tube(M,Brass,1.37,32,2.97,{{0.,-7.1,0.},{0.,0.,0.},{6.5,0.,0.}});
    Tube(M,Bakelite,1.86,40,0.,{{4.,0.,0.},{14.,0.,0.}});
}

inline void Vestibule(Mesh& M)
{
    // Свободный проём Y=4…100, Z=0…205. Весь порог заподлицо с полом.
    Stroke(M,{318.,1.,102.5},20.,6.,205.,Oak);
    Stroke(M,{318.,104.,102.5},20.,8.,205.,Oak);
    Stroke(M,{318.,53.,210.5},20.,110.,11.,Oak);
    for (double Y:{-.2,104.2})
        Shell(M,{308.13,Y,107.95},Axis::Face,8.16,215.9,1.9,.73,Splinter,3,.31);
    Shell(M,{308.1,52.,210.5},Axis::Face,99.,10.8,2.1,.83,Splinter,3,.36);
    Hinges(M,false);
    Stroke(M,{325.,53.,-1.5},10.,140.,3.,Ash);
    for (int I=0;I<10;++I)
    {
        const double Y=-10.+14.*I;
        Stroke(M,{395.,Y-.05,-1.5},130.,13.9,3.,Shade(Oak,.63+.11*(I%3)));
        Stroke(M,{395.,Y+6.95,-1.5},130.,.1,3.,Bark);
    }

    // Небольшой тамбур с поперечным окном над поручнем.
    for (double Y:{-20.,126.})
    {
        Stroke(M,{394.,Y,112.},140.,7.,224.,Grain);
        Stroke(M,{394.,Y,46.},140.,8.4,92.,Teal);
    }
    Stroke(M,{395.,53.,225.},142.,154.,7.,Bark);
    Stroke(M,{463.,53.,112.},7.,149.,224.,Bark);
    for (int J=-5;J<=5;++J)
        Shell(M,{459.72,53.+13.*J,111.},Axis::Face,12.88,222.,2.63,.55,
              Shade(OilPaint,.44+.07*((J+5)%4)),2,.33);
    Shell(M,{457.31,53.,151.},Axis::Face,111.,88.,5.2,1.22,Oak);
    for (double Y:{19.,53.,87.}) for (double Z:{132.,170.})
        Shell(M,{452.24,Y,Z},Axis::Face,31.,35.,1.18,.73,Finish{0x314766,.27f,.08f});
    Shell(M,{450.,53.,105.},Axis::Top,117.,16.,3.,1.2,Splinter);
    Tube(M,Trim,1.87,16,6.,{{457.4,2.,81.},{444.,2.,81.},{444.,104.,81.},{457.4,104.,81.}});
}

inline void Parka(Mesh& M)
{
    const auto Rack=M.Vertices.size();
    Shell(M,{0.,0.,174.},Axis::Face,133.,14.,4.5,1.1,Oak,4,.48);
    for (int K=-2;K<=2;++K)
    {
        const double Y=K*29.;
        Tube(M,Dull,1.04,11,3.1,{{-4.49,Y,174.},{-12.,Y,174.},{-12.,Y,181.}});
        M.Part({-12.,Y,180.},Axis::Top,0.,0.,5,
            {{0.,1.41,-43.,Brass},{1.,1.6,0.,Brass},{2.4,1.,62.,Brass}});
    }

    constexpr Finish Oilskin{0x17212b,.57f,.017f},Cuff{0x090e14,.89f,.006f};
    const auto ShellTint=[&](double U,double V)
    {
        const double H=.85+.16*std::sin(29.*U-3.*V)+.08*std::cos(91.*U+7.*V);
        return Shade(V<.043 || V>.97 ? Cuff:Oilskin,H);
    };
    // Штормовка висит за петельку. Низ стянут шнуром, рукава
    // заламываются ниже локтей, у ворота ткань собирается к крючку.
    Drapery(M,79,45,[](double U,double V)
    {
        const double A=(1.-U)*2.*Pi;
        const double F=1.-.77*std::pow(V,8),H=26.*F*(.86+.15*std::sin(V*Pi));
        const double D=1.23*std::sin(9.*A+V*5.)+.6*std::sin(17.*A-V*4.3);
        return Point{-14.-(9.+D)*F*std::sin(A),(H+D*F)*std::cos(A),
            94.+84.*V+2.21*std::sin(A*3.+.45)*(1.-V)};
    },ShellTint);
    for (double S:{-1.,1.})
    {
        Drapery(M,34,37,[&](double U,double V)
        {
            const double A=2.*Pi*(1.-U),R=6.98+1.13*V+.56*std::sin(47.*V+3.7*std::cos(A));
            const double Arm=V*V*V;
            return Point{-18.-3.7*std::sin(V*Pi)-R*std::sin(A),S*(25.+1.38*std::sin(3.*V)-11.*Arm)+R*std::cos(A),
                95.+69.*V+S*2.17*std::cos(A)};
        },ShellTint);
        Tube(M,Cuff,.89,8,2.,{{-24.,S*6.,136.},{-25.,S*6.92,146.},{-23.,S*9.,156.}});
        Tube(M,Oilskin,3.8,12,5.,{{-17.,S*14.,159.},{-17.,S*10.,169.},{-15.,S*3.,175.}});
    }
    Shell(M,{-14.,0.,175.},Axis::Top,15.35,10.,3.44,4.2,Cuff,5,1.);
    Tube(M,Trim,.44,9,1.28,{{-24.,0.,95.},{-24.31,0.,126.},{-23.76,0.,149.},{-21.,0.,164.}});
    Shell(M,{-24.,0.,150.},Axis::Face,1.23,3.25,.72,.45,Steel,4);
    Yaw(M,Rack,{-35.,-235.,0.},-90.);
}

inline void Siding(Mesh& M)
{
    // Окно выходит на невысокую насыпь. Ширина колеи между внутренними
    // кромками головок 152 см. Дальний склад и мачта на разных планах.
    constexpr Finish Night{0x0b223d,.97f,.002f},Ballast{0x1b2930,.89f,.012f},
        BlueSteel{0x343f4b,.33f,.73f};
    Drapery(M,3,18,[](double U,double V)
    {
        return Point{-1680.,(1.-2.*U)*2600.,-190.+V*2400.};
    },[&](double,double V){return Shade(Night,.59+1.11*std::exp(-6.*V));});
    Stroke(M,{-877.,0.,-32.},1379.,4460.,48.,Soot);
    Stroke(M,{-868.,0.,-2.},401.,2390.,14.,Ballast);
    Noise Roadbed{79191};
    for (int K=-18;K<=18;++K)
    {
        const double Y=K*57.;
        Stroke(M,{-868.,Y,6.},268.,25.,7.,Shade(CastIron,.49+.37*Roadbed.Next()));
        for (double S:{-1.,1.})
            Stroke(M,{-868.+S*79.75,Y,11.},32.,21.,4.,Soot);
    }
    for (double S:{-1.,1.})
    {
        const double X=-868.+79.75*S;
        Stroke(M,{X,0.,14.},14.8,2389.,2.6,CastIron);
        Stroke(M,{X,0.,21.},1.78,2389.,11.6,BlueSteel);
        Shell(M,{X,0.,26.35},Axis::Top,2389.,7.5,4.81,1.53,Steel,4,.81);
    }
    for (int K=0;K<6;++K)
    {
        const double Y=-1220.+K*441.;
        Stroke(M,{-1400.,Y,101.},442.,402.,214.,Shade(Night,.36));
        Stroke(M,{-1397.,Y,217.},466.,413.,19.,Soot);
        for (int J=-2;J<=2;++J)
        {
            const double U=Y+J*72.;
            Stroke(M,{-1178.,U,141.},7.,59.,86.,Soot);
            Stroke(M,{-1174.,U,141.},2.,51.,79.,(J+K)%4 ? Shade(Night,.73):Shade(Glow,.65));
            Stroke(M,{-1172.7,U,141.},2.,4.,79.,Bakelite);
            Stroke(M,{-1172.,U,158.},3.,53.,5.,Bakelite);
        }
    }
    for (double Y:{-590.,164.})
    {
        M.Part({-547.,Y,-8.},Axis::Top,0.,0.,8,
            {{0.,12.,-29.,Soot},{91.,11.83,.6,Ballast},{91.1,11.8,.6,Bark},{517.,8.81,.6,Bark}});
        for (double Z:{281.,359.})
        {
            Stroke(M,{-538.,Y,Z},8.,137.,9.,CastIron);
            for (double S:{-1.,1.})
                M.Part({-537.,Y+S*57.,Z+4.3},Axis::Top,0.,0.,5,
                    {{0.,2.,0.,Trim},{6.,2.,0.,Steel},{6.4,5.,-78.,Putty},
                    {10.,4.,26.,Putty},{11.,3.,57.,Lime},{12.,4.,-43.,Putty},{14.,2.,64.,Putty}});
        }
    }
    for (double Z:{294.,372.}) for (double S:{-1.,1.})
        Tube(M,Bakelite,.74,7,98.,{{-537.,-590.+S*57.,Z},{-537.,-219.+S*57.,Z-29.},
            {-537.,164.+S*57.,Z},{-537.,604.+S*57.,Z-32.},{-537.,1044.+S*57.,Z}});
    // Маневровый светофор со ступенями обслуживания и защитными козырьками.
    const auto Mast=M.Vertices.size();
    M.Part({},Axis::Top,0.,0.,9,{{-8.,18.,-41.,Ballast},{17.,15.,11.,Ballast},
        {22.,10.,52.,BlueSteel},{27.,8.1,14.,CastIron},{255.,7.,.61,Steel}});
    Shell(M,{6.,0.,213.},Axis::Back,50.,117.,7.,22.4,Soot,7,1.3);
    for (int J=0;J<3;++J)
    {
        const double Z=178.+J*35.;
        const auto Lens=J ? Glass:Finish{0xff1e06,.19f,.01f};
        M.Part({12.78,0.,Z},Axis::Back,0.,0.,8,
            {{0.,15.,-41.,CastIron},{4.,14.2,23.,Trim},{5.,12.,67.,Soot},
            {5.5,10.,42.,Lens},{7.73,6.5,73.,Lens},{8.5,2.,87.,Lens}});
        Drapery(M,19,3,[&](double U,double V)
        {
            const double A=U*Pi;
            return Point{13.+V*(9.+21.*std::sin(A)),16.*std::cos(A),Z+16.*std::sin(A)};
        },[](double,double){return CastIron;});
    }
    for (double Y:{-16.,16.}) Tube(M,Trim,1.46,9,6.,{{-24.,Y,0.},{-24.,Y,251.},{-4.,Y,251.}});
    for (int I=1;I<=8;++I) Tube(M,BlueSteel,1.37,7,0.,{{-24.,-16.,I*29.},{-24.,16.,I*29.}});
    Yaw(M,Mast,{-623.,-126.,-2.},62.);
}

inline void Cabin(Mesh& M)
{
    Floor(M);
    Lining(M,{-180.,0.,0.},470.,180.,Opening::Window);
    Lining(M,{320.,0.,0.},470.,0.,Opening::Door);
    Vestibule(M);
    Lining(M,{70.,235.,0.},500.,90.);
    Lining(M,{70.,-235.,0.},500.,-90.);
    Sash(M);
    Stove(M);
    Fittings(M);
    Parka(M);
    Siding(M);
}
}

inline Mesh Piece(const Take&,int I)
{
    using namespace Detail;
    Mesh M;
    switch (I)
    {
    case Room:Cabin(M);break;
    case Cot:Daybed(M);break;
    case DoorLeaf:Leaf(M);break;
    case Lever:Handle(M);break;
    case Ticket:case TearOff:Admit(M,I==TearOff);break;
    default:break;
    }
    return M;
}
}
