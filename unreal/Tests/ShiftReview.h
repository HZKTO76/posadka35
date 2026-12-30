// №26. Один журнал, общие кнопки для холста, поз и звуков. Время в 1/120 с.
#pragma once
#include "../Source/Posadka35/PosadkaShiftCues.h"
#include <cstdlib>
namespace ShiftReview
{
inline constexpr int Ticks=21*120;
inline PosadkaShift::Take Start()
{
    PosadkaChapters::Reading Book;
    while (Book.Page<26)
        if (!Book.Record(Book.Page==4 || Book.Page==5 || Book.Page==25 ? 3:1,true)) std::abort();
    PosadkaShift::Take S;
    S.Begin(Book);
    return S;
}
inline PosadkaShift::Input Keys(int At)
{
    return {At==1620 ? 1:0,At==432 ? 1:0,At==524 || At==792};
}
inline PosadkaShift::Take At(int End)
{
    auto S=Start();
    for (int I=0;I<End;++I) S.Advance(1./120.,Keys(I));
    return S;
}
}
