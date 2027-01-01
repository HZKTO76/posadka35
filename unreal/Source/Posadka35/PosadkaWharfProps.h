// №83. Движение относительно общей геометрии в сантиметрах UE.
// Диск и статуэтка идут последними, их положение зависит от рук героев.
#pragma once
#include "PosadkaFirstCamera.h"

namespace PosadkaWharf
{
enum Prop { Study,Quay,Counter,Lamp,Archive,Hatch,Passage,Door,Host,Shadow,Bronze,Drive,Total };

inline PosadkaFirst::Point Shift(int I,double Open,double Clock)
{
    const double F=std::clamp(Open,0.,1.);
    // Сначала освобождается проём, затем Гоша наклоняется на свет.
    if (I==Door) return {0.,117.*F,0.};
    if (I==Host)
    {
        const double T=std::clamp((1.-F)/.55,0.,1.);
        return {6.*T*T*(3.-2.*T),0.,.27*std::sin(1.54*Clock)};
    }
    if (I==Shadow) return {0.,2.4*std::sin(.79*Clock)+.8*std::sin(1.67*Clock),0.};
    return {};
}
}
