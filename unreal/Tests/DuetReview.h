// №41. Шесть монтажей и оба водителя с общими моментами ввода.
#pragma once
#include "ProofReview.h"

namespace DuetReview
{
inline auto Book(int Plan)
{
    const int Clue=Plan==4 ? 2:3;
    auto B=ProofReview::Book(Clue,Plan==4 ? 1:Plan==6 ? 2:3,1,Plan==5);
    assert(B.Record(Plan==5 ? 3:Plan==6 ? 2:1,true));
    B.MaskedVoices=Plan==3 || Plan==4;
    return B;
}
inline auto Start(int Plan,bool Partner)
{
    PosadkaStarlet::Night N;
    N.Number=41;N.Now=PosadkaStarlet::Step::Bed;
    N.Showcase.Begin(Book(Plan),{},Partner);
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    int Key=0;
    if (Tick==456) Key=std::min(3,Plan);
    if (Tick==(Plan==1 ? 2040:2832)) Key=Plan%2==0 ? 1:2;
    N.Showcase.Advance(1./Hz,Key,Tick==960 || Tick==1116 || Tick==1272);
    N.Clock=N.Showcase.Clock;N.T=N.Showcase.T;
}
inline auto At(int Plan,bool Partner,double Sec)
{
    auto N=Start(Plan,Partner);
    for (int I=0;I<std::lround(Sec*120);++I) Next(N,Plan,I,120);
    return N;
}
}
