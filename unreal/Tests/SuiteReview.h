// №60. Все события выражены целыми интервалами сетки 120 Гц.
// Друзья берут карты в одном порядке, номер меняет только вторая развилка.
#pragma once
#include "FundReview.h"

namespace SuiteReview
{
inline auto Book(int Plan)
{
    assert(Plan==1 || Plan==2);
    auto B=FundReview::Book(1);
    assert(B.Record(3,true));
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==60 && Check.Extra(59));
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=60;N.Now=PosadkaStarlet::Step::Bed;
    N.Suite.Begin(Book(Plan),{},false);
    return N;
}
inline constexpr int Length=49;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    N.Suite.Advance(1./Hz,End==960 ? 1:End==1680 ? 2:End==2400 ? Plan:0,
                    End==4224 || End==4320,false);
    N.T=N.Suite.T;N.Clock=N.Suite.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
