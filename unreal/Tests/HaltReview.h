// №79. Одинаковые такты для сборки UE, проверки жестов и экспорта.
#pragma once
#include "SpoolReview.h"

namespace HaltReview
{
inline constexpr int Length=42;
inline int Choice(int Plan){return (Plan+1)/2;}
inline bool Hit(int Plan){return Plan%2==1;}
inline auto Book(bool RailMark)
{
    auto B=SpoolReview::Book(true,false);
    assert(B.Record(1,true));
    B.RailMark=RailMark;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==79 && Check.RailMark==RailMark);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=79;N.Now=PosadkaStarlet::Step::Bed;
    PosadkaHalt::Order O;
    if (Plan>=5) O={true,false,false,3,false};
    N.Halt.Begin(Book(Plan>=5),O);
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    N.Halt.Advance(1./Hz,Tick+120/Hz==1680 && Plan<5 ? Choice(Plan):0,Tick==1224 && Hit(Plan));
    N.T=N.Halt.T;N.Clock=N.Halt.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
