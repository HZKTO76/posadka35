// Седан 1118. Верхняя кромка каждого бампера проходит по реальным
// нижним границам оптики, решётки и кузовных панелей.
#pragma once
#include "P35KalinaPanels.h"
#include "P35KalinaDetail.h"
#include "P35KalinaTail.h"

namespace PosadkaBake::KalinaBumpers
{
using namespace KalinaPanels;

inline void Badge(FRefinedSection& M,int F,double X,double Z)
{
    Box(M,{X,0.,Z},{.65,6.43,2.47},Nickel,.92);
    Box(M,{X+.32*F,0.,Z},{.51,5.93,2.07},Satin,.94);
    Bead(M,24,[&](double U)
    {
        return V3{X+.89*F,3.51-5.89*U,Z+1.41*std::cos(4.47*U)};
    },.25,Nickel);
    Box(M,{X+.8*F,.29,Z+.24},{.2,.28,1.61},Pearl);
    Bead(M,60,[&](double U)
    {
        const double A=U*2.*std::numbers::pi;
        return V3{X+.42*F,6.16*std::cos(A),Z+2.32*std::sin(A)};
    },.184,KalinaDetail::Chrome);
}
inline void Plate(int F,FRefinedSection& Trim,FRefinedSection& Number)
{
    const double Z=F>0 ? 45.8 : 73.2,X=F>0 ? 202. : -196.63;
    Box(Trim,{X-1.21*F,0.,Z},{1.15,27.11,6.27},Satin,.15);
    Grid(Number,16,4,[&](double U,double V)
    {
        return Paint({X,F*(26.-52.*U),Z+5.6-11.2*V},U,V);
    });
    for (int S:{-1,1})
    {
        Box(Trim,{X+.08*F,S*22.5,Z},{.14,.49,.49},Rubber,.95);
        Box(Trim,{X+.21*F,S*22.5,Z},{.12,.356,.356},Nickel,.94);
        Box(Trim,{X+.32*F,S*22.5,Z},{.04,.24,.046},Seal);
    }
    if (F<0)
    {
        Box(Trim,{-197.97,0.,82.24},{1.47,33.7,2.69},Felt,.55);
        Box(Trim,{-199.32,0.,82.29},{.48,1.57,1.57},Satin,.91);
        Box(Trim,{-199.74,0.,82.29},{.18,.85,.85},Nickel,.91);
        Box(Trim,{-199.91,0.,82.29},{.08,.53,.12},Rubber);
        Badge(Trim,-1,-197.86,89.05);
        KalinaDetail::Script(Trim);
        for (int S:{-1,1})
        {
            Box(Trim,{-198.,S*16.,79.96},{.86,3.67,.39},Satin,.5);
            Box(Trim,{-198.,S*16.,79.74},{.71,3.16,.26},Pearl,.52);
        }
    }
}
inline void Radiator(int Style,FRefinedSection& Trim)
{
    Grid(Trim,56,16,[](double U,double V)
    {
        auto P=Grille(2.*U-1.,V);P.X-=.57;
        return Metal(P,Seal);
    });
    for (int I=0;I<=4;++I)
        Bead(Trim,56,[&](double U)
        {
            auto P=Grille(2.*U-1.,.034+.233*I);P.X+=.12;
            return P;
        },Style==2 ? .21 : .41,Style==1 || (Style==0 && I==2) ? Nickel : Satin);
    if (Style==2) for (int I=-28;I<=28;++I)
        Bead(Trim,6,[&](double V){return Grille(I/29.,V);},.154,Felt);
    else Badge(Trim,1,197.69,61.05);
}
inline void RearLamp(int S,FRefinedSection& Trim,FRefinedSection& Stop,FRefinedSection& Cover)
{
    KalinaTail::Build(S,Trim,Stop,Cover);
}
inline V3 Top(int F,int S,double U)
{
    if (F>0)
    {
        if (U<.4) return Grille(S*U/.4,0.);
        if (U<.8) return Lamp(S,(U-.4)/.4,0.);
    }
    else
    {
        if (U<.56) return Boot(S*U/.56,0.);
        if (U<.8) return KalinaPanels::Tail(S,(U-.56)/.24,0.);
    }
    return Corner(S,F>0,(U-.8)/.2);
}
inline V3 Surface(int F,int S,int Style,double U,double V)
{
    auto P=Top(F,S,U);
    const double W=1.-Step(.76,1.,U),A=std::abs(P.Y);
    const double Base=Style==0 ? 19.6 : Style==1 ? 16.8 : 15.5;
    const double Z=std::lerp(Base+.004*A*A*.11,P.Z-.34,V);
    const double C=1.-Step(0.,.49,V),D=Step(.72,1.,V),L=Step(.4,.93,U);
    const double Lip=Style ? 1.36*(1.-Step(0.,.15,V)) : 0.;
    P.X+=F*W*((F>0 ? 4.13 : 2.44)*(1.-D)-(6.12+2.*L)*C+Lip);
    P.Y+=S*(L*(1.-D)*((F>0 ? 2.25 : 1.16)-3.6*C)+Lip*L);
    // Перелом у нижней полки и закруглённая верхняя кромка под крышкой.
    if (F<0)
    {
        const double Return=1.-Step(.18,.306,V);
        const double Roll=Step(.941,1.,V);
        const double Inset=1.84*Return+.55*Roll+.49*std::exp(-std::pow((V-.23)/.027,2.));
        P.X+=Inset*W;
        P.Y-=S*L*Inset*(1.-Step(.76,.83,U));
    }
    P.Z=Z;
    if (U>.8)
    {
        // Возврат к арке с общей касательной вдоль борта.
        const double T=(U-.8)*5.;
        const double E=std::lerp(F>0 ? 76. : 78.9,std::abs(WingEnd(S,F>0,Z).Y),1.-std::pow(1.-T,2.));
        P.Y=std::lerp(P.Y,S*E,Step(.8,.94,U)*(1.-Step(.73,1.,V)));
    }
    return P;
}
// Наносим вставки на изогнутую поверхность. Второй параметр задаёт
// высоту в сантиметрах, поэтому левые и правые приборы соосны.
inline V3 Face(int F,int S,int Style,double U,double Z,double D)
{
    const double B=Surface(F,S,Style,U,0.).Z;
    auto P=Surface(F,S,Style,U,(Z-B)/(Top(F,S,U).Z-.34-B));
    P.X+=F*D;
    return P;
}
inline void Fog(int S,int Style,FRefinedSection& Trim,FRefinedSection& Light)
{
    const auto At=[&](double Y,double Z,double D)
    {
        auto P=Face(1,S,Style,.687+Y/116.,33.+Z,.72*D);
        P.Y+=S*.64*D;
        return P;
    };
    Grid(Trim,22,13,[&](double U,double V)
    {
        const double W=2.*V-1.;
        return Metal(At((U-.5)*(Style==2 ? 21. : 16.)*(1.-.21*std::pow(W,6.)),W*5.86,.18),Satin);
    },S<0);
    for (int I=0;I<=2;++I) Bead(Trim,48,[&](double U)
    {
        const double A=U*2.*std::numbers::pi,R=4.32-.42*I;
        return At(R*std::cos(A),R*std::sin(A),.46+.15*I);
    },.29,I==1 && Style!=2 ? Nickel : Seal);
    // Линза ПТФ со штампованными дорожками и бликующей кромкой.
    for (int I=-5;I<=5;++I)
        Bead(Trim,12,[&](double U)
        {
            const double Y=I*.53;
            const double Z=(2.*U-1.)*std::sqrt(10.1-Y*Y);
            return At(Y,Z,1.24-.58*(Y*Y+Z*Z)/12.53);
        },.041,Nickel);
    Grid(Light,48,10,[&](double U,double V)
    {
        const double A=U*2.*std::numbers::pi,R=3.54-.999*3.54*V;
        return Metal(At(R*std::cos(A),R*std::sin(A),.61+.58*V*(2.-V)),Pearl);
    },S<0);
}
inline void Build(int F,int Style,FRefinedSection& Skin,FRefinedSection& Trim,
                  FRefinedSection& Light,FRefinedSection& Number)
{
    if (F>0) Plate(1,Trim,Number);
    for (int S:{-1,1})
    {
        Grid(Skin,150,52,[&](double U,double V)
        {
            return Paint(Surface(F,S,Style,U,V),U,V);
        },S!=F);
        // Заворот пластика на нижней кромке бампера с матовой подложкой.
        Grid(Trim,150,5,[&](double U,double V)
        {
            auto P=Surface(F,S,Style,U,0.);
            P.X-=F*4.2*V*(1.-Step(.65,1.,U));
            P.Y-=S*V*4.1*Step(.42,1.,U);
            P.Z+=1.46*V*V;
            return Metal(P,Rubber);
        },F==S);
        Bead(Trim,150,[&](double U){return Surface(F,S,Style,U,1.);},.21,Seal);
        if (Style==2)
            Grid(Trim,100,5,[&](double U,double V)
            {
                auto P=Surface(F,S,Style,U,0.);
                P.Z+=V*2.42; P.X+=F*(1.-U)*.61; P.Y+=S*U*.34;
                return Metal(P,Satin);
            },S!=F);
        if (F>0)
        {
            Fog(S,Style,Trim,Light);
            const auto Slat=[&](double U,double V,double D)
            {
                const double Z=std::lerp(Style ? 21.02 : 25.31,Style==2 ? 38.61 : 36.98,V);
                return Face(F,S,Style,U*((Style==0 ? .43 : .5)+.056*V),Z,D);
            };
            Grid(Trim,48,20,[&](double U,double V){return Metal(Slat(U,V,.19),Seal);},S<0);
            for (int K=0;K<=4;++K) Bead(Trim,48,[&](double U)
            {
                return Slat(U,K*.25,.46);
            },.314,Style==1 && K==4 ? Nickel : Satin);
            if (Style==2) for (int I=1;I<26;++I)
                Bead(Trim,16,[&](double V){return Slat(I/26.,V,.32);},.17,Felt);
        }
        else if (Style==1)
        {
            Grid(Trim,32,12,[&](double U,double V)
            {
                const double T=V*2.-1.;
                const auto P=Face(F,S,Style,.596+(U-.5)*.117*(1.-.135*std::pow(T,6.)),36.+1.7*T,.29);
                return Metal(P,U<.04 || U>.96 || std::abs(T)>.91 ? Claret : Red);
            },S>0);
        }
        else if (Style==2)
        {
            Grid(Trim,48,10,[&](double U,double V)
            {
                return Metal(Face(F,S,Style,U*(.65-.05*V),18.+V*14.,.32),Satin);
            },S>0);
            for (int I=1;I<5;++I)
                Bead(Trim,15,[&](double V){return Face(F,S,Style,I*.116,19.+V*7.,.89);},.7,Felt);
        }
    }
}
}
