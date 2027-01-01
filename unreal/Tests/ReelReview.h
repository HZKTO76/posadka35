// №80. Три места хранения диска и все сочетания исходов двух окон.
#pragma once
#include "HaltReview.h"
#include "PosadkaReelRoad.h"

namespace ReelReview
{
inline constexpr int Length=42,Plans=12;
inline int Choice(int Plan){return (Plan-1)/4+1;}
inline bool Hit(int Plan){return Plan%2==1;}
inline bool Photo(int Plan){return (Plan-1)%4<2;}
inline bool Stub(int Plan){return Plan>=9;}
inline auto Book(bool Stub)
{
    auto B=HaltReview::Book(true);
    assert(B.Record(3,true));
    B.SteadyLift=Stub;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==80 && Check.SteadyLift==Stub);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=80;N.Now=PosadkaStarlet::Step::Bed;
    N.Reel.Begin(Book(Stub(Plan)),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    N.Reel.Advance(1./Hz,Tick+120/Hz==1680 ? Choice(Plan):0,
                   (Tick==1224 && Hit(Plan)) || (Tick==2928 && Photo(Plan)));
    N.T=N.Reel.T;N.Clock=N.Reel.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
