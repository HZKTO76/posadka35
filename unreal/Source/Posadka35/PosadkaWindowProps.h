#pragma once
#include "PosadkaWindowRun.h"
#include "PosadkaFirstCamera.h"
namespace PosadkaWindow
{
enum Prop {Room,Table,Ledger,Slider,Torn,Phone,Cup,Total};
inline PosadkaFirst::Point Place(const Take& V,int Item)
{
    switch (Item)
    {
    case Ledger:return {61.,0.,100.};
    case Slider:return {67.-4.*V.Ruler(),0.,100.18};
    case Torn:return {60.,-28.,100.};
    case Phone:return {60.,28.,100.};
    case Cup:return {74.,48.,100.};
    default:return {};
    }
}
}
