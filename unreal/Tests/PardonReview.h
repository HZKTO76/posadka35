// №90. 4 исхода на причале, предупреждение Ромы, прослушивание, звонок другу.
#pragma once
#include "LandingReview.h"
namespace PardonReview
{
inline constexpr int Plans=32,Ticks=75*120;
inline constexpr double Length=Ticks/120.;
struct Route {int Rescue;bool Roma,Heard;int Pick;};
inline Route Path(int Plan)
{
    assert(Plan>=1 && Plan<=Plans);
    const int I=Plan-1;
    return {1+I/8,bool(I&4),bool(I&2),1+I%2};
}
inline int Choice(int Plan){return Path(Plan).Pick;}
inline auto Book(int Plan)
{
    const auto D=Path(Plan);
    auto B=RoccoReview::Book(D.Roma ? 7:5);
    const bool Radio=D.Rescue==4;
    B.PortWitness=Radio;
    assert(B.Record(Radio ? 2:3,true));
    assert(B.Record(2,true));
    assert(B.Record(Radio ? 3:D.Rescue,true));
    PosadkaChapters::Reading R;
    assert(R.Decode(B.Encode()) && R.Page==90 && R.Extra(86)==D.Roma && PosadkaPardon::Shore(R)==D.Rescue);
    return R;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=90;N.Now=PosadkaStarlet::Step::Bed;
    N.Pardon.Begin(Book(Plan),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const auto D=Path(Plan);
    const int End=Tick+120/Hz;
    const int Digit=End==21*120 ? 2:End==24*120 && !D.Heard ? 3:End==33*120 ? D.Pick:0;
    const bool E=(End==24*120 && D.Heard) || (Tick>=44*120 && Tick<45*120);
    N.Pardon.Advance(1./Hz,Digit,E,End==60*120);
    N.T=N.Pardon.T;N.Clock=N.Pardon.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
