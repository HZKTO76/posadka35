#pragma once
#include "StudioReview.h"

namespace AdvanceReview
{
// Шесть предысторий. В пятой гараж отказался из-за титров, в шестой нет площадки.
inline auto Book(int Route)
{
    PosadkaChapters::Reading B;
    while (B.Page<52)
    {
        const int N=B.Page;
        assert(B.Record(N==12 || N==22 ? 2:N==42 && Route!=1 ? 2:
            N==45 && Route==1 ? 3:N==47 && Route==2 ? 3:N==48 && Route==4 ? 2:
            N==50 && Route==3 ? 3:N==50 && Route==1 ? 2:
            N==51 && Route==1 ? 3:N==51 && Route==5 ? 2:1,true));
        if (N==41) B.JointCall=true;
        if (N==45) B.CoinTake=Route==4;
        if (N==48) B.BothNamed=true;
    }
    assert(B.OptionsNow().Count()==2+(Route<=4));
    assert(int(PosadkaAdvance::From(B))==(Route<=4 ? Route:0));
    PosadkaChapters::Reading Copy;
    assert(Copy.Decode(B.Encode()) && Copy.Choice==B.Choice);
    return Copy;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=52;N.Now=PosadkaStarlet::Step::Bed;
    N.Fund.Begin(Book(Plan==3 ? 4:Plan),{});
    return N;
}
constexpr int Length=37;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const int Key=End==1920 ? Plan:End==1980 ? 3:End==2580 ? 2:0;
    const bool E=End==780 || End==1320 || End==2040 || End==2640;
    N.Fund.Advance(1./Hz,Key,E);
    N.T=N.Fund.T;N.Clock=N.Fund.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
