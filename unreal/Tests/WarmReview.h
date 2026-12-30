#pragma once
#include "PosadkaStarlet.h"
#include <cassert>

namespace WarmReview
{
inline auto Book(int Past,int Poster)
{
    PosadkaChapters::Reading B;
    while (B.Page<37)
    {
        const int N=B.Page;
        assert(B.Record(N==2 ? Past:N==35 && Poster==3 ? 2:N==36 && Poster==2 ? 2:1,true));
    }
    return B;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=37;N.Now=PosadkaStarlet::Step::Bed;
    N.Warm.Begin(Book(Plan,Plan),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    auto& V=N.Warm;
    const bool Act=V.Now==PosadkaWarm::Phase::Wait && V.T+1.e-6>=V.Centre();
    V.Advance(1./Hz,Tick==1080 ? Plan:0,Act);
    N.Clock=V.Clock;N.T=V.T;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120);++I) Next(N,Plan,I,120);
    return N;
}
}
