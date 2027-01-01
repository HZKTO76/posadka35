// №91. Четыре сочетания доступа к звонку и ритму, с Ромой и без него.
// Каждый вариант занимает 57 секунд. Игрок может ждать сколько нужно.
#pragma once
#include "PardonReview.h"

namespace DeskReview
{
inline constexpr int Plans=24,Ticks=57*120;
inline constexpr double Length=Ticks/120.;
struct Route {bool Roma,Called,CopyHeld,Rhythm,Matched,Starlet;int Pick;};
inline Route Path(int Plan)
{
    assert(Plan>=1 && Plan<=Plans);
    const int I=(Plan-1)%12+1;
    const bool Copy=I>=6,Tap=(I>=3 && I<=5) || I>=9;
    return {Plan>12,Copy || I==2 || I==5,Copy,Tap,I==5 || I==11,I==3 || I==9,
        I==8 || I==12 ? 3:I==2 || I==4 || I==7 || I==10 ? 2:1};
}
inline int Choice(int Plan){return Path(Plan).Pick;}
inline auto Book(int Plan)
{
    const auto D=Path(Plan);
    PosadkaChapters::Reading B;
    for (int I=0;I<91;++I)
    {
        const bool Extra=(I==29 && D.Starlet) || (I==79 && D.Rhythm) || (I==86 && D.Roma);
        assert(B.Record(Extra ? 3:I==90 && !D.Called ? 2:1,true));
        if (I==28) B.DawnEcho=D.Starlet;
        if (I==78) B.RailMark=D.Rhythm;
        if (I==85) B.GraceTape=D.Roma;
    }
    B.PardonClock=D.CopyHeld || !D.Called;
    PosadkaChapters::Reading R;
    assert(R.Decode(B.Encode()) && R.Page==91 && R.HasLawyerCall()==D.CopyHeld && R.CanReply()==D.Rhythm);
    return R;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=91;N.Now=PosadkaStarlet::Step::Bed;
    N.Desk.Begin(Book(Plan),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const auto D=Path(Plan);
    const int End=Tick+120/Hz;
    const bool Enter=Tick==18*120 && D.CopyHeld && !D.Matched;
    const bool Hit=D.Matched && (Tick==21*120 || Tick==23*120 || Tick==23*120+44);
    const bool Hold=Tick>=44*120 && Tick<45*120;
    N.Desk.Advance(1./Hz,End==30*120 ? D.Pick:0,Hit || Hold,false,Enter);
    N.T=N.Desk.T;N.Clock=N.Desk.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
