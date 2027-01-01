// №93. Три предварительных исхода при распаде дуэта. После ответа
// инициатива остаётся у Царёва. Смена точки съёмки не меняет водителя.
#pragma once
#include "PosadkaApartPose.h"
#include "PosadkaStairsStage.h"

namespace PosadkaApart
{
inline PosadkaFirst::Shot Camera(const Take& V)
{
    using PosadkaSummit::Smooth;
    const double T=V.ApartTime()+1.e-6;
    const auto A=Where(V,false),B=Where(V,true);
    if (T<1.14)
    {
        auto C=PosadkaStairs::Camera(V);
        C.Cut=1097;
        return C;
    }
    // Кивок Царёва. Только в третьей сцене Утюг отвечает кивком.
    if (T<2.31)
        return {{204.,-69.+40.*(T-1.14),158.},{12.,0.,143.},53.,1098};
    if (V.Pick==1)
    {
        if (T<4.23)
            return {{A.X+163.,-296.,125.},{A.X*.58,4.,107.},69.,1099};
        if (T<6.58)
            return {{142.,-96.,151.},{1.,-49.,151.},56.,1100};
        // Сначала видны ладони на переднем плане, затем пустой промежуток.
        const double D=Smooth((T-6.58)/2.42);
        return {{428.-68.*D,-667.-104.*D,192.+145.*D},{A.X*.47,-3.,105.},73.,1101};
    }
    if (V.Pick==2)
    {
        if (T<4.08)
            return {{A.X+175.,-204.,96.},{A.X+8.,42.,133.},62.,1102};
        if (T<5.22)
            return {{934.,-137.,136.},{A.X+8.,A.Y,121.},55.,1103};
        if (T<5.76)
            return {{146.,-134.,162.},{5.,-50.,151.},50.,1104};
        if (T<7.24)
        {
            // На втором касании Царёв опускает голову с плеча на бетон.
            const double D=Smooth((T-5.83)/.85);
            return {{945.+37.*D,-56.-25.*D,68.-19.*D},{710.,112.,44.-29.*D},51.,1105};
        }
    }
    else if (T<5.22)
        return {{319.-411.*Smooth((T-2.96)/2.05),-242.,163.},{0.,-57.,145.},49.,1107};
    // Друзья расходятся в разные стороны. Оба остаются в кадре.
    const double D=Smooth((T-5.22)/3.78);
    return {{320.+53.*D,-606.-260.*D,226.+213.*D},{(A.X+B.X)*.5,12.,81.},76.,1106};
}
inline float Flash(const Take& V)
{
    if (!V.AtApart() || V.Pick!=2) return 0.f;
    const double Age=V.ApartTime()-Shot;
    if (Age< -1.e-6) return 0.f;
    return Age+1.e-6<V.StairsStep ? 1.f:float(1.-PosadkaSummit::Smooth(Age/.064));
}
}
