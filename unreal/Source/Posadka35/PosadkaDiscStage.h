// Тот же стол, что в №85. Локальные координаты в сантиметрах.
#pragma once
#include "PosadkaGraceStage.h"
#include "PosadkaSummitRun.h"

namespace PosadkaDisc
{
enum Piece {Suite,City,Gallery,Table,Lamps,Host,Drive,ClockCase,Pendulum,Total};
using PosadkaFirst::Shot;
using PosadkaSummit::Take;
using PosadkaSummit::Phase;
inline constexpr int RoofLamps=14;
template<class Light> inline constexpr auto LampsInside()
{
    std::array<Light,10> L{};
    const auto Existing=PosadkaGrace::Lights<Light>();
    for (int I=0;I<int(Existing.size());++I) L[I]=Existing[I];
    L[8]={{175.,302.,198.},1.f,.61f,.26f,154.f,184.f,false};
    L[2]={{172.,78.,191.},1.f,.69f,.43f,305.f,204.f,false};
    L[9]={{53.,-22.,121.},1.f,.61f,.25f,862.f,214.f,false};
    return L;
}
inline double Swing(double T){return 7.8*std::sin(T*(6.28318530718/1.5));}

inline Shot Camera(const Take& V)
{
    const double T=V.T;
    const double A=PosadkaSummit::Smooth(std::fmod(T,3.)/3.);
    const auto Close=[&](bool Friend,int Id)
    {
        const double Sign=Friend ? -1.:1.;
        return Shot{{93.-16.*A,Sign*21.,161.+3.*A},{5.,Sign*47.,159.},57.,Id};
    };
    const auto Pair=[](int Id)->Shot {return {{126.,-5.,140.},{1.,-2.,144.},75.,Id};};
    switch (V.Now)
    {
    case Phase::Office:
        if (T<3.) return {{-188.+27.*A,-133.,164.},{153.,28.,137.},73.,1044};
        if (T<6.) return Close(false,1045);
        return Close(true,1046);
    case Phase::Choice:
        return {{169.,107.,158.},{208.,379.,162.},76.,1047};
    case Phase::Chime:
        if (T<1.22) return {{221.,264.+T*10.,197.},{208.,373.,195.},62.,1048};
        return {{117.,17.,145.},{9.,-39.,140.},73.,1049};
    case Phase::Grab:
        if (T<1.7) return Close(true,1050);
        if (T<4.56)
        {
            const double Raise=PosadkaSummit::Smooth((T-3.28)/1.35);
            const double Reach=PosadkaSummit::Smooth((T-2.4)/.6);
            return {{90.+3.*T,-4.,145.},{48.-10.*Reach,29.+9.*Reach,96.+21.*Raise},61.,1051};
        }
        if (V.DealMade) return Pair(1052);
        return {{82.+9.*A,7.,137.},{242.,130.,143.},59.,1053};
    case Phase::Leave:
        if (T<3.)
        {
            if (V.DealMade) return {{94.+16.*A,38.,151.},{241.,129.,145.},61.,1054};
            // Выстрел за кадром. Камера остаётся на реакции Царёва.
            return Close(false,1055);
        }
        if (T<6.) return Close(true,1056);
        return Pair(1057);
    default:return Pair(1057);
    }
}
}
