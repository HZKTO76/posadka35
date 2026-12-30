// №40. Все метки ввода кратны кадру и на 30, и на 60, и на 120 Гц.
#pragma once
#include "PosadkaStarlet.h"
#include <cassert>
namespace ProofReview
{
inline auto Book(int Clue,int Offer,int Shop,bool Mark)
{
    PosadkaChapters::Reading B;
    while (B.Page<40) assert(B.Record(B.Page==37 ? Clue:B.Page==38 ? Offer:B.Page==39 ? Shop:1,true));
    B.ScaleMark=Mark;
    return B;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=40;N.Now=PosadkaStarlet::Step::Bed;
    N.Proof.Begin(Plan==1 ? Book(1,1,3,false):Plan==2 ? Book(2,2,2,false):
        Plan==3 ? Book(3,3,1,true):Book(1,2,1,true),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    int Press=0;
    switch (Tick)
    {
    case 420:Press=Plan==1 ? 3:1;break;
    case 840:Press=2;break;
    case 1260:Press=Plan==1 ? 1:3;break;
    case 1860:Press=N.Proof.Shop;break;
    case 1944:if (Plan==4) Press=2;break;
    case 2616:Press=Plan==1 ? 1:Plan==2 ? 2:3;break;
    case 3144:Press=Plan>=3 ? 2:1;break;
    default:break;
    }
    N.Proof.Advance(1./Hz,Press,Tick==1692 || Tick==2064 || (Plan==4 && Tick==1896));
    N.Clock=N.Proof.Clock;N.T=N.Proof.T;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120);++I) Next(N,Plan,I,120);
    return N;
}
}
