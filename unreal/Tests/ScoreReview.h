// №66. Одинаковые свидетельства, разные ответы другу.
#pragma once
#include "HeirReview.h"
namespace ScoreReview
{
inline auto Book(int Plan)
{
    auto B=HeirReview::Book(Plan);
    assert(B.Record(Plan,true) && B.Page==66);
    return B;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=66;N.Now=PosadkaStarlet::Step::Bed;
    N.Score.Begin(Book(Plan),{});
    return N;
}
inline constexpr int Length=52;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    N.Score.Advance(1./Hz,End==1260 ? 1:End==2232 ? 2:End==4956 ? Plan:0,End==2520);
    N.T=N.Score.T;N.Clock=N.Score.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
