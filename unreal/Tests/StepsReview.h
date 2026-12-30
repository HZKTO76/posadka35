// Повтор воспроизводимого дубля №29. Точки ввода в единицах 1/120 с.
#pragma once
#include "DawnReview.h"
namespace StepsReview
{
constexpr int Ticks=31*120;
inline PosadkaStarlet::Night Start()
{
    auto B=DawnReview::History(3);
    assert(B.Record(3,true));
    B.DawnEcho=true;
    PosadkaStarlet::Night N;
    N.Number=29;
    N.Now=PosadkaStarlet::Step::Bed;
    N.Steps.Begin(B);
    return N;
}
inline PosadkaSteps::Input Keys(int I,int Mix)
{
    const int F=I-692;
    const bool Step=F>=0 && F<6*180 && F%180==0;
    return {Step && F/180%2==0,Step && F/180%2!=0,I==2360,I==2880 ? Mix:0};
}
inline void Next(PosadkaStarlet::Night& N,int I,int Hz,int Mix)
{
    N.Steps.Advance(1./Hz,Keys(I,Mix));
    N.T=N.Steps.T;
    N.Clock=N.Steps.Clock;
}
// Ошибка на первом шаге. Тот же ввод, что в StepsWorld::Slip.
inline PosadkaSteps::Input Catch(const PosadkaSteps::Take& V)
{
    if (V.Now!=PosadkaSteps::Phase::Wait) return {};
    const bool Left=V.Braced==V.Left();
    return {Left,!Left,false,0};
}
inline PosadkaStarlet::Night At(int Mix,int End,bool Slip=false)
{
    auto N=Start();
    for (int I=0;I<End;++I)
    {
        if (!Slip) Next(N,I,120,Mix);
        else
        {
            N.Steps.Advance(1./120.,N.Steps.Done ? PosadkaSteps::Input{}:Catch(N.Steps));
            N.T=N.Steps.T;
            N.Clock=N.Steps.Clock;
        }
    }
    return N;
}
}
