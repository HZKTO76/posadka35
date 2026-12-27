// ВАЗ-2114. Замок и две таблички на наружном листе пятой двери.
#pragma once
#include "P35Vintage.h"

namespace PosadkaBake::TorpBadges
{
using Coachwork::FrontTrim::Finish;
inline constexpr Finish Gasket{0x070708,.58f,.04f},Enamel{0x101113,.32f,.14f},
    Nickel{0xbac0bf,.22f,.78f},Bright{0xe2e5e4,.24f,.61f};

inline FVertex At(double Y,double Z,double D,Finish F)
{
    // Крышка выше вырезов под фонари заметно заворачивается к крыльям.
    const double A=std::max(0.,std::abs(Y)-24.),B=std::max(0.,std::abs(Y)-37.);
    const double X=-199.68+.00135*Y*Y+.00170*A*A+.00250*B*B-D;
    FVertex V{{float(X),float(Y),float(Z)},{},{},{}};
    Vintage::FinishVertex(V,F);
    return V;
}

inline void Lock(FRefinedSection& M)
{
    constexpr double R[]={1.88,1.88,1.68,1.42,1.33,1.11,1.05,.90,.05};
    constexpr double Depth[]={-.76,.54,.72,.72,.68,1.03,1.01,.96,.96};
    constexpr Finish Metal[]={Gasket,Gasket,Enamel,Gasket,Nickel,Bright,Enamel,Nickel};
    for (int I=0;I<8;++I)
        Vintage::Grid(M,32,1,[&](double U,double V)
        {
            const double A=U*2.*std::numbers::pi;
            const int J=I+int(V);
            return At(R[J]*std::cos(A),89.6+R[J]*std::sin(A),Depth[J],Metal[I]);
        },true);
    Vintage::Grid(M,1,1,[](double U,double V)
    {
        return At((U-.5)*.24,89.6+(V-.5)*1.25,1.005,Gasket);
    },true);
}

inline void Plate(FRefinedSection& M,double Y,std::string_view Word)
{
    constexpr double H=89.36;
    Vintage::Grid(M,16,1,[&](double U,double V)
    {
        return At(Y+(U-.5)*14.88,H+(V-.5)*2.46,.37,Enamel);
    },true);
    for (int K=0;K<4;++K)
        for (int I=0;I<2;++I)
            Vintage::Grid(M,K%2 ? 1 : 16,1,[&](double U,double V)
            {
                const double T=2.*U-1.,A[]={T,1.,-T,-1.},B[]={-1.,T,1.,-T};
                constexpr double W[]={7.62,7.62,7.44},Z[]={1.41,1.41,1.23},D[]={-.68,.27,.37};
                const int J=I+int(V);
                return At(Y+A[K]*W[J],H+B[K]*Z[J],D[J],I ? Nickel : Gasket);
            },true);

    // Объёмные штрихи с округлым профилем выступают над чёрной эмалью.
    struct Mark { double Y,Z; };
    for (std::size_t I=0;I<Word.size();++I)
    {
        const bool Large=Word[I]<'a';
        const double Center=Y+(I-.5*(Word.size()-1))*(Large ? 3.2 : 2.25);
        const auto Stroke=[&](std::initializer_list<Mark> Path)
        {
            auto A=*Path.begin();
            for (auto B=Path.begin()+1;B!=Path.end();++B)
            {
                const double DY=B->Y-A.Y,DZ=B->Z-A.Z,L=std::hypot(DY,DZ);
                Vintage::Grid(M,1,4,[&](double U,double V)
                {
                    const double Angle=std::numbers::pi*V,R=.157*std::cos(Angle)/L;
                    const double T=U+(U-.5)*.106/L;
                    const double Z=std::lerp(A.Z,B->Z,T)+DY*R;
                    const double X=std::lerp(A.Y,B->Y,T)-DZ*R+.22*Z;
                    return At(Center+X*(Large ? 1.18 : .86),H+Z*(Large ? .82 : .66),
                              .346+.165*std::sin(Angle),Bright);
                });
                A=*B;
            }
        };
        switch (Word[I])
        {
        case 'L': Stroke({{-.89,1},{-.89,-1},{.87,-1}}); break;
        case 'A': Stroke({{-1,-1},{-.15,1},{.15,1},{1,-1}}); Stroke({{-.69,-.33},{.69,-.33}}); break;
        case 'D': Stroke({{-.86,1},{.48,1},{.88,.6},{.88,-.6},{.48,-1},{-.86,-1},{-.86,1}}); break;
        case 's': Stroke({{.81,.91},{-.57,.91},{-.86,.62},{-.86,.28},{-.56,0},{.58,0},
                          {.86,-.28},{.86,-.62},{.57,-.91},{-.84,-.91}}); break;
        case 'a': Stroke({{-.72,.91},{.55,.91},{.86,.57},{.86,-.91},{-.56,-.91},{-.86,-.62},
                          {-.86,-.23},{-.57,.08},{.85,.08}}); break;
        case 'm': Stroke({{-.95,-.91},{-.95,.91},{.63,.91},{.95,.62},{.95,-.91}});
                  Stroke({{0,.91},{0,-.91}}); break;
        case 'r': Stroke({{-.74,-.91},{-.74,.61},{-.43,.91},{.7,.91}}); break;
        }
    }
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel!=-1 && Panel!=14) return true;
    if (Parts.size()!=Storage.size()) return false;
    for (std::size_t I=0;I<Parts.size();++I)
    {
        if (Parts[I].Material!=1) continue;
        auto& M=Storage[I];
        Lock(M);
        Plate(M,-52.,"LADA");
        Plate(M,49.,"samara");
        Parts[I]=M.View(1);
        return true;
    }
    return false;
}
}
