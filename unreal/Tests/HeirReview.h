// №65. Царёв передаёт запись Роме. Ввод на границах тактов 120 Гц.
#pragma once
#include "CinemaReview.h"
namespace HeirReview
{
inline auto Book(int Plan)
{
    auto B=CinemaReview::Book(Plan);
    assert(B.Record(1,true));
    B.CinemaCopy=Plan;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==65 && Check.CinemaCopy==Plan);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=65;N.Now=PosadkaStarlet::Step::Bed;
    N.Heir.Begin(Book(Plan),{});
    return N;
}
inline constexpr int Length=36;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    N.Heir.Advance(1./Hz,End==2784 ? Plan:0,End==960 || End==1248);
    N.T=N.Heir.T;N.Clock=N.Heir.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
