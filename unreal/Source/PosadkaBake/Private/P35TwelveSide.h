// Штампованные перемычки и окантовка неподвижной форточки ВАЗ-2112.
#pragma once
#include "P35TenBoot.h"
#include "P35SamaraDoors.h"

namespace PosadkaBake::TwelveSide
{
using Coachwork::Step;
using Coachwork::V3;
using Vintage::Grid;

inline double Pane(double Z)
{
    const double H=Z-100.;
    return 72.53-.38*H-.00245*H*H;
}

inline void Quarter(int S,FRefinedSection& Skin,FRefinedSection& Trim)
{
    // Нижняя полка под стеклом с отогнутой внутрь кромкой.
    struct Rib {double W,H;};
    constexpr Rib Fold[]={{.12,-1.18},{.02,-.47},{-.21,-.06},{-.66,.18},
        {-1.32,.23},{-3.18,.23},{-4.7,.12},{-5.27,-.22},{-5.38,-1.51},{-5.38,-3.4}};
    Grid(Skin,60,9,[&](double U,double V)
    {
        const auto [W,H]=Fold[std::lround(9.*V)];
        const double D=113.95+64.32*U,R=Step(158.,175.,D);
        const double End=Step(170.,178.,D);
        const double Z=102.41+1.1*Step(111.,157.,D)-3.21*R-.56*End;
        const double Y=76.78-1.19*U-1.38*R-.68*End;
        return TenBoot::Enamel({-D,S*(Y+W),Z+H},U,V);
    },S<0);

    SamaraDoors::Track Seal;
    Seal.Make({{{-169.,103.7},{-110.4,103.2},{-90.5,135.82},{-130.7,135.82}}},-1,1.84);
    constexpr Rib Cord[]={{1.1,-.23},{1.1,.45},{.96,1.16},{.78,1.46},{.48,1.54},
        {.07,1.43},{-.34,1.19},{-.64,.91},{-.71,.49},{-.68,-.27},{1.1,-.23}};
    const auto Last=Seal.Line.size()-1;
    Grid(Trim,int(Last),10,[&](double U,double V)
    {
        const auto [P,N]=Seal.Line[std::lround(U*Last)];
        const auto [W,H]=Cord[std::lround(V*10.)];
        const auto A=P+N*W;
        const double Y=Pane(A.Y)+H+.88*Step(.3,.95,-N.Y)-1.31*Step(153.,171.,-A.X);
        return SamaraDoors::Metal({A.X,S*Y,A.Y},H<.6 ? SamaraDoors::Black : SamaraDoors::Lip);
    },S>0);
}

// Две завальцовки по сторонам шва. Передняя половина остаётся
// на передней двери, задняя следует за створкой своего проёма.
inline void Rail(int S,bool Rear,bool Fixed,FRefinedSection& Skin)
{
    struct Corner {double W,Y;};
    constexpr Corner Rib[]={{.18,-.2},{.18,1.74},{.26,2.53},{.45,2.74},{.68,2.83},
        {2.55,2.83},{2.89,2.65},{3.08,2.23},{3.12,1.64},{3.12,-.22}};
    Grid(Skin,9,44,[&](double U,double V)
    {
        const double Z=Rear ? 101.46+36.79*V : 95.43+43.25*V;
        const double H=Z-100.,Down=1.-Step(.0,.095,V),Up=Step(.89,1.,V);
        const auto [W,Y]=Rib[std::lround(9.*U)];
        const double Axis=Rear ? 106.91-.65*H+2.34*Up+2.08*Down :
                                 15.99+.234*H-1.89*Step(.62,1.,V);
        const double X=-Axis+(Fixed ? -W : W)*(1.+.18*Up);
        const double Depth=Pane(Z)+(Rear ? .16 : -1.29+.033*H)+Y-.60*Up+.92*Down;
        return TenBoot::Enamel({X,S*Depth,Z},U,V);
    },Fixed!=(S>0));
}

inline void Build(int Panel,FRefinedSection& Skin,FRefinedSection& Trim)
{
    for (int S:{-1,1})
    {
        if (Panel<=0)
        {
            Quarter(S,Skin,Trim);
            Rail(S,true,true,Skin);
        }
        if (Panel<0 || Panel==10+(S>0)) Rail(S,false,false,Skin);
        if (Panel<0 || Panel==12+(S>0))
        {
            Rail(S,false,true,Skin);
            Rail(S,true,false,Skin);
        }
    }
}
}
