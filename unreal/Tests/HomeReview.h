// Репетиция всех трёх вариантов №34. Нажатия в целых кадрах при 30 Гц.
#pragma once
#include "../Source/Posadka35/PosadkaStarlet.h"
#include <cassert>

namespace HomeReview
{
inline PosadkaChapters::Reading Book()
{
    PosadkaChapters::Reading B;
    while (B.Page<34)
    {
        const int I=B.Page;
        assert(B.Record(I==7 || I==8 || I==11 || I==19 || I==20 ? 3:I==12 || I==18 ? 2:1,true));
    }
    assert(B.FireLead());
    return B;
}
inline auto Start()
{
    PosadkaStarlet::Night N;
    N.Number=34;N.Now=PosadkaStarlet::Step::Bed;
    N.Home.Begin(Book(),1);
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int Signal=Plan==1 ? 1320:Plan==2 ? 1292:1352;
    N.Home.Step(1./Hz,Tick==1140 ? Plan:Plan==3 && Tick==1680 ? 2:0,Tick==Signal);
    N.Clock=N.Home.Clock;N.T=N.Home.T;
}
inline auto At(int Plan,double T)
{
    auto N=Start();
    for (int I=0;I<std::lround(T*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
