// №59 «Общак». Координаты в см UE относительно мастерской из №52.
// На калькуляторе три возможных показания. Переключается видимость, сетки
// не перестраиваются. Ключ лежит на смете и движется с ней под пальцем.
#pragma once
#include "PosadkaFundRun.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaFund
{
enum Prop {Room,Bench,Cashbox,Key,Ledger,Save,Club,Share,Total};

inline double Slide(const Take& V)
{
    const double U=V.Now==Phase::Review ? 1.:
        V.Now==Phase::Answer ? std::clamp((V.T-2.4)/1.2,0.,1.):0.;
    return (V.Pick==1 ? 12.:-9.)*U*U*(3.-2.*U);
}
inline PosadkaFirst::Point Place(const Take& V,int Item)
{
    switch (Item)
    {
    case Cashbox:return {75.,-32.,92.};
    case Key:return {54.,32.+Slide(V),92.68};
    case Ledger:return {64.5,32.+Slide(V),92.};
    case Save:case Club:case Share:return {72.,0.,96.5};
    default:return {};
    }
}
inline bool Visible(const Take& V,int Item)
{
    const bool Agreed=V.Now==Phase::Review || (V.Now==Phase::Answer && V.T+1.e-6>=.68);
    return Item<Save || Item==(Agreed && V.Pick==3 ? Share:Agreed && V.Pick==2 ? Club:Save);
}
}
