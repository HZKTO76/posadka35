// №68. Четыре записи ввода с одной временной шкалой для C++ и камер.
#pragma once
#include "MeetReview.h"
namespace LeftReview
{
inline int Pick(int Plan){return std::min(Plan,3);}
inline auto Book(int Plan)
{
    PosadkaChapters::Reading B;
    while (B.Page<68)
    {
        const int N=B.Page;
        const int Key=N==12 && Plan==4 ? 3:N==45 && Plan==3 ? 3:
            N==66 && Plan==2 ? 2:N==67 && Plan<4 ? Plan:1;
        assert(B.Record(Key,true));
        if (N==41 && Plan==3) B.JointCall=true;
    }
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==68 && Check.Extra(12)==(Plan==4));
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=68;N.Now=PosadkaStarlet::Step::Bed;
    N.Left.Begin(Book(Plan),{});
    return N;
}
inline constexpr int Length=36;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    auto& V=N.Left;
    V.Advance(1./Hz,End==960 ? V.Match:End==1800 ? Pick(Plan):0,End==1680 || End==2856);
    N.T=V.T;N.Clock=V.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
