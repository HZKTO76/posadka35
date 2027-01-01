// №87. 3 варианта ключей × (2 способа без подсказки + 3 с ней) × 2 исхода.
#pragma once
#include "RoofReview.h"
namespace RoccoReview
{
inline constexpr int Plans=30,Ticks=5160;
inline constexpr double Length=Ticks/120.;
inline bool Hit(int Plan){return Plan%2==1;}
inline int Signal(int Plan){return 1+(Plan-1)/10+4*int((Plan-1)%10>=4);}
inline int Choice(int Plan){return (Plan-1)%10/2+1-2*int((Plan-1)%10>=4);}
inline auto Book(int Signal)
{
    const int Key=Signal&3;
    auto B=RoofReview::Book(int(Key==3));
    assert(B.Record(Key,true));
    B.RoofSignal=Signal>4;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==87 && Check.RoofSignal==B.RoofSignal);
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=87;N.Now=PosadkaStarlet::Step::Bed;
    N.Rocco.Begin(Book(Signal(Plan)),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const bool Command=Hit(Plan) && (Tick==3072 || (Tick==3204 && Choice(Plan)==3));
    N.Rocco.Advance(1./Hz,Tick+120/Hz==1680 ? Choice(Plan):0,Command);
    N.T=N.Rocco.T;N.Clock=N.Rocco.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
