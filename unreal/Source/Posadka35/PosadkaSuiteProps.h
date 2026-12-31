// №60. Регистрация и ночной номер последовательно занимают одну площадку.
// Сантиметры UE. Положение каждой карты согласовано с кончиком пальца.
#pragma once
#include "PosadkaSuiteRun.h"
#include "PosadkaFirstCamera.h"
#include <algorithm>

namespace PosadkaSuite
{
enum Prop {DeskShell,SuiteShell,Counter,Table,VCard,SCard,Offer,Together,Apart,VPhone,SPhone,Total};

inline PosadkaFirst::Point CardAt(const Take& V,bool Friend)
{
    const bool Drawing=V.Now==Phase::Card && V.Utug==Friend;
    const double U=Drawing ? std::clamp(V.T-.8,0.,1.):double(bool(V.Seen&(Friend ? 2:1)));
    return {54.-10.*U*U*(3.-2.*U),Friend ? 46.:-46.,96.15};
}

inline PosadkaFirst::Point PhoneAt(bool Friend){return {49.,Friend ? 47.:-47.,74.9};}

inline PosadkaFirst::Point Place(const Take& V,int Item)
{
    switch (Item)
    {
    case VCard:case SCard:
    {
        auto P=CardAt(V,Item==SCard);P.Z-=.15;return P;
    }
    case Offer:case Together:case Apart:return {78.,0.,101.};
    case VPhone:case SPhone:
    {
        auto P=PhoneAt(Item==SPhone);P.Z-=.9;return P;
    }
    default:return {};
    }
}

inline bool Visible(const Take& V,int Item)
{
    if (V.InRoom()) return Item==SuiteShell || Item==Table ||
        (V.Pick==2 && (Item==VPhone || Item==SPhone));
    if (Item==DeskShell || Item==Counter || Item==VCard || Item==SCard) return true;
    return Item==(V.Now==Phase::Answer ? (V.Pick==1 ? Together:Apart):Offer);
}
}
