// Водоотвод под задним стеклом 21099 и 2110. Резина остаётся на
// кузове, а подвижная кромка обходит её на штатных петлях крышки.
#pragma once
#include "P35Vintage.h"

namespace PosadkaBake::SedanDeck
{
using Coachwork::V3;
struct Joint
{
    bool Ten;

    // Нижняя дуга стекла. Зазор до подвижного листа задан в см по X.
    V3 Sill(double Y) const
    {
        const double T=Y/(Ten ? 69.5 : 69.42),Q=T*T;
        return {(Ten ? -147.14 : -146.39)+2.78*Q,Y,Ten ? 102.04+.5*Q : 98.89-1.78*Q*Q};
    }

    // Матовая резина с вогнутым каналом. Короткая передняя губка
    // входит в нижний профиль уплотнителя, не залезая на полотно.
    void Drain(FRefinedSection& Trim) const
    {
        Vintage::Grid(Trim,80,8,[&](double U,double V)
        {
            const double Y=(Ten ? 59.38 : 60.12)*(2.*U-1.),T=Y/60.,Q=T*T;
            const auto P=Sill(Y);
            const double Z=Ten ? 102.80-.67*Q : 100.17-.60*Q-.40*Q*Q;
            const double H=Z-.11;
            const double L=P.Z+.15;
            const double X=P.X-1.;
            // У 2110 боковой фальц опускается ниже дна водостока.
            const double Notch=Ten ? .72*Coachwork::Step(55.,57.7,std::abs(Y)) : 0.;
            const V3 Profile[]={{X-.58+Notch,Y,Z-1.18},{X+.24,Y,Z-1.18},{X+.32,Y,H-.23},
                {X+.39,Y,H-.05},{X+.49,Y,H},{X+.60,Y,std::lerp(H,L,.12)},
                {X+.83,Y,std::lerp(H,L,.85)},{X+.97,Y,L},{X+.97,Y,L-.88}};
            const auto B=Profile[std::lround(8.*V)];
            FVertex Out{{float(B.X),float(Y),float(B.Z)},{},{},{}};
            Vintage::FinishVertex(Out,{0x040506,.58f,.02f});
            return Out;
        },true);
    }

    // Сохраняем кривизну и шаг рядов основного листа до последних
    // 8 см. У 2110 сетка боковой завальцовки имеет обратную UV-ось.
    void Fold(FRefinedSection& Paint,std::size_t Start=0) const
    {
        std::vector<FVertex> Edge;
        for (auto I=Start;I<Paint.Vertices.size();++I)
        {
            auto& V=Paint.Vertices[I];
            const auto [X,Y,Z]=Vintage::Point(V);
            if (X< -151.9 || X> -142. || Z<98. || std::abs(Y)>59.71) continue;
            const bool Return=Ten && std::abs(V.Normal[1])>.5;
            const double Row=Ten && !Return ? 1.-V.UV[1] : V.UV[1];
            const double W=1.-(Ten ? 6.5 : 12.)*(1.-Row);
            if (W<1.e-5) continue;
            const double T=Y/60.,Q=T*T;
            const double Old=Ten ? -143.16+.27*Coachwork::Step(0.,60.,std::abs(Y)) : -143.085+.56*Q;
            const double Offset=(W>.9999 ? X : Old)-(Sill(Y).X-1.);
            V.Position[0]-=float(W*Offset);
            if (!Ten) V.Position[1]-=float(std::copysign(.14*W*Coachwork::Step(56.,59.5,std::abs(Y)),Y));
            V.Position[2]-=float(W*Offset*(Ten ? .079+.019*Q : .039));
            if (W>.9999 && !Return) Edge.push_back(V);
        }
        std::sort(Edge.begin(),Edge.end(),[](const auto& A,const auto& B){return A.Position[1]<B.Position[1];});
        Edge.erase(std::unique(Edge.begin(),Edge.end(),[](const auto& A,const auto& B)
            {return A.Position[1]==B.Position[1];}),Edge.end());
        if (Edge.size()<2) return;
        Vintage::Grid(Paint,int(Edge.size())-1,5,[&](double U,double V)
        {
            auto P=Edge[std::lround(U*(Edge.size()-1))];
            const auto K=std::lround(V*5.);
            constexpr float Run[]={0,.07f,.121f,.13f,.054f,-.36f};
            constexpr float Drop[]={0,.017f,.08f,.22f,.38f,.49f};
            P.Position[0]+=Run[K];
            P.Position[2]-=Drop[K];
            return P;
        },true);
    }
};
}
