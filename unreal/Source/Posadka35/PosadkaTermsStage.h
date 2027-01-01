// №92. Все планы диалога остаются с одного края дороги.
// Смотрим через плечо собеседника, на выборе оставляем обоих друзей.
#pragma once
#include "PosadkaTermsPose.h"

namespace PosadkaTerms
{
inline PosadkaFirst::Shot Camera(const Take& V)
{
    using Shot=PosadkaFirst::Shot;
    const double T=V.Clock;
    const auto C=Where(V,2);
    const auto X=Where(V,0);
    const auto U=Where(V,1);
    if (T<2.15) return {{C.X-282.+13.*T,-364.,C.Z+105.+23.*T},{C.X,-338.,C.Z+117.},64.,1011};
    if (T<4.74) return {{183.+28.*T,-146.,231.-18.*T},
        {X.X+45.,(X.Y+C.Y)*.5,19.},69.,1012};
    if (T<7.) return {{186.+17.*(T-4.74),-211.,59.},{500.,-206.,29.},67.,1013};
    const double A=V.ResultAge();
    const auto Friends=[&](int Id)->Shot
    {
        return {{344.,-363.,61.},{434.,-111.,57.},54.,Id};
    };
    if (V.Pick==2)
    {
        if (A<1.57) return {{398.,-255.,71.},{515.,-141.,62.},47.,1019};
        if (A<3.92) return {{157.+12.*A,-277.,57.},{414.,-96.,54.},52.,1020};
        return {{-20.+9.*A,-245.,126.-3.*A},{437.,-227.,-6.},65.,1021};
    }
    if (V.Pick==1 && A+1.e-6>=3.5) return Friends(1022);
    if (V.Now==Scene::Choose || V.Now==Scene::Confirm)
        return {{78.,-241.,84.},{447.,-205.,27.},60.,1017};
    const double D=std::min(V.T,3.);
    const int Speaker=V.Cue().Actor;
    if (Speaker==2)
        return {{397.+D*2.,-183.,57.},{C.X+9.,-325.,C.Z+161.},44.,1014};
    if (Speaker==1)
        return {{361.-4.*D,-223.,67.},{U.X,-81.,U.Z+156.},43.,1015};
    if (V.Pick==1) return {{348.+6.*D,-225.,58.},{500.,-148.,46.},54.,1018};
    return {{400.+3.*D,-223.,62.},{X.X,-122.,X.Z+159.},42.,1016};
}
inline auto Lights(const Take& V)
{
    auto Still=V.Start;
    Still.Clock+=V.Clock;
    auto Lamps=PosadkaClash::Lights(Still);
    // Отражённый свет маяка, затем один короткий импульс в плане реакции.
    const double A=V.ResultAge();
    // К моменту встречи свет из салона вне кадра. Переносим мягкий
    // отблеск от светлой боковины к козырьку капитана.
    if (V.Clock>4.74)
        Lamps[1]={{524.,-217.,64.},.91f,.92f,1.f,292.f,215.f};
    const auto G=Grip(V);
    if (V.Pick==2 && A+1.e-6>=1.25 && A+1.e-6<1.31)
        Lamps[0]={{G.X-3.,G.Y-21.,G.Z+6.},1.f,.56f,.18f,1450.f,262.f};
    return Lamps;
}
}
