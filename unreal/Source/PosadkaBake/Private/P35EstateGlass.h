// ВАЗ-2104. Три боковых проёма, короткие водостоки и съёмная задняя дверь.
// Ветровое и грузовые стёкла принадлежат каркасу, обогрев и щётка — двери.
#pragma once
#include "P35ClassicGlass.h"

namespace PosadkaBake::EstateGlass
{
using ClassicGlass::Vertex;
using ClassicGlass::Metal;
using ClassicGlass::Grid;
using ClassicGlass::Rubber;
using ClassicGlass::Edge;
using ClassicGlass::Match;
using ClassicGlass::Finish;
using ClassicGlass::Point;
using Coachwork::V3;
using Coachwork::Step;

inline V3 Front(double U,double V)
{
    const double R=1.-2.*U,Q=R*R,B=V*(1.-V);
    return {std::lerp(39.6-3.2*Q,80.62-3.52*Q,V)+3.58*B,
        R*std::lerp(57.4,69.75,V),std::lerp(140.81-.89*Q*Q,98.08-1.43*Q,V)+.54*B};
}

inline V3 Rear(double U,double V)
{
    const double R=1.-2.*U,Q=R*R,B=V*(1.-V);
    return {-std::lerp(184.03-2.34*Q,200.17-2.68*Q,V)-2.92*B,
        R*std::lerp(54.8,64.3,V),std::lerp(138.45-.6*Q,98.41-.4*Q,V)+.28*B};
}

inline void Screen(bool Back,FRefinedSection& Glass,FRefinedSection& Paint,FRefinedSection& Trim)
{
    HeatedGlass::Sheet Pane;
    Pane.Surface=Back ? Rear : Front;
    Grid(Glass,80,36,[&](double U,double V){return Vertex(Pane.Sample(U,V),U,V,true);},Back);
    ClassicGlass::Beading(Pane,Back,Back ? 44. : 60.,Trim);
    if (Back) Pane.Dress(Trim,true,1998);
    // От закатки вокруг стекла до наружного контура. Верхняя кромка
    // пятой двери остаётся ниже козырька при повороте вокруг оси петель.
    const auto Rim=[&](double U,double V,double W)
    {
        const double R=1.-2.*U,Q=R*R;
        const auto P=Pane.Sample(U,V);
        const double B=V*(1.-V);
        const double X=Back ? -std::lerp(183.59-2.4*Q,200.36-3.04*Q,V)-2.65*B :
            std::lerp(41.5-3.54*Q,82.02-1.92*std::pow(Q,6),V)+4.16*B;
        const double Y=R*(Back ? std::lerp(58.,68.54,V) : std::lerp(61.26,74.3,V));
        const double Z=Back ? std::lerp(141.19-.67*Q,95.-.15*Q,V) :
            std::lerp(141.68-1.85*Q,97.-1.67*Q,V);
        return V3{std::lerp(P.X,X,W),std::lerp(P.Y,Y,W),std::lerp(P.Z,Z,W)};
    };
    for (int K=0;K<4;++K)
        Grid(Paint,K%2 ? 36 : 80,6,[&](double T,double W)
        {
            const double U=K==0 ? T : K==1 ? 1. : K==2 ? 1.-T : 0.;
            const double V=K==0 ? 0. : K==1 ? T : K==2 ? 1. : 1.-T;
            return Vertex(Rim(U,V,W),U,V);
        },!Back);
}

// Ширина задней двери по поясу учитывает вырез арки. За разделителем
// остаётся неподвижное окно грузового отсека со скруглёнными углами.
inline void Side(int S,int K,FRefinedSection& Glass,FRefinedSection& Trim)
{
    const auto At=[&](double U,double V,double H)
    {
        // Угол над зеркалом уходит под закругление водостока. Прогиб
        // доходит до нуля с общей касательной в первой четверти окна.
        if (!K) V+=.068*std::pow(std::max(0.,1.-U/.26),1.25)*(1.-V);
        const double A=K==0 ? 32.2+44.2*V-2.9*Step(.18,0.,V) : K==1 ? -23.97-.24*V : -104.-2.2*V;
        const double B=K==0 ? -23.6-.23*V : K==1 ? -99.17-3.47*V : -168.22-19.*V;
        const double T=4.*V*(1.-V);
        return V3{std::lerp(A,B,U),S*(std::lerp(59.52,74.63,V)+.38*T+.95*U*(1.-U)+H),
                  std::lerp(139.82,94.94,V)};
    };
    Grid(Glass,36,18,[&](double U,double V)
    {
        // Подвижное стекло заходит в паз резины, не в металл стойки.
        const double X=K==2 ? U : std::lerp(.025,.975,U);
        const double Z=K==2 ? V : std::lerp(.054,.98,V);
        return Vertex(At(X,Z,0.),U,V,true);
    },S>0);
    struct Band {double W,H;Finish F;};
    constexpr Band Bead[]={{-.46,-.61,Vintage::Black},{-.41,.74,Rubber},{-.12,1.47,Rubber},
        {.25,1.62,Edge},{.57,1.65,Vintage::Nickel},{.94,1.68,Vintage::Nickel},
        {1.18,1.48,Edge},{1.26,1.23,Rubber},{2.31,.96,Rubber},{2.68,.31,Rubber},{2.8,-.32,Rubber}};
    for (int J=0;J<4;++J)
        Grid(Trim,J%2 ? 24 : 48,int(std::size(Bead))-1,[&](double T,double V)
        {
            const auto [W,H,F]=Bead[std::lround(V*(std::size(Bead)-1))];
            const double Width=K==0 ? 80. : 74.,Height=44.88;
            const double Radius=(K==2 ? 5.5 : 3.9)-W;
            const double Span=(J%2 ? Height : Width)-2.*W;
            const double Cut=.25*Radius*std::pow(std::max(0.,1.-Span*std::min(T,1.-T)/Radius),2);
            const double I=W+Span*T+(T<.5 ? Cut : -Cut),L=W+Cut;
            const double X=J==0 ? I/Width : J==1 ? 1.-L/Width : J==2 ? 1.-I/Width : L/Width;
            const double Z=J==0 ? L/Height : J==1 ? I/Height : J==2 ? 1.-L/Height : 1.-I/Height;
            return Metal(At(X,Z,H),F);
        },S>0);
    if (K==1)
    {
        // Стойка между опускным стеклом и узкой неподвижной секцией двери.
        Grid(Trim,10,22,[&](double U,double V)
        {
            const double D=2.*U-1.;
            return Metal(At(.793+.017*D,.04+.92*V,1.26-1.5*std::pow(D,6)),
                std::abs(D)<.59 ? Vintage::Nickel : Rubber);
        },S>0);
    }
}

inline bool Obsolete(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (Z<91. || Z>144.) return false;
    if (X>29. && V.Color[0]==2 && Match(V,.30,0.)) return true;
    if (X< -169. && V.Color[0]==2 && (Match(V,.35,0.) || Match(V,.50,0.))) return true;
    if (std::abs(Y)<54. || std::abs(Y)>81.) return false;
    return Match(V,.51,0.) || Match(V,.51,.08) || Match(V,.37,.36) || Match(V,.49,.28) ||
        Match(V,.50,.07) || (Match(V,.35,0.) && V.Color[0]==4) ||
        (V.Color[0]==2 && (Match(V,.43,0.) || Match(V,.45,0.)));
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel>0 && Panel<10) return true;
    if (Parts.size()!=Storage.size()) return false;
    const auto Find=[&](unsigned Material)->FRefinedSection*
    {
        for (std::size_t I=0;I<Parts.size();++I)
            if (Parts[I].Material==Material) return &Storage[I];
        return nullptr;
    };
    auto *Paint=Find(0),*Trim=Find(1),*Glass=Find(2);
    if (!Glass || Glass->Vertices.empty() || !Paint || !Trim) return false;
    *Glass={};
    Vintage::Remove(*Trim,Obsolete);
    if (!ClassicGlass::ExtendDoors(Paint,Trim)) return false;
    if (Panel<=0)
    {
        Screen(false,*Glass,*Paint,*Trim);
        for (int S:{-1,1})
        {
            Side(S,2,*Glass,*Trim);
            // Штампованные стойки между второй дверью и багажником и в торце крыши.
            for (bool End:{false,true})
                Grid(*Paint,12,26,[&](double U,double V)
                {
                    const double X=End ? std::lerp(-168.2-19.*V,-177.7-17.2*V,U) :
                        std::lerp(-99.1-3.47*V,-104.1-2.2*V,U);
                    const double Fold=std::sin(U*std::numbers::pi);
                    return Vertex({X,S*(std::lerp(59.46,74.6,V)+1.31*V*(1.-V)+1.38*Fold),
                        std::lerp(140.25,94.68,V)},U,V);
                },S>0);
        }
    }
    if (Panel<0 || Panel==14) Screen(true,*Glass,*Paint,*Trim);
    for (int I=10;I<=13;++I)
        if (Panel<0 || Panel==I) Side(I%2 ? 1 : -1,I>11,*Glass,*Trim);
    ClassicSedans::HardwareNormals(*Paint);
    ClassicSedans::HardwareNormals(*Trim);
    for (std::size_t I=0;I<Parts.size();++I) Parts[I]=Storage[I].View(Parts[I].Material);
    return true;
}
}
