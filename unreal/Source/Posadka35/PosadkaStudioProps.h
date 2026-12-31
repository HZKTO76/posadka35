// №51. Стол с пультом и аппаратная в см UE, начало рукоятки на штифте.
#pragma once
#include "PosadkaStudioRun.h"
#include "PosadkaFirstCamera.h"

namespace PosadkaStudio
{
enum Prop {Room,Desk,Left,Right,Card,Solo,Total};
inline PosadkaFirst::Point Place(const Take& V,int Item)
{
    switch (Item)
    {
    case Left:
    case Right:return {47.+14.*V.Fader(Item==Right),Item==Right ? 18.:-18.,101.};
    case Card:
    case Solo:return {56.,54.,100.};
    default:return {};
    }
}
}
