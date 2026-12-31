// Указатель по рекомендуемому пути. Все расстояния в метрах.
// По умолчанию стрелка опережает машину на 12 м по ломаной. У финиша и за пределами
// коридора указывает на саму цель, оставляя игроку выбор улицы.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>

namespace PosadkaStreetGuide
{
template<class Node>
struct Hint
{
    Node Ahead;
    double Metres;
    bool OnRoute;
};

template<class Node>
inline Hint<Node> Guide(std::span<const Node> Route,double X,double Y,double Reach=12.)
{
    if (Route.empty()) return {};
    const int Last=int(Route.size())-1;
    constexpr double Lane=8.;
    const auto Goal=Route[Last];
    const Hint<Node> Bearing{Goal,std::hypot(Goal.X-X,Goal.Y-Y),false};
    if (!(Bearing.Metres>Reach)) return Bearing;
    int Segment=0;
    double Best=Lane*Lane,Remain=0.;
    for (int I=1;I<=Last;++I)
    {
        const auto A=Route[I-1],B=Route[I];
        const double Dx=B.X-A.X,Dy=B.Y-A.Y,Square=Dx*Dx+Dy*Dy;
        if (Square<1.e-8) continue;
        const double U=std::clamp(((X-A.X)*Dx+(Y-A.Y)*Dy)/Square,0.,1.);
        const double Px=A.X+Dx*U-X,Py=A.Y+Dy*U-Y;
        const double Gap=Px*Px+Py*Py;
        if (Gap>Best) continue;
        Best=Gap;Segment=I;Remain=std::sqrt(Square)*(1.-U);
    }
    if (!Segment) return Bearing;
    double Left=0.;
    Node Aim=Goal;
    for (int I=Segment;I<=Last;++I)
    {
        const auto A=Route[I-1],B=Route[I];
        const double Dx=B.X-A.X,Dy=B.Y-A.Y,Len=std::hypot(Dx,Dy);
        if (Len<1.e-4) continue;
        const double Next=Left+(I==Segment ? Remain:Len);
        if (Left<Reach && Next>=Reach)
        {
            const double Fraction=(Next-Reach)/Len;
            Aim={B.X-Dx*Fraction,B.Y-Dy*Fraction};
        }
        Left=Next;
    }
    if (std::hypot(Aim.X-X,Aim.Y-Y)<.25) return Bearing;
    return {Aim,Left+std::sqrt(Best),true};
}

template<class Node,std::size_t Size>
inline Hint<Node> Guide(const Node (&Route)[Size],double X,double Y,double Reach=12.)
{
    static_assert(Size>=2);
    return Guide(std::span<const Node>(Route),X,Y,Reach);
}
}
