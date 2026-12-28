// ВАЗ-2170 до рестайлинга. Общая наружная поверхность маски, колпака
// фары и носка крыла. Положение задаётся в сантиметрах от осей кузова.
#pragma once
#include "P35TenFront.h"

namespace PosadkaBake::PrioraFront
{
using Coachwork::V3;
using Coachwork::Step;
using Coachwork::FrontTrim::Finish;
using Vintage::Grid;
using Vintage::Point;
using FifteenFront::Sheet;
using TorpGrille::Vertex;
using TorpOptics::Seal;
using TorpOptics::Case;
using TorpOptics::Polish;
using TorpOptics::Dull;
using TorpOptics::Clear;
using TorpOptics::Tau;
using TenFront::Steel;
using TenFront::Nickel;
using TenFront::Soot;
using TenFront::Yellow;
using TenFront::Amber;
using TenFront::Outside;
using TenFront::Split;
using TenFront::Hinge;
using TenFront::Width;

constexpr double Base=56.30,Inner=43.25,Tip=47.15,Peak=70.64,Corner=66.55,High=77.30;
constexpr double Junction=(Split-Base)/(High-Base);

inline double Face(double A,double Z)
{
    const double D=Z-Base;
    const double X=212.54-.00197*A*A-D*(.308+.0123*D);
    // Плавный загиб угла с сохранением среза нижнего листа крыла.
    const double R=std::max(0.,(A-57.)/(Outside-57.));
    const double End=212.54-.00197*Outside*Outside-D*(.308+.0123*D);
    const double Upper=std::max(0.,Z-Split);
    return X+(TenFront::Face(Outside,Z)-End)*R*R*R-.076*Upper*Upper;
}
inline double Edge(double V)
{
    const double R=std::max(0.,(V-Junction)/(1.-Junction));
    return Outside-(Outside-Peak)*(1.-std::sqrt(std::max(.0001,1.-.9999*R*R)))/.99;
}
inline double Inboard(double V) {return Inner+(Tip-Inner)*(.48*V+.52*V*V);}
inline double Brow(double U) {return Corner+(High-Corner)*std::sin(.25*Tau*U);}
inline V3 Lens(double U,double V)
{
    const double Y=std::lerp(Inboard(V),Edge(V),U),Z=std::lerp(Base,Brow(U),V);
    return {Face(Y,Z),Y,Z};
}

struct Lamp
{
    int S;
    FRefinedSection& Trim;
    FRefinedSection& Light;
    FRefinedSection& Glass;
    int Style;
    static constexpr Finish Dim{0x14161a,.33f,.31f},Carbon{0x070809,.42f,.17f},
        Bright{0xe6ecee,.17f,.75f},Iris{0x637789,.13f,.46f},Gold{0xff7608,.17f,.26f},
        Honey{0xffb33a,.14f,.33f},Chrome{0xbfc9d0,.17f,.84f};
    FVertex At(double A,double Z,double D,Finish F) const
    {
        return Vertex(Face(A,Z)-D,S*(A-D*.62*Step(73.,80.,A)),Z,F);
    }
    FVertex Map(double U,double V,double D,Finish F) const
    {
        const auto P=Lens(U,V);
        return At(P.Y,P.Z,D,F);
    }
    static FVertex UV(FVertex V,double U,double T)
    {
        V.UV[0]=float(U); V.UV[1]=float(1.-T); return V;
    }

    void Shell() const
    {
        // Под стеклом непрерывный чёрный бутил, отформованный бортик
        // и общий поддон с насечками между чашками дальнего и ближнего.
        struct Row {double W,D;Finish F;};
        constexpr Row R[]={{.10,8.75,Case},{0.,.72,Seal},{.10,.19,Seal},
            {.29,.02,Case},{.48,.02,Seal},{.58,.16,Steel},{.72,.31,Chrome},
            {.93,1.1,Polish},{1.26,3.25,Steel},{1.42,6.92,Nickel}};
        for (int K=0;K<4;++K)
            Grid(Trim,K%2 ? 28 : 40,9,[&](double U,double V)
            {
                const auto T=R[std::lround(V*9.)];
                const double A=K==0 ? U : K==1 ? 1. : K==2 ? 1.-U : 0.;
                const double B=K==0 ? 0. : K==1 ? U : K==2 ? 1. : 1.-U;
                const double X=std::lerp(A,1.-A,T.W/34.);
                return Map(X,std::lerp(B,1.-B,T.W/(Brow(X)-Base)),T.D,
                    Style==2 && T.W>.5 ? Dim : T.F);
            },S<0);
        Grid(Trim,46,20,[&](double U,double V)
        {
            const double Rib=std::cos(Tau*23.*U)*std::cos(Tau*10.*V);
            return Map(U,V,6.63+.17*Rib,Style==2 ? Carbon : Rib>0. ? Steel : Dull);
        },S<0);
        Grid(Trim,20,12,[&](double U,double V){return Map(U,V,8.65,Case);},S>0);
        Grid(Glass,48,30,[&](double U,double V)
        {
            const double A=std::lerp(U,1.-U,.37/34.);
            const double B=std::lerp(V,1.-V,.37/(Brow(A)-Base));
            const double D=.04+10.8*U*(1.-U)*V*(1.-V);
            return UV(Map(A,B,-D,Clear),U,V);
        },S<0);
    }

