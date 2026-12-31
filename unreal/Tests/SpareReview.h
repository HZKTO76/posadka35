#pragma once
#include "LetterReview.h"
namespace SpareReview
{
inline auto Start(int Plan)
{
    auto B=LetterReview::Book(3);
    assert(B.Record(3,true) && B.Record(1,true) && B.Record(Plan==2 ? 2:1,true));
    PosadkaStarlet::Night N;
    N.Number=45;N.Now=PosadkaStarlet::Step::Bed;
    N.Change.Begin(B,{});
    assert(N.Change.Jammed==(Plan==2) && N.Change.Share==(Plan!=2));
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    // Ввод на общей сетке полусекунд. Отдельный сценарий №4 обходит запись.
    const int End=Tick+120/Hz;
    const int Key=End==780 ? 1:End==1080 ? 3:End==1380 ? 2:End==2220 ? (Plan==4 ? 2:1):
        End==3240 ? (Plan==4 ? 1:Plan):0;
    const bool Press=End==1680 || (Tick==2340 && Plan!=4);
    N.Change.Advance(1./Hz,Key,Press);
    N.Clock=N.Change.Clock;N.T=N.Change.T;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120);++I) Next(N,Plan,I,120);
    return N;
}
}
