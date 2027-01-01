// №85. Пентхаус. Поворот катушек определяется длиной протянутой ленты.
#pragma once
#include "PosadkaGracePose.h"
#include <array>

namespace PosadkaGrace
{
using PosadkaFirst::Shot;
inline Point Place(const Take& V,int I)
{
    if (I==Supply) return SupplyHub;
    if (I==Takeup) return TakeupHub;
    if (I==Keycap) return {0.,0.,-.3*KeyTravel(V)};
    if (I==Host) return {0.,0.,.26*std::sin(1.41*V.Clock)};
    return {};
}
inline double Turn(const Take& V,int I)
{
    if (I!=Supply && I!=Takeup) return 0.;
    // 19,05 см/с. При остановке перед меткой слышен исходный разговор.
    const double Center=V.First()+.25;
    double T=0.;
    if (V.Now==Phase::Listen) T=V.Hit>=0. ? V.Hit:V.T;
    if (V.Now==Phase::After || V.Ready())
        T=V.Matched ? Center+(V.Ready() ? 3.:std::min(V.T,3.)):ListenSeconds;
    return (Center-T)*19.05*57.29577951308232/(I==Supply ? SupplyRadius:TakeupRadius);
}
inline double Pitch(const Take&,int){return 0.;}
inline bool Visible(const Take&,int I){return I>=0 && I<Total;}
template<class Light> inline constexpr auto Lights()
{
    return std::array<Light,8>{{
        {{69.,-84.,129.},1.f,.61f,.29f,180.f,252.f,false},
        {{53.,53.,244.},1.f,.79f,.57f,382.f,284.f,false},
        {{286.,123.,190.},1.f,.63f,.32f,285.f,206.f,false},
        {{220.,-100.,210.},.29f,.55f,1.f,645.f,431.f,false},
        {{149.,217.,170.},1.f,.49f,.19f,484.f,317.f,false},
        {{556.,0.,198.},.29f,.44f,.85f,4500.f,1500.f,false},
        {{-148.,-69.,193.},.35f,.49f,1.f,430.f,358.f,false},
        {{102.,6.,174.},1.f,.79f,.63f,96.f,211.f,false}
    }};
}
inline float Dimmer(const Take&,int){return 1.f;}
inline Shot Camera(const Take& V)
{
    const double K=PosadkaFace::Ramp(LocalTime(V),0.f,3.f);
    const auto Portrait=[&](bool Friend,int Cut,double Angle)
    {
        const auto M=Where(V,Friend);
        return Shot{{93.-16.*K,M.Y+Angle,159.+4.*K},{5.,M.Y,160.},61.,Cut};
    };
    const auto Owner=[&](int Cut)
    {
        return Shot{{85.+14.*K,28.,145.},{235.,126.,142.},66.,Cut};
    };
    const auto DeckView=[&](int Cut)
    {
        return Shot{{35.+8.*K,43.,174.},{65.,44.,100.},57.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        switch (V.Part())
        {
        case 0:return {{-186.+36.*K,-135.,165.},{160.,19.,135.},75.,811};
        case 1:return Portrait(false,812,-21.);
        case 2:return Owner(813);
        case 3:return {{83.,-175.+29.*K,170.},{271.,87.,145.},66.,814};
        case 4:return Portrait(true,815,32.);
        default:return Portrait(false,816,12.);
        }
    case Phase::Choice:return {{109.,-4.,143.},{4.,1.,144.},82.,817};
    case Phase::Source:
        switch (V.Part())
        {
        case 0:return Portrait(false,818,-34.);
        case 1:return V.Pick==1 ? Owner(819):Portrait(true,819,34.);
        case 2:return DeckView(820);
        default:return Portrait(V.Pick==2,821,V.Pick==2 ? 38.:-25.);
        }
    case Phase::Listen:
        if (V.T<1.95) return {{106.,-8.,153.},{4.,0.,144.},83.,822};
        return {{39.,40.+4.*K,150.},{57.,59.,100.},54.,823};
    case Phase::After:
        switch (V.Part())
        {
        case 0:return {{92.-14.*K,-37.+19.*K,162.},{5.,-44.,160.5},57.,824};
        case 1:return Portrait(false,825,-31.);
        case 2:return Owner(826);
        case 3:return {{113.,-61.+13.*K,155.},{5.,6.,146.},77.,827};
        case 4:return DeckView(828);
        default:return Portrait(true,829,35.);
        }
    case Phase::Review:return {{-181.,60.,193.},{177.,29.,126.},78.,830};
    default:return {};
    }
}
}
