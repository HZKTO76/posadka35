// №86. Варианты с обоими водителями, находкой в №85 и без неё.
#pragma once
#include "GraceReview.h"
namespace RoofReview
{
inline constexpr int Plans=20,Ticks=6528;
inline constexpr double Length=Ticks/120.;
inline bool Hit(int Plan){return Plan%2==1;}
inline int Signal(int Plan){return int((Plan-1)%10>=4)+2*int(Plan>10);}
inline int Choice(int Plan){return ((Plan-1)%10/2)%2+1+2*int((Plan-1)%10>=8);}
inline auto Book(int Signal)
{
    auto B=GraceReview::Book(3);
    assert(B.Record(1,true));
    B.GraceTape=(Signal&1)!=0;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==86 && Check.GraceTape==B.GraceTape);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=86;N.Now=PosadkaStarlet::Step::Bed;
    N.Roof.Begin(Book(Signal(Plan)),{},Plan>10);
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    N.Roof.Advance(1./Hz,Tick+120/Hz==4488 ? Choice(Plan):0,Tick==2604 && Hit(Plan));
    N.T=N.Roof.T;N.Clock=N.Roof.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
