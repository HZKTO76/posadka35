// №72. Порядок замков, ремень и момент крика варьируются независимо.
#pragma once
#include "RelayReview.h"

namespace CargoReview
{
inline int Pick(int Plan){return Plan%2 ? 1:2;}
inline int Strap(int Plan){return Plan==1 || Plan==4 ? 1:2;}
inline auto Book(int Plan)
{
    PosadkaChapters::Reading B;
    while (B.Page<72)
    {
        const int N=B.Page;
        const int Key=N==69 && Plan>2 ? 2:N==70 ? Strap(Plan):N==71 ? 3-Pick(Plan):1;
        assert(B.Record(Key,true));
    }
    B.FlightStub=Plan==1 || Plan==4;B.RadioMark=Plan<3;
    PosadkaChapters::Reading R;
    assert(R.Decode(B.Encode()) && R.Page==72 && R.FlightStub==B.FlightStub && R.RadioMark==B.RadioMark);
    return R;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=72;N.Now=PosadkaStarlet::Step::Bed;
    N.Cargo.Begin(Book(Plan),{});
    return N;
}
inline constexpr int Length=47;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    auto& V=N.Cargo;
    const int Digit=End==1200 ? Strap(Plan):End==2160 ? Pick(Plan):End==2400 ? 3-Pick(Plan):0;
    V.Advance(1./Hz,Digit,End==3480 || (Pick(Plan)==1 && Tick<3582 && End>=3582));
    N.T=V.T;N.Clock=V.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
