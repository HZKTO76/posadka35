// №84. Сцена продолжается с положения героев у стойки из №83.
#pragma once
#include "PosadkaPriceProps.h"
#include "PosadkaPriceCraft.h"

namespace PosadkaPrice
{
inline PosadkaStory::Handset::Mesh Part(int I)
{
    if (I==PosadkaWharf::Hatch)
    {
        auto M=PosadkaWharf::Part(I);
        Desk::Frost(M);
        return M;
    }
    if (I<Selector) return PosadkaWharf::Part(I);
    switch (I)
    {
    case Selector:return Desk::Intercom();
    case Keycap:return Desk::Key();
    case CallLight:return Desk::Indicator(false);
    case LiveLight:return Desk::Indicator(true);
    case Recorder:return Desk::Dictaphone();
    case RecordLight:return Desk::Recording();
    default:return {};
    }
}
}
