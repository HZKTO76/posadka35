// Общий ввод для камеры, озвучивания и контроля скелета. Такты в 1/120 с.
#pragma once
#include "../Source/Posadka35/PosadkaBillCues.h"
#include <cstdlib>

namespace BillReview
{
inline constexpr int Ticks=27*120;
inline PosadkaBill::Take Start()
{
    PosadkaChapters::Reading R;
    while (R.Page<27)
    {
        const int I=R.Page;
        if (!R.Record(I==4 || I==5 || I==25 || I==26 ? 3:I==23 ? 2:1,true)) std::abort();
    }
    R.ShiftHelp=true;
    PosadkaBill::Take V;
    V.Begin(R);
    return V;
}
inline PosadkaBill::Input Keys(int I,int Door=2,bool Miss=false)
{
    return {I==960 ? Door:0,I>=1200 && I<1372 ? (Door==2 ? 1:-1):0,
        (I>=300 && I<500) || (I>=1200 && I<1970),false,I==(Miss ? 640:552) || I==2072,Miss && I>=768 && I<912};
}
inline PosadkaBill::Take At(int End,int Door=2,bool Miss=false)
{
    auto V=Start();
    for (int I=0;I<End;++I) V.Advance(1./120.,Keys(I,Door,Miss));
    return V;
}
}
