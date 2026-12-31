#pragma once
#include "ContractReview.h"
namespace WindowReview
{
inline auto Book(int Plan)
{
    auto B=ContractReview::Book(Plan);
    assert(B.Record(Plan,true));
    B.Waiver=Plan!=2;
    return B;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=50;N.Now=PosadkaStarlet::Step::Bed;
    N.Window.Begin(Book(Plan),{});
    return N;
}
// Реальный ввод. Сначала выбираем похожую сумму, затем находим свой номер.
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const int Key=End==2100 ? (Plan==3 ? 2:1):End==2160 && Plan==1 ? 1:End==3240 ? Plan:0;
    N.Window.Advance(1./Hz,Key,End==1560 || End==2220);
    N.T=N.Window.T;N.Clock=N.Window.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
