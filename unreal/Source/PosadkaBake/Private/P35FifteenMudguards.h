// Задние брызговики закреплены на подкрылках. Накладка бампера
// снимается независимо и не увлекает за собой резину и прижимы.
#pragma once
#include "P35Vintage.h"

namespace PosadkaBake::FifteenMudguards
{
using Coachwork::V3;
using Coachwork::Step;
using Coachwork::FrontTrim::Finish;
using Vintage::Grid;
constexpr Finish Rubber{0x060708,.80f,.01f},Bead{0x0c0d0e,.67f,.02f},
    Washer{0x303338,.43f,.48f},Zinc{0x777a7a,.34f,.68f},Recess{0x030405,.79f,.02f};

inline FVertex At(V3 P,Finish F)
{
    FVertex V{{float(P.X),float(P.Y),float(P.Z)},{},{},{}};
    Vintage::FinishVertex(V,F);
    return V;
}

struct Flap
{
    int S;
    static constexpr int Width=32,Height=14;
    // Верхняя часть зажата в нахлёст с локером. Нижний край отогнут
    // в сторону кормы, наружный угол повторяет скругление бампера.
    V3 Surface(double U,double V,double Side) const
    {
        const double A=2.*U-1.,T=1.-V;
        const double Rim=Step(.86,1.,std::abs(A))+.57*(1.-Step(.0,.14,V));
        const double Y=std::lerp(57.94+.85*V,78.62-4.85*Step(.25,1.,V),U);
        const double Z=10.1+15.37*V+T*std::pow(std::max(0.,(std::abs(A)-.81)/.19),2.)*1.62;
        const double Ribs=std::pow(std::max(0.,std::cos(A*4.*std::numbers::pi)),2.)*
            Step(.0,.15,V)*(1.-Step(.51,.72,V))*(1.-Step(.52,.76,std::abs(A)));
        const double X=-152.66-4.53*T*T*T-.31*A*A*T+Side*(.28+.15*Rim+.13*Ribs);
        return {X,S*Y,Z};
    }

    void Bolt(FRefinedSection& M,double U) const
    {
        const auto P=Surface(U,.823,0.);
        struct Lip {double R,X;Finish F;};
        constexpr Lip Stud[]={{.25,.91,Recess},{.25,-.21,Recess},{.72,-.22,Washer},
            {.72,-.39,Washer},{.62,-.43,Zinc},{.42,-.43,Washer},{.42,-.68,Washer},
            {.34,-.74,Zinc},{.11,-.74,Washer},{.07,-.66,Recess}};
        const auto Section=[&](int From,int To)
        {
            Grid(M,12,To-From,[&](double H,double V)
            {
                const auto K=From+int(std::lround((To-From)*V));
                const auto R=Stud[K];
                const double L=K>=5 && std::lround(H*12.)%2 ? .866 : 1.;
                const double Angle=H*std::numbers::pi*2.;
                return At({P.X+R.X,P.Y+L*R.R*std::cos(Angle),P.Z+L*R.R*std::sin(Angle)},R.F);
            },true);
        };
        const auto Front=std::uint32_t(M.Vertices.size());
        Section(0,2); Section(2,5); Section(5,7); Section(7,9);
        const auto Rear=std::uint32_t(M.Vertices.size()-13);
        for (const auto K:{Front,Rear})
        {
            const bool Back=K==Rear;
            auto Center=At({P.X+(Back ? -.66 : .91),P.Y,P.Z},Recess);
            Center.Normal[0]=Back ? -1.f : 1.f;
            const auto N=std::uint32_t(M.Vertices.size());
            M.Vertices.push_back(Center);
            for (unsigned I=0;I<=12;++I)
            {
                auto Edge=At(Vintage::Point(M.Vertices[K+I]),Recess);
                Edge.Normal[0]=Center.Normal[0];
                M.Vertices.push_back(Edge);
                if (I) M.Indices.insert(M.Indices.end(),{N,N+I+!Back,N+I+Back});
            }
        }
    }

    void Build(FRefinedSection& M) const
    {
        for (int Side:{-1,1})
            Grid(M,Width,Height,[&](double U,double V)
            {
                return At(Surface(U,V,Side),std::abs(U-.5)>.46 || V<.06 ? Bead : Rubber);
            },Side!=S);
        for (int K=0;K<4;++K)
            Grid(M,K%2 ? Height : Width,1,[&](double T,double V)
            {
                const double A=K==0 ? T : K==1 ? 1. : K==2 ? 1.-T : 0.;
                const double B=K==0 ? 0. : K==1 ? T : K==2 ? 1. : 1.-T;
                return At(Surface(A,B,2.*V-1.),Bead);
            },S<0);
        for (double U:{.14,.5,.86}) Bolt(M,U);
    }
};

inline void Build(FRefinedSection& Trim)
{
    for (int S:{-1,1}) Flap{S}.Build(Trim);
}
}
