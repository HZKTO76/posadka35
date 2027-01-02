// №68. Пять записей ввода с одной временной шкалой для C++ и камер.
#pragma once
#include "MeetReview.h"
namespace LeftReview
{
inline int Pick(int Plan){return std::min(Plan,3);}
inline PosadkaChapters::Reading Book(int Plan)
{
    if (Plan==5)
    {
        auto Prior=Book(3);
        Prior.Choice[12]=3;
        PosadkaChapters::Reading Both;
        assert(Both.Decode(Prior.Encode()) && Both.Extra(12) && Both.Extra(67));
        return Both;
    }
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
inline constexpr int Duration(int Plan){return Length+(Plan==5 ? 5:0);}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    auto& V=N.Left;
    const bool Toggle=Plan==5 && (End==1704 || End==1944 || End==2184);
    const int Delay=Plan==5 ? 600:0;
    V.Advance(1./Hz,End==960 ? V.Match:End==1800+Delay ? Pick(Plan):0,
              End==1680 || Toggle || End==2856+Delay);
    N.T=V.T;N.Clock=V.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
