// №78. Ровно те же такты и реплики ведут C++ и контрольный экспорт.
#pragma once
#include "LotReview.h"

namespace SpoolReview
{
inline constexpr int Length=37;
inline int Choice(int Plan){return (Plan+1)/2;}
inline bool Hit(int Plan){return Plan%2==1;}
inline auto Book(bool Recorded,bool Engineer,bool Tape=false)
{
    PosadkaChapters::Reading B;
    while (B.Page<78)
    {
        const int Page=B.Page;
        assert(B.Record(Page==46 && Engineer ? 3:Page==77 && !Recorded ? 2:1,true));
        if (Page==43 && Engineer) B.ShortCut=true;
    }
    B.LotTape=!Recorded && Tape;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==78 && Check.Extra(46)==Engineer);
    assert(Check.First(77)==Recorded && Check.LotTape==B.LotTape);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=78;N.Now=PosadkaStarlet::Step::Bed;
    N.Spool.Begin(Book(Plan%2==1,Plan>=5,Plan==4),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    N.Spool.Advance(1./Hz,Tick+120/Hz==1200 ? Choice(Plan):0,Tick==2088 && Hit(Plan));
    N.T=N.Spool.T;N.Clock=N.Spool.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
