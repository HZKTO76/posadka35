#pragma once
#include "BraceReview.h"

namespace EightReview
{
inline int Choice(int Plan){return Plan==1 || Plan==4 ? 1:2;}
inline auto Start(int Plan)
{
    auto B=AdvanceReview::Book(1);
    B.Choice[36]=Plan==2 ? 1:2;
    assert(B.Record(1,true) && B.Record(1,true) && B.Record(1,true) && B.Record(Plan%2 ? 1:2,true));
    assert(B.Record(BraceReview::Choice(Plan),true));
    B.ExitedFirst=Plan%2 ? 1:2;
    PosadkaStarlet::Night N;
    N.Number=57;N.Now=PosadkaStarlet::Step::Bed;
    N.Eight.Begin(B,{});
    return N;
}
constexpr int Length=38;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const int Failure=Plan==4 ? 1020:Plan==3 ? 1380:99999;
    const int Delay=Plan>=3 ? 1140:0;
    const int Local=End-1020-(End>Failure+1140 ? Delay:0);
    bool Act=End==780 || End==Failure+900;
    if (End>Failure && End<=Failure+360)
        Act=Act || (End-Failure==44 || End-Failure==136) || End-Failure==184;
    else if (End<=Failure || End>Failure+1140)
        Act=Act || (Local>0 && Local<=720 && Local%90==((Local/90)%2 ? 46:44));
    N.Eight.Advance(1./Hz,End==2520+Delay ? Choice(Plan):0,Act);
    N.T=N.Eight.T;N.Clock=N.Eight.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