    void Reflector(bool Low) const
    {
        const double Y=Low ? 67.3 : 53.85,Z=Low ? 63.85 : 62.75;
        const double W=Low ? 6.36 : 6.04,H=Low ? 6.37 : 5.54;
        const bool Projector=Style==2 && Low;
        // Внешняя юбка уходит в поддон, узкий ободок и ступени рельефа
        // отражателя видны через гладкий поликарбонатный колпак.
        struct Row {double R,D;Finish F;};
        constexpr Row Lip[]={{1.035,7.23,Nickel},{1.039,3.04,Dull},{1.029,1.44,Steel},
            {1.01,.85,Polish},{.991,.66,Bright},{.953,.61,Chrome},{.937,.68,Steel},
            {.922,.87,Nickel},{.91,1.06,Polish}};
        Grid(Trim,48,8,[&](double U,double V)
        {
            const auto T=Lip[std::lround(8.*V)];
            return At(Y+W*T.R*std::cos(Tau*U),Z+H*T.R*std::sin(Tau*U),T.D,
                Style==2 && T.R>1. ? Dim : Style==1 && T.R<1. && T.R>.93 ? Bright : T.F);
        },S<0);
        Grid(Trim,64,12,[&](double U,double V)
        {
            const double R=.91-.755*V;
            const double Arc=std::cos(Tau*32.*U),Facet=Arc*std::cos(Tau*6.*V);
            const double D=1.06+5.1*(1.-R*R/(.91*.91))+.095*Facet*std::sin(Tau*.5*V);
            return At(Y+W*R*std::cos(Tau*U),Z+H*R*std::sin(Tau*U),D,
                Projector ? Dim : Arc>0. ? Chrome : Facet>0. ? Steel : Polish);
        },S<0);
        const double Radius=Projector ? 3.66 : Low ? 1.84 : 1.43;
        constexpr Row Rim[]={{1.02,6.35,Case},{1.04,3.15,Steel},{1.,2.83,Nickel},
            {.97,2.68,Chrome},{.86,2.71,Polish},{.81,2.94,Case},{.74,3.04,Dull}};
        Grid(Trim,36,6,[&](double U,double V)
        {
            const auto T=Rim[std::lround(V*6.)];
            return At(Y+Radius*T.R*std::cos(Tau*U),Z+Radius*T.R*std::sin(Tau*U),
                T.D-(Projector ? 1.43*Step(0.,.25,V) : 0.),T.F);
        },S<0);
        Grid(Light,36,9,[&](double U,double V)
        {
            const double R=std::cos(1.564*V),A=R*std::cos(Tau*U),B=R*std::sin(Tau*U);
            return UV(At(Y+.755*Radius*A,Z+.755*Radius*B,
                (Projector ? 1.57 : 3.01)-(Projector ? 1.38 : 1.02)*std::sin(1.564*V),
                Projector ? Iris : TorpOptics::Bulb),.5+.5*A,.5+.5*B);
        },S<0);
        const auto Cap=std::uint32_t(Light.Vertices.size()-37);
        for (unsigned I=1;I<35;++I)
            Light.Indices.insert(Light.Indices.end(),{Cap,Cap+I+(S>0),Cap+I+(S<0)});
    }

    void Turn() const
    {
        // Повторитель находится над обеими секциями и сужается к центру.
        Grid(Trim,48,12,[&](double U,double V)
        {
            const double Y=54.6+19.66*U;
            const double Top=Y>Peak ? High-1.18-.105*(Y-Peak)*(Y-Peak) : Brow((Y-Tip)/(Peak-Tip))-1.18;
            const double Z=std::lerp(68.51+1.98*Step(55.,66.,Y),Top,V);
            const double F=std::cos(24.*Tau*U),Arc=std::cos(6.*Tau*V);
            const double R=std::max(0.,1.-std::pow((Y-66.63)/8.,2.)-std::pow(2.*V-1.,2.));
            return At(Y,Z,.78+4.77*R+.155*F+.075*Arc,
                Style==2 && R<.25 ? Carbon : F>0. ? Chrome : Arc>.5 ? Polish : Steel);
        },S<0);
        struct Row {double R,D;Finish F;};
        constexpr Row Bulb[]={{2.01,5.84,Case},{2.,2.63,Steel},{1.86,2.15,Chrome},
            {1.67,2.18,Nickel},{1.53,2.36,Amber},{1.58,1.95,Gold},{1.51,1.62,Amber},
            {1.24,1.19,Gold},{.74,.93,Honey},{.36,.85,Gold},{.03,.82,Honey}};
        Grid(Trim,32,10,[&](double U,double V)
        {
            const auto T=Bulb[std::lround(V*10.)];
            return At(66.63+T.R*std::cos(Tau*U),73.04+T.R*std::sin(Tau*U),T.D,T.F);
        },S<0);
    }
    void Build() const {Shell(); Reflector(false); Reflector(true); Turn();}
};
}
