// №63. Один и тот же контрольный ввод для камер, экспорта и моделей.
#pragma once
#include "TourReview.h"
namespace SoloReview
{
inline auto Book(int Plan)
{
    assert(Plan>=1 && Plan<=3);
    auto B=TourReview::Book(Plan);
    assert(B.Record(Plan==3 ? 3:Plan==1 ? 2:1,true));
    B.TicketStub=Plan!=2;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==63);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=63;N.Now=PosadkaStarlet::Step::Bed;
    N.Solo.Begin(Book(Plan),{});
    return N;
}
inline constexpr int Length=42;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int At=Tick+120/Hz;
    const bool Middle=At==2508;
    N.Solo.Advance(1./Hz,At==960 ? Plan:0,At==2220 || At==2796 || (Middle && Plan==1),Middle && Plan!=1);
    N.T=N.Solo.T;N.Clock=N.Solo.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
