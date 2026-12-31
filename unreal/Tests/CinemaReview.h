// №64. Запись на 120 Гц с теми же входами для прокрутки, кино и контрольных поз.
#pragma once
#include "SoloReview.h"
namespace CinemaReview
{
inline auto Book(int Plan)
{
    auto B=SoloReview::Book(Plan);
    assert(B.Record(Plan,true));
    B.SharedMic=Plan!=1;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==64);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=64;N.Now=PosadkaStarlet::Step::Bed;
    N.Cinema.Begin(Book(Plan),{},Plan==2);
    return N;
}
inline constexpr int Length=38;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const int A=Plan==2 ? 432:144;
    const bool E=End==960 || End==2304 || End==960+A || End==2304+576-A;
    N.Cinema.Advance(1./Hz,End==3600 ? Plan:0,E,End==2160);
    N.T=N.Cinema.T;N.Clock=N.Cinema.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
