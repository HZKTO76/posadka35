// №66 «Старые счёты». Размеры в см UE. В старом боксе Антона
// от предметов главы №49 остаются только стационарные и сам верстак.
#pragma once
#include "PosadkaScoreProps.h"
#include "PosadkaContractSet.h"

namespace PosadkaScore::Set
{
using PosadkaStory::Handset::Mesh;
namespace Detail
{
using namespace PosadkaStarlet::Room::Craft;
using PosadkaStory::Handset::Point;
using PosadkaContract::Set::Detail::Type;
using PosadkaDuet::Set::Detail::Drapery;
using PosadkaDuet::Set::Detail::Shade;
constexpr Finish Coat{0x10242a,.41f,.37f},Oxide{0x612b10,.76f,.23f},
    ScaleBlue{0x2b3549,.27f,.68f},Silver{0x807b72,.26f,.83f},Pit{0x020201,.93f,.022f},
    Paint{0xc53805,.32f,.13f},Cream{0xeee2bf,.48f,.004f},Red{0x930605,.41f,.015f};

// У проушины стальная обойма и резиновая вставка со сквозным
// каналом. Профиль можно продолжать с наружной стенки на внутреннюю.
struct Edge {double R,H;Finish F;};
inline void Ring(Mesh& M,Point P,std::initializer_list<Edge> Profile,int N=52)
{
    for (auto B=Profile.begin()+1;B!=Profile.end();++B)
    {
        const auto A=B[-1];
        Drapery(M,N,1,[=](double U,double V)
        {
            const double R=std::lerp(A.R,B->R,V),T=-2.*Pi*U;
            return Plus(P,{R*std::cos(T),R*std::sin(T),std::lerp(A.H,B->H,V)});
        },[&](double U,double){return Shade(B->F,.95+.05*std::cos(44.*U+P.Y));});
    }
}
inline void Bush(Mesh& M,Point P,double R)
{
    Ring(M,P,{{R-.16,.38,Wire},{R,.63,Trim},{R,4.58,Coat},{R-.08,4.73,Steel},
        {R-.19,4.79,Nickel},{R-.52,4.79,Trim},{R-.59,4.67,Steel},{R-.59,.38,Wire},{R-.16,.38,Trim}});
    Ring(M,P,{{R-.58,.47,Wire},{R-.58,4.41,Rubber},{R-.67,4.63,Ebony},
        {R-.94,4.71,Rubber},{R-1.05,4.55,Rubber},{1.47,4.39,Felt},{1.31,4.72,Ebony},
        {1.22,4.79,Rubber},{1.22,.47,Felt},{R-.58,.47,Rubber}});
    Ring(M,P,{{1.13,0.,Steel},{1.22,.12,Trim},{1.22,5.16,Steel},{1.14,5.28,Nickel},
        {.81,5.28,Steel},{.72,5.16,Nickel},{.72,0.,Wire},{1.13,0.,Trim}});
    for (int J=0;J<10;++J)
    {
        const double T=J*Pi*.2;
        const Point G{std::cos(T),std::sin(T),0.};
        Tube(M,Bakelite,.047,6,0.,{Plus(P,Plus(Scale(G,1.52),{0.,0.,4.42})),
            Plus(P,Plus(Scale(G,R-1.11),{0.,0.,4.57}))});
    }
}

// Сечение поковки. Удар прогнул рычаг и немного скрутил середину.
// Шаг граней у шва в 12 раз меньше, чем у посадочных мест.
inline double Bend(double Y){return .113*Y+.322*(std::sqrt(2.25+Y*Y)-1.5);}
inline double SeamAt(double X){return .19*X+.046*std::sin(3.7*X)+.023*std::cos(9.*X);}
inline Point Skin(double Y,double T,double Offset=0.)
{
    const double C=std::cos(T),S=std::sin(T);
    const double R=1./std::pow(C*C*C*C+S*S*S*S,.25);
    const double W=std::abs(Y)*.046;
    const double X=S*R*(3.46-.66*W+W*W*W);
    const double F=std::exp(-.014*Y*Y);
    const double Z=C*R*(1.72-.34*W)+.096*X*F;
    const double Dist=Y-SeamAt(X);
    const double Edge=std::exp(-1.83*Dist*Dist);
    const double Pool=std::max(0.,1.-4.1*Dist*Dist);
    const double Bead=Pool*(.31+.052*std::sin(20.*X+18.*Dist*Dist+.39*std::sin(6.*X)));
    const double Rise=Offset+Edge*(.042+.012*std::sin(X*18.+Y*9.))+.013*std::sin(5.*Y+9.*X)
        +Bead+.127*std::exp(-13.*(std::abs(X)-2.75)*(std::abs(X)-2.75));
    return {Bend(Y)+X+S*Rise,Y,2.54+.73*F+Z+C*Rise};
}
inline Mesh Link()
{
    Mesh M;
    for (double S:{-1.,1.}) Bush(M,{Bend(21.*S),21.*S,0.},S<0 ? 3.47:3.86);
    const auto AxisY=[](double U)
    {
        const double B=U*2.-1.;
        return 2.41*B+16.23*B*B*B*B*B;
    };
    Noise G{662};
    Drapery(M,140,216,[&](double U,double V){return Skin(AxisY(U),2.*Pi*(V-.5));},
        [&](double U,double V)
        {
            const auto P=Skin(AxisY(U),2.*Pi*(V-.5));
            const double X=P.X-Bend(P.Y);
            const double D=std::abs(P.Y-SeamAt(X))+.062*std::sin(X*14.41)+.093*G.Next();
            const double Q=std::sin(6.*X+4.*P.Y)+.53*std::cos(5.7*P.Y-8.5*X)+.21*std::sin(47.*X);
            const Finish F=D<.46 ? Silver:D<.58 ? Wire:D<.81 ? ScaleBlue:D<1.13+.11*Q ? Patina:
                D<1.42+.15*Q ? Trim:Q>1.35 && std::abs(X)>2.1 ? Oxide:Coat;
            return Shade(F,.68+.41*G.Next()+.148*Q);
        });
    // Брызги металла на ещё не остывшем покрытии.
    for (int I=0;I<76;++I)
    {
        const double T=1.41*(G.Next()-.5),D=.68+G.Next()*1.63;
        const double Y=(I%2 ? D:-D)+.64*T,R=.021+.075*std::pow(G.Next(),3.);
        const auto P=Skin(Y,T,-R*.46);
        M.Part(P,Axis::Top,0.,0.,3,{{0.,R,-31.,Wire},{R*.84,R*.86,28.,Steel},{R*1.25,R*.43,67.,Trim}});
    }
    return M;
}

// Отрыв краски с неровной светлой кромкой и тёмной расщелиной.
// Каждый разветвляющийся след повторяет скрученное сечение рычага.
inline Mesh Crack()
{
    Mesh M;
    const auto Split=[](double T)
    {
        return SeamAt(3.46*std::sin(T))+.81+.075*std::sin(19.*T)+.046*std::sin(55.*T)+.025*std::sin(119.*T);
    };
    for (int B=0;B<3;++B)
        Drapery(M,6,B ? 79:321,[=](double U,double V)
        {
            const double T=B==0 ? -.94+1.78*V:B==1 ? -.25+.23*V:.16+.35*V;
            const double Y=Split(T)+(B==0 ? 0.:V*(B==1 ? .77:1.17));
            const double A=2.*U-1.,K=(B ? .054:.135)*(.18+std::sin(Pi*V));
            return Skin(Y+A*K*(1.+.27*std::sin(83.*T)),T,.039+.024*std::sin(std::abs(A)*Pi));
        },[](double U,double){return U>.74 ? Silver:U<.28 ? Oxide:Pit;});
    return M;
}

// Ламинированный номер. Выгоревший кант, шахматная полоса, царапины
// поверх печати. На латунном люверсе остался оторванный конец шнура.
inline Mesh Number()
{
    Mesh M;
    Shell(M,{},Axis::Top,16.52,9.64,.14,.53,Maroon,7);
    Shell(M,{0.,0.,.125},Axis::Top,16.31,9.43,.034,.44,Cream,6);
    Shell(M,{0.,0.,.158},Axis::Top,16.04,9.16,.031,.37,Red,5);
    const Pen Draw{M,{0.,0.,.196},true};
    for (double X:{-2.37,2.12}) Draw.Line(.056,Cream,{{-7.6,X},{-.19,X}});
    Type(M,{3.11,-3.78,.202},U"СХОДКА",1.11,Cream);
    Type(M,{.06,-3.84,.202},U"УЧАСТНИК",.93,Cream);
    Type(M,{-3.21,-3.81,.202},U"ХАРОВСК",.68,Cream);
    Pen{M,{-.16,3.69,.204},true}.Text(U"17",4.31,Cream,.165,.192);
    for (double Sign:{-1.,1.}) for (int I=0;I<12;++I)
    {
        const double X=Sign*(3.31+(I%2 ? .36:0.));
        Stroke(M,{X,1.81+I*.45,.195},.36,.45,.012,I%4==0 ? Paper:Cream);
    }
    const Point At{3.71,.07,.184};
    Ring(M,At,{{.44,0.,Dull},{.44,.048,Brass},{.38,.093,Gilt},{.25,.093,Brass},
        {.201,.044,Gilt},{.201,0.,Dull},{.44,0.,Brass}},28);
    Shell(M,At,Axis::Top,.39,.39,.035,.195,Pit);
    for (double S:{-1.,1.})
    {
        Tube(M,Wire,.094,9,.17,{{3.71,.07+S*.083,.19},{3.77,.07+S*.083,.51},
            {4.52,.13+S*.141,.41},{5.28,.41+S*.13,.14},{6.44,.71+S*.09,.112}});
        for (int I=0;I<6;++I) Tube(M,I%3 ? Panel:Steel,.018,5,.04,{{6.39,.71+S*.09,.112},
            {6.62,.69+S*.041*I,.053},{6.81+.062*I,.81+S*.053*I,.079}});
    }
    Noise G{17};
    for (int I=0;I<132;++I)
    {
        const double X=4.47*(2.*G.Next()-1.),Y=7.65*(2.*G.Next()-1.);
        const double K=1.-std::abs(Y)*.123;
        Draw.Line(.013+.042*G.Next(),I%4 ? Maroon:Paper,{{Y,X},{Y+(.05+.76*G.Next())*K,X+.076}});
    }
    return M;
}

// Аккумуляторная переноска. Сменная колба за проволочной корзиной,
// два опорных обода дают лампе лежать на столе, не катясь по колбе.
inline Mesh Lantern()
{
    Mesh M;
    M.Part({},Axis::Back,0.,0.,12,{{-11.44,3.95,-70.,Wire},{-11.22,4.25,-29.,Bakelite},
        {-10.13,4.25,15.,Bakelite},{-9.86,4.09,65.,Lip},{-9.56,2.67,48.,Paint},
        {-8.96,2.61,15.,Paint},
        {-5.2,2.24,0.,Rubber},{5.74,2.14,0.,Rubber},{6.01,2.45,-19.,Paint},
        {6.19,3.41,-49.,Paint},{6.47,3.69,-16.,Paint},{8.11,3.69,2.,Paint},
        {8.42,3.52,45.,Paint},{8.58,3.12,67.,Wire},{10.,2.23,31.,Wire}});
    for (int I=0;I<23;++I)
    {
        const double X=I*.61-8.47,R=(I<6 ? 2.86-.018*I:2.28-.004*I);
        M.Part({},Axis::Back,0.,0.,7,{{X,R-.18,-61.,Ebony},{X+.094,R,0.,Bakelite},
            {X+.34,R,0.,Bakelite},{X+.42,R-.14,59.,Ebony}});
    }
    Shell(M,{7.19,0.,3.36},Axis::Top,2.31,1.77,.38,.58,Wire);
    Shell(M,{7.19,0.,3.71},Axis::Top,1.83,1.27,.43,.41,Record);
    Stroke(M,{7.18,0.,4.147},.49,.086,.018,Porcelain);
    M.Part({},Axis::Back,0.,0.,12,{{9.78,2.16,-16.,Nickel},{12.91,1.72,0.,Steel},
        {13.53,1.62,-9.,Porcelain},{14.96,1.76,-12.,Cream},{16.03,2.16,-23.,Light},
        {17.17,2.59,-14.,Light},{18.65,2.78,0.,Light},{19.76,2.64,17.,Light},
        {20.79,2.11,39.,Light},{21.51,1.13,62.,Light},{21.71,.42,81.,Light}});
    for (int J=0;J<7;++J)
    {
        const double X=10.07+.402*J;
        M.Part({},Axis::Back,0.,0.,7,{{X,1.73,-30.,Wire},{X+.11,2.16-.046*J,-5.,Trim},
            {X+.22,2.12-.046*J,49.,Nickel}});
    }
    for (int J=0;J<12;++J)
    {
        const double T=(J+.5)*Pi/6.;
        const auto A=[=](double X,double R){return Point{X,R*std::sin(T),R*std::cos(T)};};
        Tube(M,J%3 ? Steel:Trim,.105,8,.71,{A(7.84,3.55),A(8.69,4.),A(21.91,4.),
            A(22.91,3.58),A(23.66,2.49),A(23.79,1.33)});
    }
    for (double X:{9.,15.86,21.78})
        Drapery(M,52,10,[=](double U,double V)
        {
            const double T=2.*Pi*U,A=2.*Pi*V,R=4.121+.129*std::cos(A);
            return Point{X+.129*std::sin(A),R*std::sin(T),R*std::cos(T)};
        },[](double,double){return Steel;});
    M.Part({},Axis::Back,0.,0.,8,{{23.48,1.69,-40.,Wire},{23.67,1.88,0.,Paint},
        {24.19,1.78,38.,Paint},{24.45,.64,71.,Trim}});
    Tube(M,Steel,.24,12,.73,{{24.,0.,0.},{25.46,0.,0.},{26.33,-1.09,0.},{27.6,-1.7,0.},
        {28.91,-1.45,0.},{29.87,-.58,0.},{29.97,.71,0.},{29.29,1.61,0.},{28.38,1.91,0.}});
    return M;
}
inline Mesh Handset()
{
    auto M=PosadkaStory::Handset::Build();
    for (auto& V:M.Vertices) for (auto* P:{V.Position,V.Normal})
    {
        const float X=P[0],Y=P[1];
        P[0]=Y;P[1]=-P[2];P[2]=-X;
    }
    return M;
}
inline Mesh Call()
{
    Mesh M;
    constexpr Finish Mint{0x26bd91,.38f,.02f};
    Type(M,{1.94,0.,.431},U"ЦАРЁВ",1.21,Cream);
    Type(M,{.29,0.,.431},U"НА ЛИНИИ",.56,Mint);
    for (int I=0;I<25;++I)
        Stroke(M,{-1.19,(I-12)*.217,.431},.08+.83*std::abs(std::sin(I*2.38)*std::sin(I*.47)),.061,.012,Mint);
    Shell(M,{-4.46,0.,.421},Axis::Top,2.18,2.18,.03,1.09,Scarlet,8);
    Pen{M,{-4.46,0.,.457},true}.Line(.18,Cream,{{-.62,-.12},{-.49,.13},{-.21,.231},{.21,.231},{.49,.13},{.62,-.12}});
    return M;
}
}

inline Mesh Piece(const Take&,int I)
{
    switch (I)
    {
    case Garage:return PosadkaContract::Set::Room();
    case DeskTop:return PosadkaContract::Set::Table();
    case Arm:return Detail::Link();
    case Pass:return Detail::Number();
    case Fracture:return Detail::Crack();
    case Cage:return Detail::Lantern();
    case Mobile:return Detail::Handset();
    case Line:return Detail::Call();
    default:return {};
    }
}
}
