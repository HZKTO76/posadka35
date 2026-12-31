// №59. Ввод привязан к шкале 120 Гц. При другой частоте меняется шаг,
// а момент осмотра, выбора и финального кадра остаётся прежним.
#pragma once
#include "AdvanceReview.h"

namespace FundReview
{
inline auto Book(int Plan)
{
    assert(Plan>=1 && Plan<=3);
    auto B=AdvanceReview::Book(1);
    while (B.Page<59)
    {
        const int I=B.Page;
        const int Pick=I==57 && Plan==2 ? 2:1;
        assert(B.Record(Pick,true));
        if (I==58) B.ExchangeYard=Plan==3 ? 2:1;
    }
    PosadkaChapters::Reading Read;
    assert(Read.Decode(B.Encode()) && Read.ExchangeYard==B.ExchangeYard);
    return Read;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=59;N.Now=PosadkaStarlet::Step::Bed;
    PosadkaFund::Order Saved;
    Saved.Rally=Plan==3;
    N.Pool.Begin(Book(Plan),Saved);
    return N;
}
constexpr int Length=33;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    N.Pool.Advance(1./Hz,End==2400 ? Plan:0,End==960 || End==1680,false);
    N.T=N.Pool.T;N.Clock=N.Pool.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
