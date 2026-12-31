// №62. Один и тот же ввод для стенда камеры, моделей и ролика.
#pragma once
#include "SuiteReview.h"
namespace TourReview
{
inline auto Book(int Plan)
{
    assert(Plan>=1 && Plan<=3);
    auto B=SuiteReview::Book(1);
    assert(B.Record(1,true));
    B.SuiteKnock=Plan==3;
    assert(B.Record(Plan==1 ? 2:1,true));
    B.FullReel=Plan!=2;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==62);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=62;N.Now=PosadkaStarlet::Step::Bed;
    N.Tour.Begin(Book(Plan),{});
    return N;
}
inline constexpr int Length=52;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int At=Tick+120/Hz;
    const int Digit=At==960 ? 1:At==1620 ? 2:At==2280 && Plan!=2 ? 3:At==3000 ? 2:At==3960 ? Plan:0;
    N.Tour.Advance(1./Hz,Digit,At==2940 || At==(Plan==2 ? 4872:4932));
    N.T=N.Tour.T;N.Clock=N.Tour.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
