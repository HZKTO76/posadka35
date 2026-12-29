// Опорные точки свадебного Утюга из utug_cine.json в покое, до применения позы.
// У Царёва та же развёртка лица и столько же вершин. Проверки P35H недостаточно.
#pragma once
#include "PosadkaRig.h"

namespace PosadkaUtug
{
inline bool IsWitness(const PosadkaRig::Model& Rig)
{
    using namespace PosadkaRig;
    const auto& Suit=Rig.Parts[Body];
    const auto& Head=Rig.Parts[Face];
    if (Suit.Rest.size()!=16782 || Suit.Index.size()!=86439 || Head.Rest.size()!=18322)
        return false;
    // Метры. Допуск 0,5 мм сохраняет запас для округления при запекании.
    const auto Near=[](Vec Point,Vec Reference) {
        return (Point+Reference*(-1.f)).Size2()<=.0005f*.0005f;
    };
    const Vec Mid=(Rig.Centers[0]+Rig.Centers[1])*.5f;
    return Near(Rig.Centers[0],{.028505f,1.659290f,.134785f}) &&
        Near(Rig.Centers[1],{-.032394f,1.658628f,.135998f}) &&
        Near(Head.Rest[893].P+Mid*(-1.f),{.001376f,-.030834f,.047889f});
}
}
