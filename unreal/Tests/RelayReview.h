// №71. Номера каналов выводятся из реального журнала главы.
#pragma once
#include "MidnightReview.h"

namespace RelayReview
{
inline int Pick(int Plan){return Plan<3 ? 1:2;}
inline int Found(int Plan){return Plan==2 ? 178:Plan==3 ? 174:118;} // десятые секунды
inline auto Book(int Plan)
{
    PosadkaChapters::Reading B;
    while (B.Page<71)
    {
        const int N=B.Page;
        const int Key=N==66 && Plan>=3 ? 2:N==69 && !(Plan%2) ? 2:N==70 && (Plan==2 || Plan==3) ? 2:1;
        assert(B.Record(Key,true));
    }
    B.FlightStub=Plan!=4;B.ShowNotice=Plan==3 ? 2:1;
    PosadkaChapters::Reading R;
    assert(R.Decode(B.Encode()) && R.Page==71 && R.FlightStub==B.FlightStub && R.ShowNotice==B.ShowNotice);
    return R;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=71;N.Now=PosadkaStarlet::Step::Bed;
    N.Relay.Begin(Book(Plan),{});
    assert(N.Relay.Code==(Plan==1 ? 1:Plan==3 ? 3:2));
    return N;
}
inline constexpr int Length=47;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    auto& V=N.Relay;
    const int Digit=End==1200 ? (Plan==2 ? 3:V.Code):End==1920 && Plan==2 ? V.Code:
        End==12*(Found(Plan)+128) ? Pick(Plan):0;
    V.Advance(1./Hz,Digit,(End==12*Found(Plan) && Plan!=3) || (Plan==2 && End==1872),Plan==3 && End==1872);
    N.T=V.T;N.Clock=V.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
