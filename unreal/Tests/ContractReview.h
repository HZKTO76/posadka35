#pragma once
#include "OpenAirReview.h"
namespace ContractReview
{
// 1 — ждём Царёва. 2 — берём ответственность за обоих.
// 3 — запись зрителя. Реквизит и состояние меняются вводом игрока.
inline auto Book(int Plan)
{
    auto B=OpenAirReview::Book(Plan);
    assert(B.Record(1,true));B.BothNamed=Plan!=2;
    return B;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=49;N.Now=PosadkaStarlet::Step::Bed;
    N.Contract.Begin(Book(Plan),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const int Key=End==780 ? 1:End==1320 ? 2:End==1860 && Plan!=2 ? 3:
        End==3180 && Plan==2 ? 1:End==3420 ? Plan:0;
    const bool E=End==2400 || (Tick==2640 && Plan!=2);
    N.Contract.Advance(1./Hz,Key,E);
    N.T=N.Contract.T;N.Clock=N.Contract.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
