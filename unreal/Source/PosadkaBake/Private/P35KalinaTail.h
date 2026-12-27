// ВАЗ-1118. Красный верхний и нижний рассеиватели, внутренний фонарь
// заднего хода и указатель поворота под общим изогнутым колпаком.
#pragma once
#include "P35KalinaPanels.h"

namespace PosadkaBake::KalinaTail
{
using KalinaShape::Finish;
using KalinaShape::Grid;
using KalinaShape::Metal;

constexpr double Tau=2.*std::numbers::pi;
constexpr Finish Seal{0x030405,.56f,.01f},Body{0x211016,.41f,.03f},Wine{0x360107,.23f,.16f},
    Ruby{0x940306,.21f,.21f},Scarlet{0xdf0706,.16f,.28f},Dark{0x33353a,.34f,.31f},
    Steel{0x66696c,.24f,.68f},Chrome{0xb6b7b5,.145f,.88f},Pearl{0xe2e3e0,.17f,.64f},
    Honey{0xffa91d,.17f,.34f},Amber{0xf06604,.21f,.21f},Clear{0xbec4ca,.16f,.08f};

struct Unit
{
    int S;
    FRefinedSection& Trim;
    FRefinedSection& Stop;
    FRefinedSection& Cover;
    static constexpr double Inside=.030,Outside=.847,Bottom=.085,Top=.8725;

    FVertex At(double U,double V,double D,Finish F) const
    {
        auto P=KalinaPanels::Tail(S,U,V);
        const double H=D+1.64*std::sin(std::numbers::pi*U)*std::sin(std::numbers::pi*V);
        P.X-=H*(1.-.48*U);
        P.Y+=S*H*U;
        return Metal(P,F);
    }
    static FVertex UV(FVertex P,double U,double V)
    {
        P.UV[0]=float(U);
        P.UV[1]=float(1.-V);
        return P;
    }

    // Перелом профиля в нижней части образует отдельную полосу катафота.
    void Housing() const
    {
        Grid(Trim,32,18,[&](double U,double V){return At(U,V,-4.73,Body);},S<0);
        struct Rim {double W,D; Finish F;};
        constexpr Rim Lip[]={{0.,-4.73,Body},{0.,-.21,Seal},{.01,.18,Seal},
            {.07,.32,Seal},{.16,.37,Seal},{.29,.36,Wine},{.38,.31,Wine},
            {.44,.205,Ruby},{.46,-.22,Wine}};
        for (int K=0;K<4;++K)
            Grid(Trim,K%2 ? 32 : 48,int(std::size(Lip))-1,[&](double T,double V)
            {
                const auto R=Lip[std::lround(V*(std::size(Lip)-1))];
                const double X=R.W/34.,Y=R.W/31.;
                const double U=K==0 ? std::lerp(X,1.-X,T) : K==1 ? 1.-X : K==2 ? std::lerp(1.-X,X,T) : X;
                const double W=K==0 ? Y : K==1 ? std::lerp(Y,1.-Y,T) : K==2 ? 1.-Y : std::lerp(1.-Y,Y,T);
                return At(U,W,R.D,R.F);
            },S>0);
        Grid(Cover,48,32,[&](double U,double V){return UV(At(U,V,.33,Clear),U,V);},S>0);

        // Красный кант с наружным отворотом на боковину крыла.
        for (int K=0;K<4;++K)
            Grid(Trim,K<2 ? 96 : K==2 ? 4 : 18,K<2 ? 8 : 36,[&](double T,double W)
            {
                const double U=K<2 ? std::lerp(Inside,Outside,T) :
                    K==2 ? std::lerp(.013,Inside,T) : std::lerp(Outside,.987,T);
                const double V=K==0 ? std::lerp(.014,Bottom,W) : K==1 ? std::lerp(Top,.986,W) : std::lerp(.014,.986,W);
                const double Rib=std::cos(Tau*T*(K<2 ? 48. : K==2 ? 2. : 9.));
                const bool Lower=V<Bottom-.006;
                const auto F=V<.024 || V>.96 || std::abs(V-Bottom)<.007 ? Wine :
                    Lower ? (Rib>0. ? Scarlet : Ruby) : Rib>0. ? Ruby : Wine;
                return At(U,V,.084+.024*Rib,F);
            },S>0);
    }

    // Окно белого света с радиусами в углах. Верхняя дуга быстрее
    // опускается к крылу, нижняя почти горизонтальна в проекции сбоку.
    static double Low(double T)
    {
        const double U=std::lerp(Inside,Outside,T);
        return .288+.043*U+.040*U*U+.017*std::pow(1.-T,36.)+.036*std::pow(T,22.);
    }
    static double High(double T)
    {
        const double U=std::lerp(Inside,Outside,T);
        return .64+.045*U-.005*U*U-.07*std::pow(U,5.)-.044*std::pow(1.-T,22.)-.122*std::pow(T,10.);
    }

