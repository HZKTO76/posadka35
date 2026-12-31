#pragma once
#include "LetterReview.h"
namespace LatchReview
{
inline auto Start(int Plan)
{
    auto B=LetterReview::Book(Plan==3 ? 4:3);
    if (Plan==4)
    {
        while (B.Page>34) B.Undo();
        assert(B.Record(2,true));
        while (B.Page<42) assert(B.Record(1,true));
        B.JointCall=true;
    }
    assert(B.Record(3,true) && B.Record(1,true));
    B.ShortCut=Plan!=2;
    PosadkaStarlet::Night N;
    N.Number=44;N.Now=PosadkaStarlet::Step::Bed;
    N.Knock.Begin(B,{});
    assert(N.Knock.Neighbour==(Plan==4) && N.Knock.Fire==(Plan==3));
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const int Key=End==960 ? std::min(3,Plan):0;
    const bool Tap=Plan==1 ? (End==1140 || Tick==1200):Plan==2 && End==1140;
    N.Knock.Advance(1./Hz,Key,Tap);
    N.Clock=N.Knock.Clock;N.T=N.Knock.T;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120);++I) Next(N,Plan,I,120);
    return N;
}
}
