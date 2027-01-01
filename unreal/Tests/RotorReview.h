// №88. Три способа увести Рокко, два решения у реки, быстрый и затянувшийся манёвр.
#pragma once
#include "RoccoReview.h"
namespace RotorReview
{
inline constexpr int Plans=12,Ticks=65*120;
inline constexpr double Length=Ticks/120.;
inline bool Smooth(int Plan){return Plan%2==1;}
inline int Signal(int Plan){return 1+(Plan-1)/4;}
inline int Choice(int Plan){return 1+(Plan-1)%4/2;}
inline auto Book(int Signal)
{
    auto B=RoccoReview::Book(Signal==3 ? 7:Signal);
    assert(B.Record(Signal,true));
    PosadkaChapters::Reading R;
    assert(R.Decode(B.Encode()) && R.Page==88 && R.Choice[87]==Signal);
    return R;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=88;N.Now=PosadkaStarlet::Step::Bed;
    N.Rotor.Begin(Book(Signal(Plan)),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz,Delay=Smooth(Plan) ? 0:720;
    const int Trim=Tick-(3600+Delay);
    const int Digit=Trim>=0 && Trim<180 ? 1:End==5400+Delay ? Choice(Plan):0;
    N.Rotor.Advance(1./Hz,Digit,End==4080+Delay);
    N.T=N.Rotor.T;N.Clock=N.Rotor.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
