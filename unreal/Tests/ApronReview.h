// №73. Оба выхода, оба способа связи, опоздание и смена ошибочного знака.
#pragma once
#include "CargoReview.h"

namespace ApronReview
{
inline int Pick(int Plan){return Plan<3 ? 1:2;}
inline auto Book(int Plan)
{
    PosadkaChapters::Reading B;
    while (B.Page<73)
    {
        const int N=B.Page;
        const int Key=N==69 && Plan>2 ? 2:N==70 ? Pick(Plan):N==71 && (Plan==2 || Plan==3) ? 2:
            N==72 && !(Plan%2) ? 2:1;
        assert(B.Record(Key,true));
    }
    B.ShowNotice=Plan%2 ? 1:2;
    B.TowStrap=Plan==1 || Plan==4 ? 1:2;
    PosadkaChapters::Reading R;
    assert(R.Decode(B.Encode()) && R.Page==73 && R.ShowNotice==B.ShowNotice && R.TowStrap==B.TowStrap);
    return R;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=73;N.Now=PosadkaStarlet::Step::Bed;
    N.Apron.Begin(Book(Plan),{});
    assert(N.Apron.Exit()==(Plan%2 ? 1:2) && N.Apron.City==(Plan<3));
    return N;
}
inline constexpr int Length=45;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    auto& V=N.Apron;
    const int Digit=End==2160 ? (Plan==4 ? 3-V.Exit():V.Exit()):
        End==2400 && Plan==4 ? V.Exit():End==3744 ? Pick(Plan):0;
    V.Advance(1./Hz,Digit,End==960 || (Plan%2 && End==1104));
    N.T=V.T;N.Clock=V.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
