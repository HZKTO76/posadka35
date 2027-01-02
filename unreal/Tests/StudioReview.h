#pragma once
#include "WindowReview.h"

namespace StudioReview
{
// Два варианта после одной ссоры для сравнения титров и реакции Утюга.
inline auto Book(int Plan)
{
    auto B=WindowReview::Book(Plan==1 ? 1:2);
    assert(B.Record(Plan==1 ? 3:2,true));
    return B;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=51;N.Now=PosadkaStarlet::Step::Bed;
    N.Studio.Begin(Book(Plan),{},Plan==1);
    return N;
}
constexpr int Length=46;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const int Key=End==2520 ? 1:Plan==1 && End==2940 ? 2:End==(Plan==1 ? 4020:3840) ? Plan:0;
    const bool E=End==1020 || End==1980 || (Plan==1 ? End==2640:Tick==2760);
    N.Studio.Advance(1./Hz,Key,E,End==1560);
    N.T=N.Studio.T;N.Clock=N.Studio.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
