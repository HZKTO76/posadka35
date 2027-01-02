#pragma once
#include "LetterReview.h"
namespace WallReview
{
inline auto Start(int Plan)
{
    auto B=LetterReview::Book(Plan==1 ? 2:4);
    assert(B.Record(Plan==1 ? 1:3,true));
    PosadkaStarlet::Night N;
    N.Number=43;N.Now=PosadkaStarlet::Step::Bed;
    N.Dub.Begin(B,{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    // Последний кадр выбора перед запуском канала. Метка совпадает с отсчётом PCM.
    const int End=Tick+120/Hz;
    const int Key=End==600 ? Plan:End==1260 ? 3-Plan:End==1920 ? 3:End==3600 ? Plan:End==4920 ? 2:0;
    const bool Tap=Tick==852 || Tick==1512 || Tick==2292;
    N.Dub.Advance(1./Hz,Key,Tap);
    N.Clock=N.Dub.Clock;N.T=N.Dub.T;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120);++I) Next(N,Plan,I,120);
    return N;
}
}
