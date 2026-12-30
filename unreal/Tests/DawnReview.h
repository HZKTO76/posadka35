// Контрольный дубль со сквозной историей до №28. Единица времени 1/120 с.
#pragma once
#include "../Source/Posadka35/PosadkaStarlet.h"
#include "../Source/Posadka35/PosadkaDawnSound.h"
#include <cassert>
namespace DawnReview
{
constexpr int Ticks=25*120;
inline PosadkaChapters::Reading History(int Route)
{
    PosadkaChapters::Reading R;
    while (R.Page<28)
    {
        const int I=R.Page;
        if (I==23 && Route==4) R.WestPass=15;
        if (I==27 && Route==3) R.ShiftHelp=true;
        const int Pick=Route==3 && (I==4 || I==5 || I==25 || I==26) ? 3:
            (I==23 || (Route==3 && I==27) || (Route==2 && I==24)) ? 2:Route==4 && I==24 ? 3:1;
        assert(R.Record(Pick,true));
    }
    return R;
}
inline PosadkaStarlet::Night Start(int Route)
{
    PosadkaStarlet::Night N;
    assert(N.Trip.Choose(History(Route),std::min(Route,3)) && N.Trip.Route==Route);
    N.Number=28;N.Now=PosadkaStarlet::Step::Bed;
    N.Trip.Room();
    return N;
}
inline void Next(PosadkaStarlet::Night& N,int I,int Rate,int Outcome=0)
{
    N.Trip.Advance(1./Rate,I==1920 ? (Outcome==2 ? 2:1):0,I==2000 || (Outcome==0 && I==2092));
    N.T=N.Trip.T;N.Clock=N.Trip.Clock;
}
inline PosadkaStarlet::Night At(int Route,int End)
{
    auto N=Start(Route);
    for (int I=0;I<End;++I) Next(N,I,120);
    return N;
}
}
