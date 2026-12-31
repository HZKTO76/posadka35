// №74. Два прохода, ранний сигнал, пропуск, исправление курса.
#pragma once
#include "ApronReview.h"

namespace BackwaterReview
{
inline auto Book(int Plan)
{
    auto B=ApronReview::Book(Plan);
    assert(B.Record(Plan>=3 ? 2:1,true));
    B.LastCall=Plan==1 || Plan==4;
    return B;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=74;N.Now=PosadkaStarlet::Step::Bed;
    N.Backwater.Begin(Book(Plan),{});
    return N;
}
inline constexpr int Length=42;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    auto& V=N.Backwater;
    const int T=End-(Plan==4 ? 360:0);
    const int Digit=End==960 && Plan==4 ? 3-V.SafeSide():T==960 ? V.SafeSide():
        T>1920 && T<=2072 ? 3-V.SafeSide():0;
    V.Advance(1./Hz,Digit,T==2160 || (Plan==1 && T==2556) || (Plan==3 && T==2508));
    N.T=V.T;N.Clock=V.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
