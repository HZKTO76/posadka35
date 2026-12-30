// №36. Обе заявки и разные поставки из предыдущей главы.
#pragma once
#include "HomeReview.h"

namespace SpotReview
{
inline auto Start(int Plan)
{
    auto B=HomeReview::Book();
    assert(B.Record(1,true) && B.Record(Plan==3 ? 2:1,true));
    PosadkaStarlet::Night N;
    N.Number=36;N.Now=PosadkaStarlet::Step::Bed;
    N.Spot.Begin(B,{});
    assert(N.Spot.Kit==(Plan!=3));
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    auto& V=N.Spot;
    const int Step=120/Hz;
    const bool Hit=Tick==1080+Step || Tick==1260+Step || Tick==1440+Step;
    V.Advance(1./Hz,Tick==960 ? (Plan==2 ? 2:1):0,Hit);
    N.Clock=V.Clock;N.T=V.T;
}
inline auto At(int Plan,double T)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(T*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
