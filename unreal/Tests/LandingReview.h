// №89. Все допустимые комбинации свидетеля, знакомства Рокко, катера и спасения.
#pragma once
#include "RotorReview.h"
namespace LandingReview
{
inline constexpr int Plans=35,Ticks=72*120;
inline constexpr double Length=Ticks/120.;
struct Route {bool Witness;int Signal;bool Crew;int Pick;};
inline Route Path(int Plan)
{
    assert(Plan>=1 && Plan<=Plans);
    for (bool Witness:{false,true}) for (int Signal:{1,2,3}) for (bool Crew:{true,false})
        for (int Pick=1;Pick<=2+int(Witness || Signal!=2 || Crew);++Pick)
            if (--Plan==0) return {Witness,Signal,Crew,Pick};
    return {};
}
inline int Choice(int Plan){return Path(Plan).Pick;}
inline auto Book(int Plan)
{
    const auto D=Path(Plan);
    auto B=RotorReview::Book(D.Signal);
    B.PortWitness=D.Witness;
    assert(B.Record(D.Crew ? 1:2,true));
    PosadkaChapters::Reading R;
    assert(R.Decode(B.Encode()) && R.Page==89 && R.PortWitness==D.Witness);
    return R;
}
inline auto Start(int Plan)
{
    auto N=PosadkaStarlet::Night{};
    N.Number=89;N.Now=PosadkaStarlet::Step::Bed;
    N.Landing.Begin(Book(Plan),{});
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    const int Digit=Tick>=1080 && Tick<1620 ? 1:End==5040 ? Choice(Plan):0;
    N.Landing.Advance(1./Hz,Digit,End==1800 || End==5220,End==3600);
    N.T=N.Landing.T;N.Clock=N.Landing.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
