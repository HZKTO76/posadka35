// Спойлер ранней ВАЗ-2112, две наружные опоры и центральный стоп-сигнал.
#pragma once
#include "P35TorpSpoiler.h"

namespace PosadkaBake::TwelveSpoiler
{
using Coachwork::Step;
using Coachwork::V3;
using Coachwork::FrontTrim::Finish;
inline constexpr Finish Black{0x080a0b,.265f,.075f},Gasket{0x020303,.585f,.01f};

inline FVertex Surface(double X,double Y,double Z,Finish F)
{
    FVertex P{{float(X),float(Y),float(Z)},{},{},{}};
    Vintage::FinishVertex(P,F);
    return P;
}

inline bool Build(const FRefinedSection& Skin,FRefinedSection& Trim,FRefinedSection& Light)
{
    // Вытянутый профиль с круглым носком и вертикальной полкой под фонарь.
    struct Cut {double X,Z;};
    constexpr Cut Blade[]={{0.,0.},{.05,-1.24},{.36,-1.74},{1.1,-1.95},{4.,-2.1},
        {9.,-2.01},{14.,-1.73},{16.8,-1.42},{17.9,-1.01},{18.35,-.45},{18.36,-.03},
        {18.02,.49},{16.5,.92},{13.,1.41},{8.,1.98},{3.,2.22},{1.,2.21},
        {.34,2.07},{.05,1.68},{0.,.82},{0.,0.}};
    const auto First=Trim.Vertices.size();
    Vintage::Grid(Trim,120,20,[&](double U,double V)
    {
        const double S=std::sin(std::numbers::pi*(U-.5)),T=std::abs(S),E=Step(.68,1.,T);
        const auto P=Blade[std::lround(20.*V)];
        const double Q=Step(.963,1.,T);
        return Surface(-199.0+5.7*S*S+3.65*E+std::lerp(P.X,8.,.24*Q),S*58.4,
            116.45-1.72*S*S-4.71*E+P.Z*(1.-.42*Q)+.13*E*P.X,Black);
    });
    for (int S:{-1,1})
    {
        // Плоские торцы имеют собственные нормали на сгибе.
        const auto End=std::uint32_t(Trim.Vertices.size());
        for (unsigned I=0;I<20;++I)
        {
            auto W=Trim.Vertices[First+121*I+(S>0 ? 120 : 0)];
            W.Normal[0]=W.Normal[2]=0.f;
            W.Normal[1]=float(S);
            Trim.Vertices.push_back(W);
            if (I>=2) Trim.Indices.insert(Trim.Indices.end(),{End,End+I-(S>0),End+I-(S<0)});
        }

        // Кольцо основания опирается на треугольники пятой двери.
        // Резину утапливаем на 0,9 мм до установки каждой ножки.
        constexpr int Count=48;
        V3 Foot[Count+1];
        for (int I=0;I<=Count;++I)
        {
            const double A=2.*std::numbers::pi*I/Count;
            const double X=-185.5+4.7*std::cos(A),Y=50.5+3.31*std::sin(A);
            const double Z=Samara::Support(Skin,X,S*Y);
            if (!(Z>95. && Z<103.)) return false;
            Foot[I]={X,Y,Z-.09};
        }
        Vintage::Grid(Trim,Count,24,[&](double U,double V)
        {
            const double A=2.*std::numbers::pi*U;
            const double E=Step(.42,1.,V),C=std::cos(A),D=std::sin(A);
            const auto P=Foot[std::lround(U*Count)];
            const double X=std::lerp(P.X,-182.55+7.9*C,E);
            const double Y=P.Y+3.15*V+.84*E*D;
            const double Z=std::lerp(P.Z,111.92+.641*C-1.192*D+.283*C*D+.214*D*D,V);
            return Surface(X,S*Y,Z,V<.075 ? Gasket : Black);
        },S<0);
    }
    const auto T0=Trim.Vertices.size(),L0=Light.Vertices.size();
    TorpSpoiler::Signal(Trim,Light);
    for (auto* M:{&Trim,&Light})
        for (auto I=M==&Trim ? T0 : L0;I<M->Vertices.size();++I)
        {
            auto& V=M->Vertices[I];
            const double Y=V.Position[1],Q=Y/TorpSpoiler::HalfSpan;
            V.Position[0]+=float(6.67+5.7*Y*Y/(58.4*58.4)-6.38*Q*Q);
            V.Position[2]+=float(11.62-1.72*Y*Y/(58.4*58.4)+1.18*Q*Q);
        }
    return true;
}
}
