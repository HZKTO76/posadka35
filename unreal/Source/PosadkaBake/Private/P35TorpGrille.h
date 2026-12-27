// Узкая решётка 2114. Воздухозаборник отрывается отдельно от капота,
// эмблема повторяет наклон передней кромки и движется вместе с ней.
#pragma once
#include "P35TorpOptics.h"

namespace PosadkaBake::TorpGrille
{
using Coachwork::FrontTrim::Finish;
using Coachwork::FrontTrim::Match;
using Vintage::Grid;
using TorpOptics::Tau;
constexpr Finish Dark{0x010101,.87f,.01f},Frame{0x070809,.51f,.02f},Edge{0x15181a,.35f,.09f},
    Fin{0x313334,.43f,.45f},Tube{0x161819,.48f,.37f},Steel{0x696f76,.32f,.59f},
    Chrome{0xc8cece,.18f,.85f},Blue{0x030819,.15f,.26f};

inline FVertex Vertex(double X,double Y,double Z,Finish F)
{
    FVertex P{{float(X),float(Y),float(Z)},{},{},{}};
    Vintage::FinishVertex(P,F);
    return P;
}

inline double Width(double Z)
{
    const double EdgeY=TorpOptics::Outline(false,0.,std::clamp((Z-56.5)/10.,0.,1.)).Y;
    return std::min(26.46+.55*(Z-55.5),EdgeY-.15);
}

inline FVertex Face(double Y,double Z,double D,Finish F)
{
    return Vertex(206.79-.245*(Z-55.5)-.00112*Y*Y-D,Y,Z,F);
}

inline void Intake(FRefinedSection& M)
{
    struct Lip {double Inset,D;Finish F;};
    constexpr Lip Rows[]={{0.,1.98,Dark},{0.,-.02,Frame},{.09,-.25,Edge},
        {.24,-.34,Edge},{.48,-.32,Frame},{.64,-.15,Frame},
        {.74,.53,Dark},{.89,3.32,Frame},{1.21,5.94,Dark}};
    constexpr double Low=55.5,High=61.75;
    for (int K=0;K<4;++K)
    {
        const auto Profile=[&](int First,int Last)
        {
            Grid(M,K%2 ? 12 : 30,Last-First,[&](double U,double V)
            {
                const auto R=Rows[First+int(std::lround(V*(Last-First)))];
                const double T=K==0 ? 0. : K==1 ? U : K==2 ? 1. : 1.-U;
                const double Z=std::lerp(Low+R.Inset,High-R.Inset,T);
                const double Y=(Width(Z)-R.Inset)*(K==0 ? 2.*U-1. : K==1 ? 1. : K==2 ? 1.-2.*U : -1.);
                return Face(Y,Z,R.D,R.F);
            });
        };
        Profile(0,4); Profile(4,8);
    }
    Grid(M,30,6,[](double U,double V)
    {
        const double Z=std::lerp(56.42,60.84,V);
        return Face((Width(Z)-1.)*(2.*U-1.),Z,5.89,Dark);
    });
    // Частые вертикальные рёбра теплообменника за тремя плоскими трубками.
    Grid(M,172,4,[](double U,double V)
    {
        const bool Peak=std::lround(U*172.)%2;
        return Face(50.1*(U-.5),56.91+V*3.48,Peak ? 3.13 : 3.43,Peak ? Fin : Dark);
    });
    for (double Z:{57.07,58.69,60.13})
        Grid(M,24,4,[&](double U,double V)
        {
            return Face(53.6*(U-.5),Z+.27*(V-.5),2.72+.52*std::pow(V*2.-1.,2.),V==.5 ? Fin : Tube);
        });
    for (int S:{-1,1})
    {
        for (int J=0;J<2;++J)
            Grid(M,6,5,[&](double U,double V)
            {
                const double H=std::lerp(56.04,61.23,V);
                const double A=S*(21.84+2.82*J+.08*(H-58.6));
                return Face(A+.59*(U-.5),H,1.66+2.31*std::pow(2.*U-1.,4.),U>.29 && U<.7 ? Tube : Dark);
            });
    }
}

// Эмаль лежит в хромированном ободке. В локальной касательной плоскости
// овала X убывает по мере подъёма к лобовому стеклу.
inline FVertex Badge(double Y,double H,double Offset,Finish F)
{
    const double Z=69.13+.69*H;
    const double X=200.79-.982*(Z-69.13)-.19*std::max(0.,Z-69.55)-.018*std::abs(Y);
    const auto P=TorpOptics::Aperture({X+Offset*.715,Y,Z+Offset*.699});
    return Vertex(P.X,P.Y,P.Z,F);
}

inline void Crest(FRefinedSection& M)
{
    struct Ring {double R,H;Finish F;};
    constexpr Ring Rows[]={{1.,-.16,Frame},{1.,.067,Frame},{.985,.138,Steel},
        {.953,.20,Chrome},{.904,.23,Chrome},{.874,.18,Steel},{.857,.159,Blue},
        {.72,.17,Blue},{.38,.21,Blue},{.012,.23,Blue}};
    Grid(M,52,int(std::size(Rows))-1,[&](double U,double V)
    {
        const auto R=Rows[int(std::lround(V*(std::size(Rows)-1)))];
        return Badge(4.87*R.R*std::cos(U*Tau),2.13*R.R*std::sin(U*Tau),R.H,R.F);
    });
    const auto P=std::uint32_t(M.Vertices.size()-53);
    for (unsigned J=1;J<51;++J) M.Indices.insert(M.Indices.end(),{P,P+J+1,P+J});
    // Ладья с парусом, мачтой и двумя загнутыми оконечностями.
    struct Rail {double Y,A,B;};
    const auto Stripe=[&](auto const& Path)
    {
        Grid(M,int(std::size(Path))-1,2,[&](double U,double V)
        {
            const auto R=Path[int(std::lround(U*(std::size(Path)-1)))];
            return Badge(R.Y,std::lerp(R.A,R.B,V),V==.5 ? .365 : .26,V==.5 ? Chrome : Steel);
        });
    };
    constexpr Rail Hull[]={{-3.21,.17,.37},{-2.91,-.24,.33},{-2.25,-.71,-.28},
        {-1.14,-1.13,-.62},{0.,-1.28,-.69},{1.28,-1.12,-.58},{2.21,-.73,-.31},{2.91,-.14,.18}};
    constexpr Rail Sail[]={{-1.97,-.31,-.18},{-1.45,.32,.49},{-.47,1.13,1.36},
        {-.16,-.42,1.45},{.12,-.53,1.43},{.4,-.37,1.27},{1.16,.12,.88},{1.88,.13,.39}};
    Stripe(Hull); Stripe(Sail);
}

inline bool Original(const FVertex& V)
{
    const auto [X,Y,Z]=Vintage::Point(V);
    if (X<200. || Z<55. || Z>62.5 || std::abs(Y)>34.5) return false;
    return Match(V,.31,.48) || Match(V,.34,.27) || Match(V,.46,.02) ||
        Match(V,.4,.6) || Match(V,.9,0.) || Match(V,.28,.22) || Match(V,.28,.84) ||
        Match(V,.18,.84) || Match(V,.3,.6) || Match(V,.19,.63) ||
        (std::abs(Y)<4. && Match(V,.23,0.));
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel!=-1 && Panel!=1 && Panel!=7) return true;
    const auto It=std::find_if(Parts.begin(),Parts.end(),[](const FSection& P){return P.Material==1;});
    if (It==Parts.end() || Parts.size()!=Storage.size()) return false;
    auto& M=Storage[It-Parts.begin()];
    if (Panel!=1)
    {
        if (Panel==7) M={};
        else if (!Vintage::Remove(M,Original)) return false;
        Intake(M);
    }
    if (Panel!=7) Crest(M);
    *It=M.View(1);
    return true;
}
}
