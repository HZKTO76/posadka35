#pragma once
#include "BusStopReview.h"

namespace BraceReview
{
// 1 захват, 2 помог Бпанчик, 3 потеря сумки и ручной подъём, 4 захват, старик первым.
inline int Choice(int Plan){return Plan==1 || Plan==4 ? 1:2;}
inline auto Start(int Plan)
{
    auto B=AdvanceReview::Book(1);
    B.Choice[36]=Plan==2 ? 1:2;
    assert(B.Record(1,true) && B.Record(1,true) && B.Record(1,true) && B.Record(Plan%2 ? 1:2,true));
    PosadkaStarlet::Night N;
    N.Number=56;N.Now=PosadkaStarlet::Step::Bed;
    N.Brace.Begin(B,{});
    return N;
}
constexpr int Length=32;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz,Delay=Plan==3 ? 240:0;
    const int Pick=End==1800+Delay ? (Plan%2 ? 1:2):0;
    const bool Act=End==780 || (Choice(Plan)==1 && End==900) || End==2340+Delay;
    N.Brace.Advance(1./Hz,Pick,Act,End>1740 && End<=1740+Delay);
    N.T=N.Brace.T;N.Clock=N.Brace.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
