// №69. Один и тот же вход в кадре UE, экспорте и проверках стенда.
#pragma once
#include "LeftReview.h"

namespace AirliftReview
{
inline int Pick(int Plan){return Plan%2 ? 1:2;}
inline auto Book(int Plan)
{
    auto B=LeftReview::Book(Plan);
    assert(B.Record(Plan==1 ? 1:Plan==2 ? 2:3,true));
    PosadkaChapters::Reading R;
    assert(R.Decode(B.Encode()) && R.Page==69);
    return R;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=69;N.Now=PosadkaStarlet::Step::Bed;
    N.Airlift.Begin(Book(Plan),{true,true});
    return N;
}
inline constexpr int Length=38;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    auto& V=N.Airlift;
    V.Advance(1./Hz,End==2400 ? Pick(Plan):0,
        Plan<4 && End==1152+120*V.Code-60,Plan==4 && End==1212);
    N.T=V.T;N.Clock=V.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
