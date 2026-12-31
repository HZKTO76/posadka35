// №49. Время в секундах. Договор и отметка лежат на разных листах.
#pragma once
#include "PosadkaContractRun.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaContract
{
enum Prop {Office,Desk,Form,Slip,Pen,Press,Disc,Phone,Ink,FirstSign,SecondSign,Total};
inline double Move(double T)
{
    const auto U=std::clamp(T,0.,1.);
    return U*U*(3.-2.*U);
}
inline double Slide(const Take& V)
{
    if (V.Now!=Phase::Stamp || !V.Marked) return 0.;
    return 28.*Move((V.T-V.Pull)/.25)*(1.-Move((V.T-3.15)/.60));
}
inline bool Show(const Take& V,int Item)
{
    switch (Item)
    {
    case Phone:return V.Public;
    case Ink:return V.Stamped || (V.Now==Phase::Stamp && V.Marked && V.T+1.e-6>=2.5);
    case FirstSign:return V.Now==Phase::Review || (V.Now==Phase::Answer && V.T+1.e-6>=4.5);
    case SecondSign:return V.Pair() && (V.Now==Phase::Review || V.T+1.e-6>=6.5);
    default:return true;
    }
}
inline PosadkaFirst::Point Place(const Take& V,int Item)
{
    switch (Item)
    {
    case Form:return {54.,8.,96.};
    case Slip:return {54.+Slide(V),-19.,96.};
    case Pen:return {48.,23.,96.};
    case Press:
        if (V.Now==Phase::Stamp)
        {
            const double Down=Move((V.T-2.25)/.25)*(1.-Move((V.T-2.64)/.41));
            return {75.,-15.,111.-(V.Marked ? 14.92:15.)*Down};
        }
        return {53.,39.,96.};
    case Disc:return {53.,-51.,96.};
    case Phone:return {53.,-35.,96.};
    case Ink:return {47.+Slide(V),-15.,96.10};
    case FirstSign:return {46.,12.5,96.10};
    case SecondSign:return {46.,3.5,96.10};
    default:return {};
    }
}
}
