#pragma once
#include "AdvanceReview.h"

namespace BusStopReview
{
// 1 ждать, 2 ранний звонок, 3 график, 4 печать, 5 объезд, промах и повтор.
inline int Choice(int Plan){return Plan==1 ? 1:Plan==2 || Plan==5 ? 2:3;}
inline auto Start(int Plan)
{
    auto B=AdvanceReview::Book(1);
    B.Choice[37]=Plan==3 ? 3:1;
    B.Waiver=Plan==4;
    assert(B.Record(1,true) && B.Record(Plan==3 || Plan==5 ? 2:1,true));
    PosadkaStarlet::Night N;
    N.Number=54;N.Now=PosadkaStarlet::Step::Bed;
    N.BusStop.Begin(B,{});
    return N;
}
constexpr int Length=30;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const bool Act=End==780 || (Plan==5 ? End==2160 || End==2544:End==2240);
    N.BusStop.Advance(1./Hz,End==1380 ? Choice(Plan):0,Act);
    N.T=N.BusStop.T;N.Clock=N.BusStop.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
