// №93. Конец маршрута определяется решением у конвоя.
// Общая ось обеих площадок направлена к оцеплению.
#pragma once
#include "PosadkaCrossPose.h"

namespace PosadkaCross
{
using PosadkaSummit::Take;
using PosadkaSummit::Phase;
using PosadkaSummit::Smooth;
using PosadkaFirst::Shot;

inline Shot Camera(const Take& V)
{
    const double T=V.Now==Phase::LastFrame ? 6.:V.T+1.e-6;
    if (V.Now==Phase::Arrival && T<3.)
    {
        const double A=Smooth(T/3.);
        if (V.DealMade) return {{-187.+31.*A,-604.,198.},{230.,-252.,112.},79.,1060};
        return {{-566.+92.*A,-172.,231.-44.*A},{93.,-67.,119.},57.,1061};
    }
    // При длинной паузе не перескакивать на начало движения камеры.
    if (V.Now==Phase::Select)
    {
        const double D=std::sin(T*1.0471975512);
        if (V.DealMade) return {{328.,-90.+4.*D,149.},{0.,0.,138.},48.,1062};
        return {{228.,-238.+3.*D,149.},{0.,20.,139.},49.,1063};
    }
    if (V.Now==Phase::Confirm)
        return {{186.,-24.,144.},{5.,0.,143.},65.,1064};
    const bool Second=T>=3.;
    const bool Friend=V.Now==Phase::Arrival ? T<6.:Second==V.Split;
    const double U=Smooth((T-(Second ? 3.:0.))/3.);
    if (Friend) return {{147.-13.*U,8.,158.},{7.,-45.,160.5},38.,1065};
    if (!V.DealMade && V.Now==Phase::Answer && !V.Split && V.Pick==2)
        return {{-174.+28.*U,-286.,241.},{15.,38.,133.},53.,1066};
    return {{154.-21.*U,-34.,159.},{4.,44.,165.},39.,1067};
}

template<class Light> inline constexpr auto LampsOutside()
{
    // 0–5 портик, 6–7 мост. Последние три источника общие.
    return std::array<Light,13>{{
        {{-285.,-199.,181.},1.f,.49f,.19f,1320.f,524.f,false},
        {{-285.,199.,181.},1.f,.49f,.19f,1320.f,524.f,false},
        {{-75.,-153.,276.},1.f,.74f,.49f,1490.f,476.f,false},
        {{-75.,153.,276.},1.f,.74f,.49f,1490.f,476.f,false},
        {{1120.,385.,515.},.61f,.73f,1.f,24500.f,1850.f,false},
        {{1120.,-870.,515.},.55f,.71f,1.f,21300.f,1680.f,false},
        {{-360.,-50.,562.},1.f,.62f,.31f,38400.f,1650.f,false},
        {{2040.,-50.,562.},1.f,.61f,.34f,36600.f,1890.f,false},
        {{862.,-227.,159.},1.f,.064f,.023f,14500.f,1360.f,false},
        {{937.,-507.,159.},.048f,.24f,1.f,23500.f,1590.f,false},
        {{381.,157.,339.},.64f,.8f,1.f,7400.f,1010.f,false},
        {{-1040.,3030.,485.},.32f,.59f,1.f,87000.f,3760.f,false},
        {{1078.,7003.,562.},1.f,.57f,.25f,68200.f,3180.f,false}
    }};
}
inline float Power(const Take& V,int J)
{
    if (J==8 || J==9)
    {
        const double S=std::sin((V.Clock-V.ArrivalAt)*5.6)*(J==8 ? 1.:-1.);
        return float(.04+.96*Smooth((S-.18)/.82));
    }
    if (J>=11) return V.DealMade ? 0.f:1.f;
    return (J==10 || ((J<6)==V.DealMade)) ? 1.f:0.f;
}
}
