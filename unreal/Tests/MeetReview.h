// №67. Три решения при одинаковом ходе подвески. Только кнопки игрока.
#pragma once
#include "ScoreReview.h"
namespace MeetReview
{
inline auto Book(int Plan)
{
    PosadkaChapters::Reading B;
    while (B.Page<67)
    {
        const int N=B.Page;
        const int Pick=N==45 && Plan==3 ? 3:N==66 && Plan==2 ? 2:1;
        assert(B.Record(Pick,true));
        if (N==41 && Plan==3) B.JointCall=true;
    }
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==67 && Check.CrewLift()==(Plan==3));
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=67;N.Now=PosadkaStarlet::Step::Bed;
    N.Meet.Begin(Book(Plan),{});
    return N;
}
inline constexpr int Length=42;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const bool Valve=End>=1200 && End<=1584 && End%48==0;
    N.Meet.Advance(1./Hz,Valve ? 1:End==2880 ? Plan:0,End==1800);
    N.T=N.Meet.T;N.Clock=N.Meet.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
