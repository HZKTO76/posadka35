// №93, «Жертва Царёва». Через месяц тот же бокс, место у второго монитора пустует.
#pragma once
#include "PosadkaBogStage.h"
#include "PosadkaStayPose.h"
#include "PosadkaStaySound.h"

namespace PosadkaStay
{
using PosadkaSummit::Take;
inline constexpr int Handset=int(PosadkaBog::Count),Count=Handset+5;
inline int Message(const Take& V)
{
    const double Ms=V.StayTime()*1000.+.001;
    if (Ms<Foley::OrderMs) return 0;
    if (Ms<3000+Foley::ResultMs) return 1;
    if (!V.ShareRun || Ms<3000+Foley::CopyMs) return 2;
    return V.Known && Ms>=3000+Foley::RomaMs ? 4:3;
}
inline bool Visible(const Take& V,int J)
{
    if (!V.AtStay() || J<0) return false;
    // Комната, колонки и компьютер остаются, экран компьютера погашен.
    return J<=int(PosadkaBog::Driver) || J==Handset || J==Handset+Message(V);
}
inline PosadkaFirst::Shot Camera(const Take& V)
{
    const double T=V.StayTime()+1.e-6;
    if (T<.96) return {{-247.+9.*T,-123.,149.},{-34.,3.,114.},71.,1122};
    if (T<2.53) return {{-40.+T,26.-T,117.},{-26.,24.,91.},42.,1123};
    if (T<3.43) return {{-4.,53.,134.},{-44.,13.,152.},53.,1124};
    if (T<4.67) return {{-12.,49.,109.},{-27.,27.,92.8},47.,1125};
    if (T<5.88) return {{-27.3,24.,111.},{-26.,24.,91.},58.,1126};
    if (T<6.66 || (T<7.54 && !(V.ShareRun && V.Known)))
        return {{-166.+6.*(T-6.),-184.,119.},{-58.,-27.,108.},81.,1127};
    if (T<7.54) return {{-28.,24.,120.},{-26.,24.,91.},42.,1128};
    // Держим глаза в кадре от взгляда на спинку до поворота на звук клаксона.
    const double U=PosadkaSummit::Smooth((T-7.54)/1.28);
    return {{-88.-14.*U,-87.,155.},{-60.-6.*U,-16.+14.*U,146.+15.*U},47.,1129};
}
inline float Headlights(double T)
{
    return float(PosadkaSummit::Smooth((T-7.62)/.57)*(1.-PosadkaSummit::Smooth((T-8.39)/.58)));
}
}
