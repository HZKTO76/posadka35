// Пара каркасных очистителей в парковочном положении. На разных ВАЗах
// лобовые стёкла отличаются наклоном и кривизной. Считаем длины в см.
#pragma once
#include "P35HeatedGlass.h"
#include "../../Posadka35/PosadkaLineup.h"

namespace PosadkaBake::Windscreen
{
using HeatedGlass::Sheet;
using HeatedGlass::Finish;
inline constexpr Finish Rubber{0x020303,.62f,.01f},Arm{0x0c0f12,.38f,.31f},
    Spring{0x25272a,.33f,.53f},Pin{0x656967,.26f,.81f};

inline bool Attach(int Id,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage,
                   Sheet::Sampler Surface=nullptr)
{
    auto Metal=Parts.size(),Glass=Metal;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        if (Parts[K].Material==1) Metal=K;
        if (Parts[K].Material==2) Glass=K;
    }
    Sheet Screen;
    Screen.Surface=Surface;
    if (Metal==Parts.size() || Glass==Parts.size() || !Screen.Read(Storage[Glass],true)) return false;
    const auto Across=Screen.Sample(1.,.91)-Screen.Sample(0.,.91);
    const auto Rise=Screen.Sample(.5,1.)-Screen.Sample(.5,0.);
    const double W=std::sqrt(Across.Dot(Across)),H=std::sqrt(Rise.Dot(Rise));
    if (W<128. || W>154. || H<55. || H>100.) return false;

    auto& M=Storage[Metal];
    const bool Eight=PosadkaLineup::Samara(Id);
    // У универсала щётки в исходной панели отсутствуют. На седане 2106
    // к этому моменту уже установлены светлые поводки.
    if (Id!=0) Vintage::Remove(M,[&](const FVertex& V)
    {
        using Coachwork::FrontTrim::Match;
        const auto [X,Y,Z]=Vintage::Point(V);
        if (std::abs(Y)>59. || X<(Eight ? 94. : 79.) || X>(Eight ? 106. : 87.) ||
            Z<(Eight ? 92. : 95.) || Z>104.) return false;
        return (V.Color[0]==3 && Match(V,.50,0.)) || (Id==1 ?
            V.Color[0]==146 && Match(V,.23,.88) : V.Color[0]==4 && Match(V,.40,.30));
    });
    const auto At=[&](double X,double Y,double D,Finish F)
    {
        return Screen.At(.5+X/W,1.-Y/H,-D,F);
    };
    const auto Link=[&](double A,double B,double C,double D,double Z0,double Z1,
                        double Width,double Height,Finish F,int Steps)
    {
        const double Length=std::hypot(C-A,D-B);
        Vintage::Grid(M,Steps,10,[&](double U,double V)
        {
            const double Angle=2.*std::numbers::pi*V;
            const double R=Width*std::cos(Angle)/Length;
            return At(std::lerp(A,C,U)-(D-B)*R,std::lerp(B,D,U)+(C-A)*R,
                      std::lerp(Z0,Z1,U)+Height*std::sin(Angle),F);
        });
    };
    const auto Axle=[&](double X,double Y,double Z,double Radius,double Top,Finish F)
    {
        Vintage::Grid(M,16,5,[&](double U,double V)
        {
            const double A=2.*std::numbers::pi*U;
            const double R=Radius*(V<.8 ? 1. : V<1. ? .84 : .04);
            return At(X+R*std::cos(A),Y+R*std::sin(A),std::lerp(Z,Top,std::min(V/.87,1.)),F);
        },true);
    };
    for (int Side:{-1,1})
    {
        const double Span=Eight ? 25.45 : 16.5;
        const double X=Side*(Eight ? 29. : 26.);
        const double Y=Eight ? 8.45 : 7.4;
        const double Root=X+(Eight ? 29. : 27.);
        const auto Height=[&](double T){ return Y-1.38*T; };
        const Finish Frame=Id==1 ? Vintage::Nickel : Arm;
        Link(X-Span,Height(-1.),X+Span,Height(1.),.38,.38,.29,.31,Rubber,36);
        Link(X-Span,Height(-1.),X+Span,Height(1.),.81,.81,.51,.22,Spring,36);
        for (double Sign:{-1.,1.})
        {
            const double Half=Sign*.54;
            for (double Tip:{Half-.34,Half+.34})
                Link(X+Tip*Span,Height(Tip),X+Half*Span,Height(Half),.87,1.48,.36,.25,Frame,6);
            Link(X+Half*Span,Height(Half),X,Y,1.51,2.08,.46,.32,Frame,8);
            Axle(X+Half*Span,Height(Half),1.29,.35,1.87,Pin);
        }
        Axle(Root,1.4,-.08,1.66,2.7,Rubber);
        Axle(Root,1.4,2.5,1.16,3.52,Frame);
        Axle(Root,1.4,3.45,.66,3.67,Pin);
        Link(Root,1.4,Root-9.,2.45,2.93,2.84,.95,.55,Frame,7);
        Link(Root-9.,2.45,X,Y,2.84,2.48,.56,.36,Frame,16);
        Axle(X,Y,1.9,.78,2.91,Frame);
        Axle(X,Y,2.84,.34,3.05,Pin);
    }
    Parts[Metal]=M.View(1);
    return true;
}
}
