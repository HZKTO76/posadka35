// №70. Стенд, экранный экспорт и проверки на двух исходных ригах.
#pragma once
#include "AirliftReview.h"

namespace MidnightReview
{
inline int Pick(int Plan){return Plan<3 ? 1:2;}
inline int Sent(int Plan){return Plan==2 ? 2:Plan==4 ? 3:1;}
inline auto Book(int Plan)
{
    PosadkaChapters::Reading B;
    while (B.Page<70)
    {
        const int N=B.Page;
        const int Key=N==59 && Plan%2 ? 2:N==66 && Plan>=3 ? 2:N==69 && !(Plan%2) ? 2:1;
        assert(B.Record(Key,true));
    }
    B.FlightStub=Plan!=4;
    PosadkaChapters::Reading R;
    assert(R.Decode(B.Encode()) && R.Page==70 && R.FlightStub==B.FlightStub);
    return R;
}
inline auto Start(int Plan)
{
    PosadkaStarlet::Night N;
    N.Number=70;N.Now=PosadkaStarlet::Step::Bed;
    N.Midnight.Begin(Book(Plan),{});
    return N;
}
inline constexpr int Length=52;
inline void Next(PosadkaStarlet::Night& N,int Plan,int Tick,int Hz)
{
    const int End=Tick+120/Hz;
    auto& V=N.Midnight;
    const int Digit=End==1200 ? 1:End==2160 ? 2:End==4080 ? Pick(Plan):Plan==2 && End==4500 ? 3:0;
    V.Advance(1./Hz,Digit,Plan==2 ? End==4140:Plan!=4 && End==4260,
        End==3120 || (Plan==4 && End==4260));
    N.T=V.T;N.Clock=V.Clock;
}
inline auto At(int Plan,double Sec)
{
    auto N=Start(Plan);
    for (int I=0;I<std::lround(Sec*120.);++I) Next(N,Plan,I,120);
    return N;
}
}
