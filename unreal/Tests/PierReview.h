// №75. Четыре воспроизводимых дубля с разным состоянием плеча, троса и телефона.
#pragma once
#include "BackwaterReview.h"

namespace PierReview
{
inline auto Book(int Plan)
{
    auto B=BackwaterReview::Book(Plan);
    assert(B.Record(Plan<=2 ? 2:1,true));
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==75 && Check.First(72)==bool(Plan%2));
    assert(B.RopeAtPier()==(Plan!=4));
    return B;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=75;N.Now=PosadkaStarlet::Step::Bed;
    N.Pier.Begin(Book(Plan),{});
    return N;
}
inline constexpr int Length=35;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    auto& V=N.Pier;
    const bool Throw=Plan==1 ? End==1116:Plan==2 && (End==960 || End==1380);
    const bool Choice=End==(Plan<=2 ? 1908:1080);
    V.Advance(1./Hz,Choice && V.Rope ? (Plan<=2 ? 2:1):0,Throw || (Choice && !V.Rope));
    N.T=V.T;N.Clock=V.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
