// №93. Последний взнос. Ход двухстоечного подъёмника в см, время от первого кадра мастерской.
#pragma once
#include "PosadkaLegacyKeys.h"
#include "PosadkaTwoYearsStage.h"

namespace PosadkaLegacy
{
enum Piece {Bay,Arms,Board,First,Second,Count};
inline constexpr double Contact=3.78,Stop=4.12,Droop=3.0;
inline double Lift(double T)
{
    // Трапеция скорости штока с разгоном 0,24 и торможением 0,16 с.
    const double U=std::clamp(T,1.64,Stop);
    if (U<1.88) return 14.*(Contact-1.76-(U-1.64)*(U-1.64)/.48);
    if (U<3.96) return 14.*(Contact-U);
    return 14.*(Contact-4.04+(Stop-U)*(Stop-U)/.32);
}
inline double Offset(double T,int J,bool Imported=false)
{
    // Пятый узел локальной версии — руль. Штатные узлы 5–8 — тормоза.
    if (J && !(Imported && J==5)) return std::max(0.,Lift(T));
    const double U=T-3.98;
    if (U<=0.) return Lift(T)+Droop;
    if (U>=1.) return 0.;
    // Нагрузка перешла с лап на пружины. При отрыве совпадают высота и скорость.
    const double R=std::clamp((1.-U)*5.,0.,1.);
    return std::exp(-8.*U)*(.2175*std::cos(16.*U)-.656875*std::sin(16.*U))*R*R*(3.-2.*R);
}
inline bool Moves(int I){return I==Arms || I==First || I==Second;}
template<class Prop> inline Prop Motion(double T,int I)
{
    if (I==Arms) return {{0.,0.,Lift(T)}};
    if (I==First || I==Second) return {Keys::Pivot(I==Second),0.,Keys::Angle(T,I==Second)};
    return {};
}
inline PosadkaFirst::Shot Camera(double T)
{
    if (T+1.e-6<1.8) return {{508.+6.*T,121.+4.*T,152.},{520.,232.,152.5},43.,1134};
    if (T+1.e-6<4.16)
    {
        const double U=T-1.8;
        return {{352.+6.*U,-283.-17.*U,39.-5.*U},{565.,-178.,30.+.69*Offset(T,1)},48.,1135};
    }
    const double U=T-4.16;
    return {{303.-25.*U,-525.-17.*U,96.+11.*U},{617.,-92.,79.},56.,1136};
}
inline PosadkaFirst::Point Lamp(int I)
{
    constexpr PosadkaFirst::Point P[]={{473.,-302.,248.},{734.,52.,269.},{922.,-189.,191.},
        {544.,177.,192.},{394.,74.,156.},{566.,-271.,63.},{714.,-271.,63.}};
    return P[I];
}
inline constexpr float Blink=.17f;
inline float Power(double T,int I)
{
    constexpr float Gain[]={.014f,1.45f,.024f,.14f,.021f};
    if (I<0) return 0.f;
    return I<5 ? Gain[I]:Blink*PosadkaTwoYears::Indicator(T+5.50);
}
}
