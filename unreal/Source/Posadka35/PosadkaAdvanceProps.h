#pragma once
#include "PosadkaAdvanceRun.h"
#include "PosadkaFirstCamera.h"
namespace PosadkaAdvance
{
enum Prop {Room,Bench,Woofer,Kit,Slip,Live,Total};
inline PosadkaFirst::Point Place(const Take& V,int Item)
{
    switch (Item)
    {
    case Woofer:return {75.,-32.,92.};
    case Kit:return {73.,32.,92.};
    case Slip:
    {
        const double U=V.Now==Phase::Answer ? std::clamp((V.T*1000.-SlideMs)/SlideDurationMs,0.,1.):1.;
        return {45.,(V.Pick==1 ? -1.:1.)*(32.+46.*(1.-U*U*(3.-2.*U))),92.};
    }
    default:return {};
    }
}
}
