// №62. Стол «Севера». Сантиметры UE. +X к дальней кромке бумаги, +Y вправо.
#pragma once
#include "PosadkaTourRun.h"
#include "PosadkaFirstCamera.h"
#include <algorithm>
#include <cmath>

namespace PosadkaTour
{
enum Prop {Restaurant,Breakfast,Poster,Cell,Ledger,StubA,StubB,Stamp,Imprint,Smudge,Booking,Total};

// Верх подпружиненной ручки. В момент удара кассета садится на бумагу.
inline PosadkaFirst::Point Head(const Take& V)
{
    const double Rise=V.Now==Phase::Stamp ? std::abs(V.T-Take::Beat)-Take::Window:.30;
    const double U=std::clamp(Rise/.30,0.,1.);
    return {50.,62.,84.+3.*U*U*(3.-2.*U)};
}

inline PosadkaFirst::Point Place(const Take& V,int Item)
{
    switch (Item)
    {
    case Poster:return {54.,39.,74.};
    case Cell:return {49.,-6.,74.};
    case Ledger:case Booking:return {57.,11.,74.};
    case StubA:return {50.,62.,74.};
    case StubB:return {58.,62.,74.};
    case Stamp:
    {
        auto P=Head(V);
        P.Z-=9.92;
        return P;
    }
    case Imprint:case Smudge:return {50.,62.,74.08};
    default:return {};
    }
}

inline bool Visible(const Take& V,int Item)
{
    // До третьей реплики совместной проверки кассовые стикеры закрывают фамилии.
    if (Item==Booking)
        return !(V.Pick==3 && (V.Now>Phase::Joint || (V.Now==Phase::Joint && V.Part()>=2)));
    return Item>=0 && Item<Total && (Item!=Imprint || V.Slip==1) && (Item!=Smudge || V.Slip==2);
}
}
