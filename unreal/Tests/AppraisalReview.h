#pragma once
#include "PosadkaStarlet.h"
#include <cassert>

namespace AppraisalReview
{
inline auto Book(int Clue,int Offer)
{
    PosadkaChapters::Reading B;
    while (B.Page<39) assert(B.Record(B.Page==37 ? Clue:B.Page==38 ? Offer:1,true));
    return B;
}
// 1 — дослушать после джингла, 2 — уйти после оценки, 3 — звонок после чая.
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=39;N.Now=PosadkaStarlet::Step::Bed;
    N.Appraisal.Begin(Book(4-Plan,4-Plan),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    auto& V=N.Appraisal;
    const int Pick=Tick==984 ? (Plan==2 ? 2:1):Tick==2028 ? Plan:0;
    V.Advance(1./Hz,Pick,Tick==864);
    N.Clock=V.Clock;N.T=V.T;
}
inline auto At(int Plan,double Sec)
{
    // Дополнительный крупный план для проверки помощи после промаха.
    auto N=Start(Plan==4 ? 1:Plan);
    for (int I=0;I<std::lround(Sec*120);++I)
    {
        if (Plan!=4) Next(N,Plan,I,120);
        else
        {
            N.Appraisal.Advance(1./120,I==690 ? 2:0,I==586);
            N.Clock=N.Appraisal.Clock;N.T=N.Appraisal.T;
        }
    }
    return N;
}
}
