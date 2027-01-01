// №84. Два звонка селектора, красная лампа вызова и зелёная лампа открытого канала.
#pragma once
#include "PosadkaPricePose.h"
#include "PosadkaWharfStage.h"
namespace PosadkaPrice
{
using PosadkaFirst::Shot;
inline float Leaving(const Take& V)
{
    if (V.Pick!=2) return 0.f;
    if (V.Now==Phase::Source) return PosadkaFace::Ramp(float(V.T),9.15f,10.90f);
    return 1.f;
}
inline Point Place(const Take& V,int I)
{
    namespace W=PosadkaWharf;
    if (I==W::Bronze) return {58.,-12.,95.};
    if (I==W::Drive) return V.Signal==2 ? Point{38.,37.,95.}:Point{47.,28.,95.};
    if (I==Keycap) return {0.,0.,-.3*KeyTravel(V)};
    auto P=W::Shift(I,1.,V.Clock);
    if (I==W::Shadow) P.Y-=17.*Leaving(V);
    return P;
}
inline double Turn(const Take&,int I){return I==PosadkaWharf::Bronze ? -13.:0.;}
inline double Pitch(const Take&,int){return 0.;}
inline bool Visible(const Take& V,int I)
{
    if (I==PosadkaWharf::Shadow) return Leaving(V)<1.f;
    if (I==RecordLight) return V.Pick==1 && ((V.Now==Phase::Source && V.T>=.474) ||
        V.Now==Phase::Listen || (V.Now==Phase::After && V.T<17.64));
    if (I==CallLight)
    {
        if (V.Now!=Phase::Listen || (V.Matched && V.T>=V.Hit+.12)) return false;
        return (V.T>=1.05 && V.T<1.59) || (V.T>=3.45 && V.T<4.10);
    }
    if (I==LiveLight) return V.Live();
    return I>=0 && I<Total;
}
template<class Light> inline constexpr auto Lights()
{
    // Сохраняем положение лампы на стойке и холодный свет со стороны воды.
    auto L=PosadkaWharf::Lights<Light>();
    L[4]={{53.,57.,107.},.15f,1.f,.49f,6.f,24.f,false};
    L[6]={{53.,54.,107.},1.f,.08f,.027f,5.f,23.f,false};
    return L;
}
inline float Dimmer(const Take& V,int I)
{
    if (I==4) return Visible(V,LiveLight) ? 1.f:0.f;
    if (I==6) return Visible(V,CallLight) ? 1.f:0.f;
    if (I==5) return .4f;
    if (I==1) return .71f;
    return 1.f;
}

inline Shot Camera(const Take& V)
{
    const double K=PosadkaFace::Ramp(LocalTime(V),0.f,3.f);
    const auto Portrait=[&](bool Friend,int Cut,double Angle)
    {
        const auto M=Where(V,Friend);
        return Shot{{78.-8.*K,M.Y+Angle,154.+4.*K},{5.,M.Y,160.},61.,Cut};
    };
    const auto Window=[&](int Cut)
    {
        return Shot{{-38.+10.*K,6.,160.},{198.,-9.,156.},47.,Cut};
    };
    const auto Host=[&](int Cut)
    {
        return Shot{{74.+7.*K,34.,142.},{236.,122.,148.},65.,Cut};
    };
    const auto Tape=[&](int Cut)
    {
        return Shot{{26.+4.*K,-62.,119.},{46.,-42.,95.},49.,Cut};
    };
    switch (V.Now)
    {
    case Phase::Entry:
        switch (V.Part())
        {
        case 0:return {{-187.+41.*K,167.,162.},{85.,16.,131.},74.,791};
        case 1:return Portrait(false,792,-24.);
        case 2:return Window(793);
        case 3:return {{22.+3.*K,-23.,118.},{58.,-12.,109.+2.*K},77.,794};
        case 4:return Portrait(true,795,32.);
        default:return Portrait(false,796,12.);
        }
    case Phase::Choice:return {{101.,-4.,149.},{4.,1.,143.},83.,797};
    case Phase::Source:
        switch (V.Part())
        {
        case 0:return V.Pick==1 ? Tape(798):Portrait(false,798,-19.);
        case 1:return Portrait(true,799,42.);
        case 2:return Window(800);
        default:return Portrait(false,801,V.Pick==1 ? -38.:27.);
        }
    case Phase::Listen:
        if (V.T<2.18) return {{103.,-4.,146.+7.*K},{4.,0.,142.},83.,802};
        return {{37.,41.+3.*K,141.},{51.5,57.5,100.},51.,803};
    case Phase::After:
        switch (V.Part())
        {
        case 0:return Portrait(true,804,21.);
        // На словах «твой долг» остаёмся с Утюгом, которого Гоша исключил из сделки.
        case 1:return {{102.-24.*K,26.-21.*K,163.},{6.,-39.-6.*K,160.5},49.,805};
        case 2:return {{100.-8.*K,-56.,154.},{4.,9.,148.},79.,806};
        case 3:return Portrait(false,807,-39.);
        case 4:return V.Matched ? Shot{{32.+3.*K,40.,116.},{54.,58.,100.},47.,808}:Host(808);
        default:return V.Pick==1 ? Portrait(true,809,29.):Portrait(false,809,-24.);
        }
    case Phase::Review:return {{-176.,-68.,176.},{140.,44.,134.},77.,810};
    default:return {};
    }
}
}
