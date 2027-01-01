// №83. По четыре дубля каждого способа разговора. Такт экспорта 1/120 с.
#pragma once
#include "PosadkaStarlet.h"
#include <cassert>
namespace WharfReview
{
inline constexpr int Plans=12,Ticks=6048;
inline constexpr double Length=Ticks/120.;
inline int Choice(int Plan){return (Plan-1)/4+1;}
inline bool Hit(int Plan){return Plan%4==1 || Plan%4==0;}
inline bool Pass(int Plan){return Plan%4!=3;}
inline bool Tape(int Plan){return Plan>8 || Plan%4==0;}
inline bool Sample(int Plan){return Plan==9 || Plan%4==2;}
inline int Road(int Plan){return (Plan-1)%3+1;}
inline auto Book(bool Mark,bool Spotted,int Line)
{
    PosadkaChapters::Reading B;
    for (int I=0;I<83;++I)
    {
        assert(B.Record(I==77 && Line==3 ? 2:I==82 ? Line:1,true));
        if (I==39) B.ScaleMark=Mark;
        if (I==77) B.LotTape=Line==3;
        if (I==82) B.GiftBeat=Spotted;
    }
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==83 && Check.GiftBeat==Spotted && Check.ScaleMark==Mark);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=83;N.Now=PosadkaStarlet::Step::Bed;
    N.Wharf.Begin(Book(Tape(Plan),Sample(Plan),Road(Plan)),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    N.Wharf.Advance(1./Hz,Tick+120/Hz==1800 ? Choice(Plan):0,
                    Tick==(Plan%4==0 ? 3420:3252) && Hit(Plan),Tick==3024 && Pass(Plan));
    N.T=N.Wharf.T;N.Clock=N.Wharf.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