    void RedLenses() const
    {
        for (bool Upper:{false,true})
            Grid(Stop,96,18,[&](double T,double H)
            {
                const double U=std::lerp(Inside,Outside,T);
                const double V=Upper ? std::lerp(High(T),Top,H) : std::lerp(Bottom,Low(T),H);
                const double Rib=std::cos(Tau*48.*T),Cut=std::cos(Tau*9.*H);
                const double A=(T-(Upper ? .392 : .453))*(Upper ? 4.2 : 3.46),B=(H-.51)*2.4;
                const double Focus=std::exp(-A*A-B*B);
                const double L=std::clamp(.14+.39*Focus+.18*Rib+.076*Cut+.18*std::sin(std::numbers::pi*H),0.,1.);
                const Finish Red{std::uint32_t((int(89.+160.*L)<<16)|(int(1.+11.*L*L)<<8)|int(4.+6.*L)),.18f,0.f};
                return UV(At(U,V,.112+.026*Rib+.009*Cut-.056*Focus,Red),U,V);
            },S>0);
    }

    FVertex Band(double T,double H,double D,Finish F) const
    {
        return At(std::lerp(Inside,Outside,T),std::lerp(Low(T),High(T),H),D,F);
    }

    void Chamber(bool Turn) const
    {
        constexpr double Divider=.382;
        const double Left=Turn ? Divider : 0.,Right=Turn ? 1. : Divider;
        const double Focus=Turn ? .443 : .525,Height=Turn ? .607 : .485;
        // Параболические секции с фасетками в металлизированном пластике.
        Grid(Trim,40,24,[&](double T,double V)
        {
            const double A=(T-Focus)*2.1,B=(V-Height)*2.;
            const double W=std::max(0.,1.-A*A-B*B);
            const double Flute=.072*std::cos(Tau*10.*T)+.046*std::cos(Tau*6.*V);
            const auto F=Flute<-.058 ? Steel : Flute>.047 ? Pearl : Chrome;
            return Band(std::lerp(Left,Right,T),V,-.81-3.12*W*W+Flute,F);
        },S>0);

        // Патрон и колба на оси секции. На поворотнике цвет даёт
        // янтарная колба, за рёбрами виден хромированный цоколь.
        const double X=std::lerp(Left,Right,Focus);
        const double U=std::lerp(Inside,Outside,X),V=std::lerp(Low(X),High(X),Height);
        struct Ring {double R,D; Finish F;};
        constexpr Ring Bulb[]={{1.48,-4.28,Dark},{1.48,-2.88,Steel},{1.39,-2.76,Chrome},
            {1.17,-2.74,Chrome},{1.04,-2.77,Dark},{.96,-2.66,Steel},{.99,-2.46,Chrome},
            {1.14,-2.26,Amber},{1.28,-1.94,Honey},{1.32,-1.6,Amber},{1.23,-1.18,Amber},
            {1.03,-.84,Honey},{.77,-.64,Amber},{.46,-.53,Honey},{.12,-.5,Honey}};
        Grid(Trim,32,int(std::size(Bulb))-1,[&](double T,double R)
        {
            const auto K=std::lround(R*(std::size(Bulb)-1));
            const auto P=Bulb[K];
            const auto F=Turn || K<7 ? P.F : K%3 ? Pearl : Chrome;
            return At(U+P.R*std::cos(Tau*T)/(Turn ? 29. : 36.),
                V+P.R*std::sin(Tau*T)/(Turn ? 29. : 34.),P.D,F);
        },S>0);
        const auto Cap=std::uint32_t(Trim.Vertices.size()-33);
        for (unsigned I=1;I<31;++I)
            Trim.Indices.insert(Trim.Indices.end(),{Cap,Cap+I+(S<0),Cap+I+(S>0)});
    }

    void Flutes() const
    {
        // Ободок, центральная перегородка и поперечные оптические
        // призмы. Между призмами оставлены просветы к двум чашам.
        struct Ridge {double X,D; Finish F;};
        constexpr Ridge Rib[]={{-.011,-1.14,Dark},{-.01,-.19,Steel},{-.008,.087,Chrome},
            {-.004,.174,Pearl},{.004,.174,Pearl},{.008,.087,Chrome},{.01,-.19,Steel},{.011,-1.14,Dark}};
        for (double X:{.011,.382,.989})
            Grid(Trim,7,28,[&](double T,double V)
            {
                const auto P=Rib[std::lround(7.*T)];
                return Band(X+P.X,V,P.D,P.F);
            },S>0);
        for (double Y:{.029,.971})
            Grid(Trim,64,7,[&](double T,double V)
            {
                const auto P=Rib[std::lround(7.*V)];
                return Band(T,Y+2.6*P.X,P.D,P.F);
            },S>0);
        for (int J=1;J<=9;++J)
            Grid(Trim,48,4,[&](double T,double V)
            {
                const double A=2.*V-1.,H=.016+.096*J+.023*std::sin(T*std::numbers::pi)+.012*A;
                return Band(.012+.976*T,H,.21-.132*A*A,A<-.6 ? Steel : A>.6 ? Chrome : Pearl);
            },S>0);
    }
};

inline void Build(int S,FRefinedSection& Trim,FRefinedSection& Stop,FRefinedSection& Cover)
{
    const Unit Lamp{S,Trim,Stop,Cover};
    Lamp.Housing();
    Lamp.RedLenses();
    Lamp.Chamber(false);
    Lamp.Chamber(true);
    Lamp.Flutes();
}
}
