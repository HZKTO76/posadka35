// №82. Десять вариантов с одинаковой паузой на решение и общей временной шкалой.
#pragma once
#include "PosadkaStarlet.h"
#include <cassert>
namespace GiftReview
{
inline constexpr int Plans=10,Ticks=5328;
inline constexpr double Length=Ticks/120.;
inline int Choice(int Plan){return Plan<=4 ? 1:Plan<=8 ? 2:3;}
inline bool Hit(int Plan){return Plan%2==1;}
inline bool Tape(int Plan){return Plan>=7;}
inline bool Sample(int Plan){return Plan==3 || Plan==4 || Plan>=9;}
inline int Road(int Plan){return Plan==9 ? 2:(Plan-1)%6;}
inline auto Book(bool TapeOn,bool FromRoma,int Path)
{
    PosadkaChapters::Reading B;
    for (int I=0;I<82;++I)
    {
        assert(B.Record(I==65 && FromRoma ? 3:I==77 && TapeOn ? 2:
                        I==81 ? (Path==5 ? 3:Path==4 || Path==3 ? 2:1):1,true));
        if (I==64 && FromRoma) B.CinemaCopy=3;
        if (I==76 && Path==5) B.KeyEcho=true;
        if (I==77) B.LotTape=TapeOn;
        if (I==80) B.ExitOrder=Path==1;
    }
    B.Road81=Path;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==82 && Check.Road81==Path && Check.LotTape==TapeOn);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=82;N.Now=PosadkaStarlet::Step::Bed;
    N.Gift.Begin(Book(Tape(Plan),Sample(Plan),Road(Plan)),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    N.Gift.Advance(1./Hz,Tick+120/Hz==1800 ? Choice(Plan):0,Tick==3336 && Hit(Plan));
    N.T=N.Gift.T;N.Clock=N.Gift.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
