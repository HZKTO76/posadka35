// Задний бампер ВАЗ-2115. Две линии перегиба под поясом, карман
// регистрационного знака и обратная полка у торца колесной арки.
#pragma once
#include "P35TorpBumpers.h"

namespace PosadkaBake::FifteenBumper
{
using Coachwork::Step;
using Coachwork::FrontTrim::Finish;
using Vintage::Grid;
using SamaraBumpers::Vertex;
using TorpBumpers::PaintPoint;

struct Row { double Z,Inset,Recess; };
inline constexpr Row Contour[]={
    {55.7,12.,0.},{55.65,8.,0.},{55.58,5.85,0.},{55.4,4.1,0.},{55.15,3.07,0.},
    {54.78,2.14,0.},{54.34,1.52,0.},{53.85,1.09,0.},{53.36,.84,0.},{52.97,.77,0.},
    {52.67,.80,0.},{52.48,1.04,0.},{52.25,.49,0.},{51.89,.24,0.},{51.4,.1,0.},
    {50.45,.04,0.},{49.,0.,0.},{48.11,.02,.03},{47.69,.03,.14},{47.38,.05,.49},
    {47.11,.06,.79},{46.83,.08,.95},{46.36,.11,1.},{45.75,.17,1.},{43.,.51,1.},
    {42.2,.65,1.},{41.88,.81,1.},{41.68,1.15,1.},{41.49,1.01,1.},{41.12,1.16,1.},
    {40.37,1.54,1.},{38.1,2.77,1.},{35.85,3.70,1.},{33.41,4.35,1.},{32.26,4.51,1.},
    {31.6,4.49,1.},{31.04,4.39,.94},{30.59,4.13,.57},{30.11,3.69,.24},{29.68,3.05,.04},
    {29.33,2.34,0.},{28.83,1.87,0.},{28.27,1.63,0.},{27.72,1.59,0.},
    {27.16,1.72,0.},{26.68,2.07,0.},{26.35,2.72,0.},{26.19,3.67,0.},
    {26.03,6.28,0.},{25.91,9.61,0.}};
inline constexpr double Cross[]={0.,2.,5.,8.,11.,14.,17.,20.,22.,24.,25.,26.,26.5,
    27.,27.5,28.,28.5,29.,29.5,30.,30.5,31.,31.5,32.,32.5,33.,33.5,34.,34.5,35.,
    35.5,36.,37.,38.,40.,43.,46.,49.,52.,55.,58.,60.,62.,64.};
inline constexpr int Face=int(std::size(Cross))-1,Corner=Face+26,Wall=Corner+27,End=Wall+7;

inline FVertex At(int I,int J,bool Trim)
{
    const auto R=Contour[J];
    const int K=std::abs(I);
    const double A=Cross[std::min(K,Face)],Q=A/64.;
    const double U=std::clamp((K-Corner)/27.,0.,1.);
    const double V=std::clamp((K-Face)/26.,0.,1.)*std::numbers::pi*.5;
    const double Turn=std::clamp((K-Wall)/5.,0.,1.)*std::numbers::pi*.5;
    const double H=(R.Z-26.)/30.;
    const double Z=R.Z-Q*Q*.37-std::sin(V)*.66-U*(.23+2.57*(1.-H));
    const double Offset=std::lerp(R.Inset*(1.-.59*U),.56+.34*(1.-H),Step(.77,1.,U));
    const double Arch=117.+std::sqrt(35.58*35.58-std::pow(Z-28.,2.))+.29;
    // У стенок ниши сужение направлено вниз. Середина кармана плоская,
    // рамка опирается и на углы, и на перемычку в центре.
    const double W=29.05+4.75*Step(31.,47.5,Z);
    const double Slot=R.Recess*(1.-Step(W-1.98,W+1.43,A));
    const double X=K<=Face ? std::lerp(-218.+5.75*Q*Q+Offset,-212.11,Slot) :
        K<=Corner ? -191.25-(21.-Offset)*std::cos(V) :
        -std::lerp(191.25,Arch+.86,U)+.86*std::sin(Turn);
    const double Fold=.91*(1.-std::cos(Turn))+.85*std::max(0,K-Wall-5);
    const double Y=(I<0 ? -1. : 1.)*(K<=Face ? A : 64.+(18.5-Offset)*std::sin(V)-Fold-.25*U);
    if (!Trim) return PaintPoint(X,Y,Z,.5+.5*I/End,H);
    const auto F=J==11 || J==27 ? TorpBumpers::Seal :
        J==12 || J==13 ? TorpBumpers::Lip : TorpBumpers::Grey;
    return Vertex(X,Y,Z,F);
}

inline void Build(FRefinedSection& Paint,FRefinedSection& Trim,FRefinedSection& Plate)
{
    const auto Strip=[&](int Start,int Stop,bool Grey)
    {
        Grid(Grey ? Trim : Paint,2*End,Stop-Start,[&](double U,double V)
        {
            return At(int(std::lround(U*2*End))-End,Start+int(std::lround(V*(Stop-Start))),Grey);
        });
    };
    Strip(0,11,false);
    Strip(11,27,true);
    Strip(27,int(std::size(Contour))-1,false);
    constexpr Finish Light{0xd6d5c4,.28f,.24f};
    constexpr double Z0=38.83;
    constexpr double Frame[][3]={{27.27,6.65,-211.88},{27.21,6.59,-213.73},
        {26.99,6.38,-214.11},{26.41,5.92,-214.20},{26.,5.6,-214.21},{.1,.02,-214.21}};
    Grid(Trim,128,5,[&](double U,double V)
    {
        const auto& R=Frame[std::lround(V*5.)];
        const double T=U*2.*std::numbers::pi;
        const auto Round=[](double P){return std::copysign(std::pow(std::abs(P),.14),P);};
        return Vertex(R[2],R[0]*Round(std::cos(T)),Z0+R[1]*Round(std::sin(T)),
            V<.4 ? TorpBumpers::Seal : TorpBumpers::Rib);
    },true);
    Grid(Plate,16,4,[](double U,double V)
    {
        return PaintPoint(-214.28,(U-.5)*52.,Z0+(V-.5)*11.2,U,1.-V);
    },true);
    // Два матовых плафона под верхней полкой.
    for (int Side:{-1,1})
        Grid(Trim,28,4,[=](double U,double V)
        {
            const double T=U*2.*std::numbers::pi;
            const double A=V==1. ? .05 : 1.-.35*V*V;
            return Vertex(-214.42+1.03*A*std::cos(T),Side*15.6+4.12*A*std::sin(T),
                47.73-1.12*Step(.05,.76,V),V<.5 ? TorpBumpers::Seal : Light);
        },true);
}
}
