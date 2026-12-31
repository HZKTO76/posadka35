#pragma once
#include "PosadkaStarlet.h"
#include <cassert>
namespace LetterReview
{
inline auto Book(int Plan)
{
    PosadkaChapters::Reading B;
    while (B.Page<42)
    {
        const int N=B.Page;
        const int Pick=N==41 ? (Plan==1 ? 1:2):
            (Plan==4 && N==34) || N==7 || N==8 || N==11 || N==19 || N==20 ? 3:
            N==12 || N==18 || N==22 || N==37 || N==38 || N==40 ? 2:1;
        assert(B.Record(Pick,true));
    }
    B.JointCall=Plan>=3;
    assert(B.Extra(34)==(Plan==4));
    return B;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=42;N.Now=PosadkaStarlet::Step::Bed;
    N.Visit.Begin(Book(Plan),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    N.Visit.Advance(1./Hz,Tick==2040 ? std::min(3,Plan):0,Tick==660 || Tick==1044);
    N.Clock=N.Visit.Clock;N.T=N.Visit.T;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120);++I) Next(N,Plan,I,120);
    return N;
}
}
