// ВАЗ-2170 первого выпуска. Боковины в координатах кузова, см.
#pragma once
#include "P35TenSide.h"
#include "P35TenBoot.h"

namespace PosadkaBake::PrioraSide
{
using Coachwork::Step;
using Vintage::Grid;
using TenBoot::Enamel;

// Окрашенные кромки рамы с раздельной завальцовкой у средней стойки.
// Бархотка и внутренняя стойка остаются на кузове при открывании.
inline void Sash(int S,bool Rear,FRefinedSection& Paint)
{
    const SamaraDoors::Opening Frame{14,S,WindowFrame::Profiles[4]};
    struct Rib {double X,D;};
    constexpr Rib Edge[]={{.14,1.22},{.15,2.78},{.2,2.98},{.31,3.1},
        {.49,3.15},{1.15,3.12},{1.68,3.03},{1.97,2.91},{2.08,2.77},{2.12,2.25},{2.08,1.53}};
    constexpr int Count=int(std::size(Edge))-1;
    Grid(Paint,Count,52,[&](double U,double T)
    {
        const auto [X,D]=Edge[std::lround(Count*U)];
        const double H=.13+(Frame.P.Top-Frame.P.Base-.3)*T;
        const double Joint=Frame.P.B-.14+.62*T;
        const double Width=1.+.08*T+.18*Step(.12,0.,T);
        const double Fold=1.28*Step(.938,1.,T)+.82*Step(.04,0.,T);
        const auto P=Frame.At(Joint+(Rear ? -X : X)*Width,H,D-Fold);
        return Enamel(TenBody::Form(P,false,true),U,T);
    },(S>0)!=Rear);
}

// Порог расположен на несущем кузове ниже четырёх дверей. Наружный
// валик над загибом днища и чёрная нижняя кромка повторяют обе арки.
inline void Sill(int S,FRefinedSection& Paint,FRefinedSection& Trim)
{
    struct Station {double Z,Y;};
    constexpr Station Panel[]={{23.43,75.36},{23.15,76.08},{22.89,76.38},
        {22.56,76.54},{22.11,76.64},{21.71,76.71},{20.67,76.84},{19.91,76.87},
        {19.48,76.77},{19.16,76.57},{19.01,76.35},{18.73,75.49},{18.58,73.24}};
    constexpr Station Flange[]={{19.11,75.37},{18.89,76.39},{18.67,76.53},
        {18.39,76.54},{18.08,76.21},{17.84,75.69},{17.66,74.19},{17.54,72.2}};
    const auto Strip=[&](FRefinedSection& M,const auto& Rows,bool Painted)
    {
        const int N=int(std::size(Rows))-1;
        Grid(M,124,N,[&](double U,double V)
        {
            const auto [Z,Y]=Rows[std::lround(V*N)];
            const double X=std::lerp(-81.63,94.12,U);
            const double Bend=Step(57.,83.,X)*1.83+Step(60.,82.,-X)*1.64;
            const double Cap=Step(1.5,0.,std::min(X+81.63,94.12-X));
            const Coachwork::V3 P{X,S*(Y+Bend-1.61*Cap),Z+.25*Cap};
            return Painted ? Enamel(P,U,V) : SamaraDoors::Metal(P,TenSide::Rubber);
        },S<0);
    };
    Strip(Paint,Panel,true);
    Strip(Trim,Flange,false);
}

// Полка, крыло и наружная дуга стойки приходят к одному сечению.
// Касательная непрерывна на шве даже при разном шаге сетки по обе стороны.
inline void Fillet(FRefinedSection& Paint)
{
    for (auto& V:Paint.Vertices)
    {
        const auto [X,Y,Z]=Vintage::Point(V);
        if (X< -157. || X> -113. || Z<87. || Z>112. || std::abs(Y)<69.) continue;
        const double D=-X,A=std::abs(Y);
        const double W=Step(113.,126.,D)*(1.-Step(143.,157.,D))*
            Step(87.,95.,Z)*(1.-Step(103.,112.,Z));
        const double Edge=78.16-.38*(Z-98.)-2.58*Step(117.,143.,D)-.62*Step(142.,159.,D);
        const double R=Step(.0,.65,V.Normal[1]*std::copysign(1.,Y));
        const double B=W*R*(1.-Step(.58,2.32,std::abs(A-Edge)));
        if (B<=0.) continue;
        // Оставляем завальцовку под листом, не накладываем грани в одной плоскости.
        V.Position[1]=float(std::copysign(std::lerp(A,Edge,.86*B),Y));
        const auto Slope=[](double X0,double X1,double K)
        {
            const double T=std::clamp((K-X0)/(X1-X0),0.,1.);
            return 6.*T*(1.-T)/(X1-X0);
        };
        const double DX=-2.58*Slope(117.,143.,D)-.62*Slope(142.,159.,D);
        const Coachwork::V3 N{std::lerp(double(V.Normal[0]),DX,B),
            std::lerp(double(V.Normal[1]),std::copysign(1.,Y),B),std::lerp(double(V.Normal[2]),.38,B)};
        const double L=std::sqrt(N.Dot(N));
        V.Normal[0]=float(N.X/L); V.Normal[1]=float(N.Y/L); V.Normal[2]=float(N.Z/L);
    }
}

inline bool Build(int Panel,FRefinedSection& Paint,FRefinedSection& Trim)
{
    if (Panel<=0 && !TenSide::Fuel(Paint,Trim,true)) return false;
    for (int S:{-1,1})
    {
        if (Panel<=0) Sill(S,Paint,Trim);
        for (int J=0;J<2;++J)
            if (Panel<0 || Panel==10+2*J+(S>0)) Sash(S,J!=0,Paint);
    }
    return true;
}
}
