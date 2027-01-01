// №85. Четыре состояния разговора у Кубены, два подхода, две версии финала.
#pragma once
#include "PriceReview.h"
namespace GraceReview
{
inline constexpr int Plans=16,Ticks=7128;
inline constexpr double Length=Ticks/120.;
inline int Choice(int Plan){return Plan<=8 ? 1:2;}
inline bool Hit(int Plan){return Plan%2==1;}
inline int Signal(int Plan){return (Plan-1)/2%4;}
inline auto Book(int Signal)
{
    auto B=PriceReview::Book(2);
    assert(B.Record(Signal%2 ? 1:2,true));
    B.PortWitness=Signal>=2;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==85 && Check.PortWitness==B.PortWitness);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=85;N.Now=PosadkaStarlet::Step::Bed;
    N.Grace.Begin(Book(Signal(Plan)),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    N.Grace.Advance(1./Hz,Tick+120/Hz==2520 ? Choice(Plan):0,Tick==(Plan<=8 ? 4416:4360) && Hit(Plan));
    N.T=N.Grace.T;N.Clock=N.Grace.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
