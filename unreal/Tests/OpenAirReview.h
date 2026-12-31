#pragma once
#include "LetterReview.h"
namespace OpenAirReview
{
inline auto Book(int Plan)
{
    auto B=LetterReview::Book(3);
    for (int Pick:{3,1,1,1,1,Plan==2 ? 2:Plan==3 ? 3:1}) assert(B.Record(Pick,true));
    B.CoinTake=Plan!=2;
    return B;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=48;N.Now=PosadkaStarlet::Step::Bed;
    N.Concert.Begin(Book(Plan),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const int Key=End==780 ? (Plan==2 ? 1:2):End==3960 ? (Plan==2 ? 2:1):0;
    N.Concert.Advance(1./Hz,Key,Tick==1620 || Tick==1860 || Tick==2100);
    N.Clock=N.Concert.Clock;N.T=N.Concert.T;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120);++I) Next(N,Plan,I,120);
    return N;
}
}
