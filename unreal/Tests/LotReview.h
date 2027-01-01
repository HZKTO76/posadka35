// №77. Одинаковые такты ведут превью, ввод в постановке и стереошумы.
#pragma once
#include "SilenceReview.h"
namespace LotReview
{
inline constexpr int Length=39;
inline int Choice(int Plan){return Plan<=2 ? 1:2;}
inline bool Mute(int Plan){return Plan==2 || Plan==3;}
inline auto Start(int Plan)
{
    auto B=SilenceReview::Book(Plan);
    assert(B.Record(SilenceReview::Choice(Plan),true));
    B.KeyEcho=Plan!=2;
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==77);
    PosadkaStarlet::Night N;
    N.Number=77;N.Now=PosadkaStarlet::Step::Bed;
    N.Lot.Begin(Check,{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    auto& V=N.Lot;
    V.Advance(1./Hz,End==2520 ? Choice(Plan):0,Tick==1152 && Mute(Plan));
    N.T=V.T;N.Clock=V.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
