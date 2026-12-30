#pragma once
#include "PosadkaStarlet.h"
#include <cassert>

namespace MarketReview
{
inline auto Book(int Clue)
{
    PosadkaChapters::Reading B;
    while (B.Page<38) assert(B.Record(B.Page==37 ? Clue:1,true));
    return B;
}
inline auto Start(int Plan,bool Utug=false)
{
    PosadkaStarlet::Night N;
    N.Number=38;N.Now=PosadkaStarlet::Step::Bed;
    N.Market.Begin(Book(Plan),{},Utug);
    return N;
}
// Tick is the shared 120 Hz timeline, even during 30/60 Hz playback.
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int Choice=Tick==864 ? 1:Tick==1104 ? 3:Tick==1344 ? 2:Tick==1872 ? Plan:0;
    auto& V=N.Market;
    V.Advance(1./Hz,Choice,Tick==1608 || Tick==2160);
    N.Clock=V.Clock;N.T=V.T;
}
inline auto At(int Plan,double Sec,bool Utug=false)
{
    auto N=Start(Plan,Utug);
    for (int I=0;I<std::lround(Sec*120);++I) Next(N,Plan,I,120);
    return N;
}
}
