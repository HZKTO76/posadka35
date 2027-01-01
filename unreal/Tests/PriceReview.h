// №84. Две развилки, три состояния диска и два исхода селектора.
#pragma once
#include "WharfReview.h"
namespace PriceReview
{
inline constexpr int Plans=12,Ticks=7128;
inline constexpr double Length=Ticks/120.;
inline int Choice(int Plan){return Plan<=6 ? 1:2;}
inline bool Hit(int Plan){return Plan%2==1;}
inline int Signal(int Plan){return (Plan-1)/2%3;}
inline auto Book(int Signal,int Pick=1)
{
    auto B=WharfReview::Book(Pick==3,true,1);
    assert(B.Record(Pick,true));
    B.WharfSignal=Signal;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==84 && Check.WharfSignal==Signal);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=84;N.Now=PosadkaStarlet::Step::Bed;
    N.Price.Begin(Book(Signal(Plan)),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    N.Price.Advance(1./Hz,Tick+120/Hz==2520 ? Choice(Plan):0,Tick==4392 && Hit(Plan));
    N.T=N.Price.T;N.Clock=N.Price.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
