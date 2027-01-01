// №76. Четыре прохождения с общей временной шкалой в 120 Гц.
// Одни и те же нажатия ведут камеры, персонажей, превью и звуковые события.
#pragma once
#include "PierReview.h"

namespace SilenceReview
{
inline int Choice(int Plan){return Plan==4 ? 1:Plan==2 ? 2:3;}
inline auto Book(int Plan)
{
    auto B=PierReview::Book(Plan);
    assert(B.Record(Plan<=2 ? 2:1,true));
    PosadkaChapters::Reading Check;
    assert(Check.Decode(B.Encode()) && Check.Page==76 && Check.FamilyTake()==(Plan==3));
    assert(Check.OptionsNow().Count()>=Choice(Plan));
    return Check;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=76;N.Now=PosadkaStarlet::Step::Bed;
    N.Silence.Begin(Book(Plan),{});
    return N;
}
inline constexpr int Length=38;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    auto& V=N.Silence;
    const int Digit=End==1068 ? 3-V.Motor:End==1272 && Plan!=2 ? 3:End==1296 ? V.Motor:End==2760 ? Choice(Plan):0;
    V.Advance(1./Hz,Digit,End==1140 || (End>1452 && End<=1560));
    N.T=V.T;N.Clock=V.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
