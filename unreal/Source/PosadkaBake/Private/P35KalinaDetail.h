// Мелкие штампованные и навесные детали 11183. Все координаты в см.
// Лючок следует поверхности крыла, шильдики — кривизне съёмной крышки.
#pragma once
#include "P35KalinaPanels.h"

namespace PosadkaBake::KalinaDetail
{
using namespace KalinaPanels;
constexpr Finish Chrome{0xced0ce,.145f,.94f},Gunmetal{0x313131,.43f,.78f};

inline void Filler(FRefinedSection& Skin,FRefinedSection& Trim)
{
    constexpr double X=-135.,Z=85.2;
    const FactoryDetails::Patch Sheet(Skin,1,X,Z);
    const auto Spot=[&](double U,double R,double D)
    {
        const double A=2.*std::numbers::pi*U;
        const double H=X+7.51*R*std::cos(A),V=Z+6.91*R*std::sin(A);
        return V3{H,Sheet.Skin(H,V)+D,V};
    };
    Bead(Trim,72,[&](double U){return Spot(U,1.,.04);},.163,Seal);
    Grid(Skin,72,12,[&](double U,double V)
    {
        const double R=.005+.974*V;
        return Paint(Spot(U,R,.15+.143*(1.-R*R)-.121*Step(.89,.98,R)),U,V);
    });
    Bead(Trim,14,[&](double U){return Spot(.48+.04*U,.984,.105);},.106,Rubber);
}

inline void TailPipe(FRefinedSection& Trim)
{
    // Глушитель остаётся на кузове при отрыве бампера.
    // Задняя ниша пола, карманы за арками и экран над выпуском.
    Box(Trim,{-144.,0.,29.},{39.7,48.,9.58},Rubber,.34);
    Box(Trim,{-159.,0.,25.},{31.06,34.,6.93},Satin,.83);
    Box(Trim,{-164.,-49.,27.6},{17.56,15.7,1.16},Nickel,.46);
    for (int S:{-1,1})
    {
        Box(Trim,{-172.,S*49.,40.},{13.8,17.3,12.7},Rubber,.38);
        Box(Trim,{-159.,S*62.,35.},{3.29,13.6,11.8},Seal,.42);
    }
    const auto Pipe=[](double U,double V,double R)
    {
        const double A=2.*std::numbers::pi*U;
        return V3{-193.24+V*22.24,-53.+R*std::cos(A),16.65+R*std::sin(A)+1.8*V};
    };
    for (int I:{0,1})
        Grid(Trim,48,6,[&](double U,double V)
        {
            return Metal(Pipe(U,V,I ? 2.19 : 2.48),I ? Seal : Gunmetal);
        },I!=0);
    Bead(Trim,48,[&](double U){return Pipe(U,0.,2.335);},.157,Nickel);
    Box(Trim,{-188.,-53.,17.07},{.28,2.28,2.28},Seal,.96);
    Box(Trim,{-167.,-53.,20.1},{11.73,9.,5.04},Gunmetal,.6);
    for (double X:{-174.,-161.})
        Bead(Trim,38,[&](double U)
        {
            const double A=2.*std::numbers::pi*U;
            return V3{X,-53.+9.12*Power(std::cos(A),.65),20.1+5.14*Power(std::sin(A),.65)};
        },.36,Nickel);
    // Петля на задней поперечине с утопленными в лонжерон ушами.
    Bead(Trim,48,[](double U)
    {
        const double A=-.32+U*(std::numbers::pi+.64);
        return V3{-187.+.81*std::sin(A),47.2-3.*std::cos(A),21.-3.67*std::sin(A)};
    },.58,Gunmetal);
}

inline void Script(FRefinedSection& Trim)
{
    // Два накладных шильдика на крышке. Считаем посадочное место для
    // каждого штриха, чтобы основание не парило на выпуклой панели.
    const auto Glyph=[&](char C,double Y)
    {
        const auto Line=[&](double A,double B,double H,double K)
        {
            const auto At=[&](double U,double D)
            {
                const double W=Y+1.68*std::lerp(A,H,U);
                const double Z=87.52+1.97*std::lerp(B,K,U)-.006*(std::abs(W)-46.);
                const double V=(Z-60.4-.2)/36.2;
                const double T=W/(KalinaPanels::Tail(1,0.,V).Y-.27);
                return V3{Boot(T,V).X-D,W,Z};
            };
            Bead(Trim,3,[&](double U){return At(U,.103);},.212,Satin);
            Bead(Trim,3,[&](double U){return At(U,.267);},.157,Chrome);
        };
        switch (C)
        {
        case 'A': Line(0.,0.,.48,1.); Line(.48,1.,1.,0.); Line(.16,.34,.83,.34); break;
        case 'D': Line(0.,0.,0.,1.); Line(0.,1.,.7,1.); Line(.7,1.,1.,.77);
                  Line(1.,.77,1.,.23); Line(1.,.23,.7,0.); Line(.7,0.,0.,0.); break;
        case 'I': Line(.5,0.,.5,1.); break;
        case 'K': Line(0.,0.,0.,1.); Line(0.,.43,1.,1.); Line(.32,.6,1.,0.); break;
        case 'L': Line(0.,0.,0.,1.); Line(0.,0.,1.,0.); break;
        case 'N': Line(0.,0.,0.,1.); Line(0.,1.,1.,0.); Line(1.,0.,1.,1.); break;
        }
    };
    double Y=-52.5;
    for (char C:{'L','A','D','A'}) { Glyph(C,Y); Y+=2.39; }
    Y=39.7;
    for (char C:{'K','A','L','I','N','A'}) { Glyph(C,Y); Y+=C=='I' || C=='L' ? 1.86 : 2.32; }
}

inline void DoorStrip(int S,int I,FRefinedSection& Skin)
{
    Grid(Skin,48,12,[&](double U,double V)
    {
        const double T=2.*V-1.,Z=52.+2.12*T;
        const double R=(I==0 ? 3. : 1.4)+.84*std::pow(T,6.);
        const double X=std::lerp(Cut(I+1,Z)+R,Cut(I,Z)-R,U);
        const double D=.08+.73*(1.-std::pow(T,8.))*Step(0.,.054,U)*(1.-Step(.94,1.,U));
        return Paint(Side(S,X,Z-.041*X,D),U,V);
    },S>0);
}
}
