// Одинаковый дубль для тестов мира, внешнего рендера и фонограммы.
// Смена плана после закрытия решётки. Машины БПАН отвечают с дороги.
#pragma once
#include "DelightsReview.h"

namespace CheckoutReview
{
using namespace PosadkaCheckout;
inline Reading Book()
{
    auto B=DelightsReview::History(3);
    assert(B.Record(3,true));B.DelightsPass=true;
    assert(B.Record(3,true));B.FairKey=true;
    assert(B.Record(2,true));B.Relay32=true;
    assert(B.Page==33 && B.HornExit());
    return B;
}
inline PosadkaStarlet::Night Start()
{
    PosadkaStarlet::Night N;
    N.Number=33;N.Now=PosadkaStarlet::Step::Bed;
    N.Escape.Begin(Book());
    return N;
}
inline void Next(PosadkaStarlet::Night& N,const Reading& B,int Tick,int Hz)
{
    // 3.933, 8.133 и 9.7 с кратны 1/30, разброс не превышает одного кадра.
    N.Escape.Advance(1./Hz,B,Tick==976 ? 3:0,Tick==472 || Tick==1164);
    N.T=N.Escape.T;N.Clock=N.Escape.Clock;
}
inline auto At(double Time)
{
    auto N=Start();
    const auto B=Book();
    for (int I=0;I<std::lround(Time*120);++I) Next(N,B,I,120);
    return N;
}
}
