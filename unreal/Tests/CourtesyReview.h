#pragma once
#include "BusStopReview.h"

namespace CourtesyReview
{
// 1 поднять, 2 пройти, 3 сорвался захват и повтор, 4 после промаха передумать.
inline int Choice(int Plan){return Plan==1 || Plan==3 ? 1:2;}
inline auto Start(int Plan)
{
    auto B=AdvanceReview::Book(1);
    assert(B.Record(1,true) && B.Record(Plan%2 ? 2:1,true) && B.Record(2,true));
    PosadkaStarlet::Night N;
    N.Number=55;N.Now=PosadkaStarlet::Step::Bed;
    N.Courtesy.Begin(B,{});
    return N;
}
constexpr int Length=30;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const bool Change=End==1260 || (Plan==4 && End==2160);
    const int Pick=End==1800 ? (Plan==2 ? 2:1):Plan==4 && End==2220 ? 2:0;
    const bool Act=Plan==1 ? End==1944:Plan>=3 && (End==1860 || (Plan==3 && End==2244));
    N.Courtesy.Advance(1./Hz,Pick,Act,Change);
    N.T=N.Courtesy.T;N.Clock=N.Courtesy.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
