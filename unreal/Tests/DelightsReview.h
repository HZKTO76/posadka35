// Идём в «Дилайтс» после настоящего прохождения балкона.
// В третьем монтаже пятый шаг опаздывает. Привязка к тактам 1/120 с.
#pragma once
#include "StepsReview.h"
namespace DelightsReview
{
constexpr int Ticks=27*120;
inline PosadkaChapters::Reading History(int Mix)
{
    auto B=DawnReview::History(3);
    assert(B.Record(3,true));
    B.DawnEcho=true;
    PosadkaSteps::Take V;
    V.Begin(B);
    for (int I=0;I<32*120;++I)
    {
        const int Frame=Mix==3 && I>=1350 ? (I<1412+60 ? 0:I-60):I;
        V.Advance(1./120.,StepsReview::Keys(Frame,Mix));
    }
    assert(V.Saved() && V.Mix==Mix && V.Late==(Mix==3 ? 16u:0u) && B.Record(Mix,true));
    B.StepsLate=V.Late;
    B.StepsTogether=V.Together();
    return B;
}
inline PosadkaStarlet::Night Start(int Mix)
{
    PosadkaStarlet::Night N;
    N.Number=30;N.Now=PosadkaStarlet::Step::Desk;
    N.Show.Begin(History(Mix));
    return N;
}
inline PosadkaDelights::Input Keys(int I,int Mix)
{
    bool Act=I==8*120;
    for (int J=0;J<6;++J)
    {
        // Квантовать на общую границу кадра в 30, 60 и 120 Гц.
        const int Ms=PosadkaSteps::FootMs(J,Mix==3 ? 16:0);
        Act|=I==8*120+4*((Ms*30+500)/1000);
    }
    return {Act,I==19*120 ? Mix:0};
}
inline void Next(PosadkaStarlet::Night& N,int I,int Hz,int Mix)
{
    N.Show.Advance(1./Hz,Keys(I,Mix));
    N.T=N.Show.T;N.Clock=N.Show.Clock;
}
inline PosadkaStarlet::Night At(int Mix,int End)
{
    auto N=Start(Mix);
    for (int I=0;I<End;++I) Next(N,I,120,Mix);
    return N;
}
}
