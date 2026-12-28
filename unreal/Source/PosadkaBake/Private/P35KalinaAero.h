// ВАЗ-1118. Кромка повторяет выпуклость крышки. Отдельный вариант на
// опорах имеет обратную стреловидность и опущенные законцовки.
#pragma once
#include "P35KalinaPanels.h"
#include "P35SpoilerProfile.h"
#include "P35Samara.h"

namespace PosadkaBake::KalinaAero
{
using namespace KalinaPanels;
using SpoilerProfile::Collar;
using SpoilerProfile::Span;

inline bool Lip(FRefinedSection& Skin,FRefinedSection& Trim)
{
    // Высоту снимаем с треугольников крышки. В первых двух рядах сетки
    // разница с аналитической поверхностью сравнима с толщиной скотча.
    constexpr int N=104;
    static constexpr double Chord[]={0.,.44,1.28,2.65,4.13,5.6,6.85,7.84,8.19};
    struct Station { double X,Y,W,H,Z[std::size(Chord)]; };
    Station Lines[N+1];
    for (int I=0;I<=N;++I)
    {
        auto& A=Lines[I];
        const double T=std::sin(std::numbers::pi*(double(I)/N-.5));
        const double Tip=Step(.89,1.,std::abs(T)),Bend=Step(.61,1.,std::abs(T));
        A.W=1.-.32*Bend-.48*Tip;
        A.H=1.-.54*Bend-.34*Tip;
        A.Y=57.6*T;
        A.X=Boot(A.Y/59.9,1.).X+1.21+2.65*(1.-A.W);
        for (std::size_t J=0;J<std::size(Chord);++J)
        {
            A.Z[J]=Samara::Support(Skin,A.X+A.W*Chord[J],A.Y);
            if (A.Z[J]<97. || A.Z[J]>106.) return false;
        }
    }
    struct Section {int I; double D,H;};
    constexpr Section Tape[]={{0,0.,-.07},{1,0.,-.07},{2,0.,-.07},{3,0.,-.07},{4,0.,-.07},
        {5,0.,-.07},{6,0.,-.07},{7,0.,-.07},{7,.041,.093},{7,0.,.235},
        {6,0.,.235},{5,0.,.235},{4,0.,.235},{3,0.,.235},{2,0.,.235},{1,0.,.235},
        {0,0.,.235},{0,-.06,.111},{0,0.,-.07}};
    Span(Trim,N,int(std::size(Tape))-1,[&](int I,int J,double,double)
    {
        const auto& A=Lines[I];
        const auto P=J<0 ? Section{4,0.,.075} : Tape[J];
        return Metal({A.X+A.W*(Chord[P.I]+P.D),A.Y,A.Z[P.I]+P.H},Seal);
    });
    // Низ контактирует с лентой. Высота скруглённого отгиба постепенно
    // сходит на нет у водостоков, передняя кромка ложится вдоль лака.
    constexpr Section Roll[]={{0,0.,0.},{1,0.,0.},{2,0.,0.},{3,0.,0.},{4,0.,0.},{5,0.,0.},
        {6,0.,0.},{7,0.,0.},{8,0.,.042},{8,.16,.17},{8,.13,.32},{8,-.04,.46},
        {7,0.,.59},{6,0.,.86},{5,0.,1.27},{4,0.,1.89},{3,0.,2.81},{2,0.,3.88},
        {1,0.,4.70},{0,-.28,5.23},{0,-.91,5.48},{0,-1.47,5.45},{0,-1.86,5.14},
        {0,-1.94,4.73},{0,-1.83,4.09},{0,-1.31,2.05},{0,-.88,.96},
        {0,-.57,.40},{0,-.29,.105},{0,0.,0.}};
    Span(Skin,N,int(std::size(Roll))-1,[&](int I,int J,double U,double V)
    {
        const auto& A=Lines[I];
        const auto P=J<0 ? Section{3,0.,1.11} : Roll[J];
        return Paint({A.X+A.W*(Chord[P.I]+P.D),A.Y,A.Z[P.I]+.148+A.H*P.H},U,V);
    });
    return true;
}

inline void Airfoil(FRefinedSection& Foil)
{
    struct Profile {double X,Z;};
    constexpr Profile Rows[]={{-7.47,.67},{-7.32,.36},{-6.81,.16},{-5.26,-.16},{-2.65,-.69},
        {.7,-1.23},{3.08,-1.37},{5.44,-1.26},{6.65,-1.07},{7.43,-.77},{7.89,-.33},
        {8.05,.14},{7.98,.51},{7.63,.87},{7.05,1.11},{5.43,1.34},{2.64,1.52},
        {-.32,1.72},{-3.04,2.11},{-5.16,2.56},{-6.42,2.68},{-7.04,2.53},{-7.41,2.17},
        {-7.53,1.62},{-7.47,.67}};
    Span(Foil,112,int(std::size(Rows))-1,[&](int,int J,double U,double V)
    {
        const auto P=J<0 ? Profile{.2,.32} : Rows[J];
        const double T=std::sin(std::numbers::pi*(U-.5)),K=T*T;
        const double End=Step(.695,1.,std::abs(T)),Round=Step(.94,1.,std::abs(T));
        return Paint({-190.66+6.91*K+P.X*(1.-.1*K-.73*Round),63.8*T,
            112.78-1.48*K-3.34*End+P.Z*(1.-.66*Round)},U,V);
    });
}

inline bool Pylon(int S,const FRefinedSection& Lid,const FRefinedSection& Inverted,
                  FRefinedSection& Cast,FRefinedSection& Trim)
{
    constexpr int N=40;
    constexpr double X=-184.43,Y=43.32;
    struct Ring {double A,B,L,H;};
    Ring Points[N+1];
    const auto Floor=[&](double A,double B){return Samara::Support(Lid,X+6.55*A,S*(Y+2.85*B));};
    for (int I=0;I<=N;++I)
    {
        const double R=SpoilerProfile::Tau*(I%N)/N;
        const double A=Power(std::cos(R),.77),B=Power(std::sin(R),.77);
        const double Upper=124.-Samara::Support(Inverted,-187.+4.48*A,S*(46.58+2.19*B));
        const double L=Floor(A,B);
        if (L<98. || L>107. || Upper<108. || Upper>114. || L>=Upper) return false;
        Points[I]={A,B,L,Upper};
    }
    struct Pad {double R,Z; Finish F;};
    constexpr Pad Layers[]={{.999,-.08,Seal},{1.,.14,Seal},{.988,.234,Seal},{.97,.26,Satin},
        {.94,.47,Satin},{.9,.566,Satin},{.84,.605,Satin},{.66,.605,Satin},{.39,.605,Satin}};
    Collar(Trim,N,int(std::size(Layers))-1,S<0,[&](double U,double V)
    {
        const auto P=Layers[std::lround(V*(std::size(Layers)-1))];
        const auto& D=Points[std::lround(N*U)];
        const double A=P.R*D.A,B=P.R*D.B;
        return Metal({X+6.55*A,S*(Y+2.85*B),Floor(A,B)+P.Z},P.F);
    });
    for (int End:{-1,1})
    {
        const double A=End*4.96/6.55,DX=.5/6.55;
        SpoilerProfile::Bolt(Trim,{X+6.55*A,S*Y,Floor(A,0.)+.602},Floor(A+DX,0.)-Floor(A-DX,0.));
    }
    // Низ стойки и верхняя площадка повторяют разные кривые. Заход в
    // окрашенное перо менее миллиметра при обеих сторонах наклона.
    struct Cut { double V,T,Width,Depth; };
    constexpr Cut Cuts[]={{0.,0.,4.04,2.33},{.04,.02,3.97,2.27},{.12,.10,3.73,2.1},
        {.29,.32,3.41,1.75},{.58,.7,3.21,1.54},{.81,.89,3.53,1.61},
        {.925,.982,4.01,1.87},{.984,.997,4.38,2.11},{1.,1.,4.48,2.19}};
    Collar(Cast,N,int(std::size(Cuts))-1,S<0,[&](double U,double V)
    {
        const auto& D=Points[std::lround(N*U)];
        const auto P=Cuts[std::lround(V*(std::size(Cuts)-1))];
        const double L=Floor(4.04*D.A/6.55,2.33*D.B/2.85);
        return Paint({std::lerp(X,-187.,P.T)+P.Width*D.A,S*(std::lerp(Y,46.58,P.T)+P.Depth*D.B),
            std::lerp(L+.51,D.H+.09,P.V)},U,V);
    });
    return true;
}

inline bool Build(int Style,FRefinedSection& Skin,FRefinedSection& Trim)
{
    if (Style==1) return Lip(Skin,Trim);
    if (Style!=2) return false;
    FRefinedSection Wing;
    Airfoil(Wing);
    auto Under=Wing;
    for (auto& P:Under.Vertices) P.Position[2]=124.f-P.Position[2];
    for (int S:{-1,1}) if (!Pylon(S,Skin,Under,Wing,Trim)) return false;
    const auto Base=std::uint32_t(Skin.Vertices.size());
    Skin.Vertices.insert(Skin.Vertices.end(),Wing.Vertices.begin(),Wing.Vertices.end());
    for (auto I:Wing.Indices) Skin.Indices.push_back(Base+I);
    return true;
}
}
