// ВАЗ-2114. Вставки в узкую решётку панели 7. Штатный короб с его
// посадочными гранями, трубками и пластинами радиатора остаётся за ними.
#pragma once
#include "P35TorpGrille.h"
#include "P35TorpBody.h"

namespace PosadkaBake::TorpGrilleKit
{
using Coachwork::FrontTrim::Finish;
using TorpGrille::Width;
using Vintage::Grid;
constexpr Finish ABS{0x070809,.46f,.04f},Graphite{0x1c1f21,.32f,.44f},
    Steel{0x666d74,.24f,.76f},Silver{0xe0e3e2,.16f,.88f},
    Lattice{0x090a0b,.38f,.29f},Red{0xea0702,.24f,.09f},Wine{0x780301,.29f,.20f};

// Положительная глубина уходит в проём. Наружная форма рассчитывается
// только для новых деталей. На входе штатная решётка уже отформована.
inline FVertex At(double Y,double Z,double Depth,Finish F)
{
    const auto P=TorpBody::Form(Vintage::Point(TorpGrille::Face(Y,Z,Depth,F)));
    return TorpGrille::Vertex(P.X,P.Y,P.Z,F);
}

inline void Rim(FRefinedSection& M)
{
    struct Edge {double Inset,Depth; Finish Surface;};
    constexpr Edge Lip[]={{.115,-.236,Steel},{.15,-.378,Steel},{.22,-.449,Silver},
        {.415,-.447,Silver},{.465,-.387,Steel},{.49,-.26,Steel}};
    // Тонкая накладка на наружный валик. Узлы на обоих концах каждой
    // стороны повторяют штатный контур, включая расширение к капоту.
    for (int K=0;K<4;++K)
        Grid(M,K%2 ? 12 : 30,5,[&](double U,double V)
        {
            const auto R=Lip[std::lround(V*5.)];
            const double T[]={0.,U,1.,1.-U},W[]={2.*U-1.,1.,1.-2.*U,-1.};
            const double Z=std::lerp(55.5+R.Inset,61.75-R.Inset,T[K]);
            return At((Width(Z)-R.Inset)*W[K],Z,R.Depth,R.Surface);
        });
}

inline void Slats(FRefinedSection& M)
{
    // Скобы держат обе планки за тёмную тыльную полку.
    for (double Y:{-10.75,10.75})
        Grid(M,6,12,[&](double U,double V)
        {
            const double A=TorpOptics::Tau*V;
            return At(Y+.19*std::sin(A),56.08+5.09*U,1.12+.49*std::cos(A),ABS);
        });

    struct Slice {double H,D; Finish Surface;};
    constexpr Slice Profile[]={{-.28,1.03,ABS},{-.375,.48,ABS},{-.375,.13,Graphite},
        {-.34,-.05,Steel},{-.26,-.141,Silver},{-.14,-.182,Silver},{.135,-.182,Silver},
        {.25,-.14,Silver},{.33,-.036,Steel},{.355,.087,Steel},{.335,.32,ABS},
        {.25,1.03,ABS},{-.28,1.03,ABS}};
    // Скруглённые торцы загибаются в посадочный паз под внутренней губой.
    for (double Height:{57.7,59.54})
        for (int Span:{0,1})
            Grid(M,52,Span ? 1 : 11,[&](double U,double V)
            {
                const auto R=Profile[Span ? 11+int(V) : std::lround(V*11.)];
                const double T=2.*U-1.,End=Coachwork::Step(.84,1.,std::abs(T));
                const double Z=Height+R.H*(1.-.15*End);
                return At((Width(Z)-.57)*T,Z,R.D+.82*End,R.Surface);
            });
}

// Шестигранная просечка. Соседние ячейки имеют общие координаты
// наружных рёбер. На верхней и нижней полках остаются половинки сот.
inline void Honeycomb(FRefinedSection& M)
{
    struct Node { double Y,H; };
    constexpr Node Hex[]={{2,0},{1,1},{-1,1},{-2,0},{-1,-1},{1,-1}};
    struct Row {double Radius,Depth; Finish F;};
    constexpr Row Profile[]={{1.,.79,Lattice},{.94,.67,Graphite},{.874,.68,Graphite},
        {.83,.76,Lattice},{.83,1.29,ABS},{1.,1.29,ABS}};
    for (int I=-15;I<=15;++I)
        for (int J=-3;J<=3;++J)
        {
            if ((I+J)%2) continue;
            Node P[6],Center{};
            int N=0;
            for (const auto& Q:Hex)
            {
                const double Y=std::clamp(3.*I+Q.Y,-46.,46.);
                const double H=J+Q.H;
                if (std::abs(H)>3.) continue;
                P[N++]={Y,H};
                Center.Y+=Y;
                Center.H+=H;
            }
            Center.Y/=N; Center.H/=N;
            // Отдельные нормали на наружном скосе и торце сохраняют
            // светлую грань даже там, где соты обрезаны наполовину.
            constexpr int Cuts[]={0,1,4,5};
            for (int K=0;K<N;++K)
                for (int Pass=0;Pass<3;++Pass)
                    Grid(M,1,Cuts[Pass+1]-Cuts[Pass],[&](double U,double V)
                    {
                        const auto Q=P[(K+int(U))%N];
                        const auto R=Profile[std::lround(std::lerp(Cuts[Pass],Cuts[Pass+1],V))];
                        const double Z=58.625+.83*std::lerp(Center.H,Q.H,R.Radius);
                        const double W=(Width(Z)-.635)/46.;
                        return At(W*std::lerp(Center.Y,Q.Y,R.Radius),Z,R.Depth,R.F);
                    });
        }
}

// Скошенная вставка из красной эмали на отдельной подложке. Два
// торца подложки заходят внутрь сетки, без крепления к фарам и капоту.
inline void Accent(FRefinedSection& M)
{
    const auto Layer=[&](double W,double H,double Back,double Face,Finish Side,Finish Top)
    {
        const auto P=[&](double U,double V,double Inset,double D,Finish F)
        {
            const double Z=(H-Inset)*(2.*V-1.)*(1.14-.28*U);
            return At(-18.4+(W-Inset)*(2.*U-1.)+.72*Z,58.65+Z,D,F);
        };
        for (int K=0;K<4;++K)
            Grid(M,K%2 ? 1 : 8,2,[&](double U,double V)
            {
                const double A[]={U,1.,1.-U,0.},B[]={0.,U,1.,1.-U};
                return P(A[K],B[K],V==1. ? .082 : 0.,V==0. ? Back : V==.5 ? Face+.07 : Face,
                         V==1. ? Top : Side);
            });
        Grid(M,8,1,[&](double U,double V){return P(U,V,.082,Face,Top);});
        Grid(M,8,1,[&](double U,double V){return P(U,V,0.,Back,Side);},true);
    };
    Layer(4.92,1.02,1.14,.04,ABS,Graphite);
    Layer(4.58,.73,.09,-.154,Wine,Red);
}

inline bool Apply(int Style,FRefinedSection& Trim)
{
    if (Style==0) return true;
    if (Style<1 || Style>2 || Trim.Indices.empty()) return false;
    if (Style==1)
    {
        Rim(Trim);
        Slats(Trim);
    }
    else
    {
        Honeycomb(Trim);
        Accent(Trim);
    }
    return true;
}
}
