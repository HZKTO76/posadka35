// №60. Общий проход для проверки игровых субтитров, шума, голоса и загрузчика.
#pragma once
#include "../Source/Posadka35/PosadkaSuiteLines.h"

template<class Visit>
inline void SuiteTakes(Visit Run)
{
    using namespace PosadkaSuite;
    Take V;
    Run("Idle",V);
    V.Cut(Phase::Entry);
    for (int Club:{1,2,3})
    {
        V.Club=Club;
        Run("Entry",V);
    }
    V.Club=1;
    for (bool Partner:{false,true})
    {
        V.Utug=Partner;
        V.Cut(Phase::Desk);
        Run("Desk",V);
        V.Cut(Phase::Wrong);
        Run("Wrong",V);
        V.Cut(Phase::Card);
        Run("Card",V);
        V.Seen|=Partner ? 2:1;
    }
    V.Cut(Phase::Choose);
    Run("Choose",V);
    for (int Pick:{1,2})
    {
        V.Pick=Pick;V.Helped=V.Echo=false;V.Reply=0;
        V.Cut(Phase::Answer);
        Run("Answer",V);
        V.Cut(Phase::Night);
        Run("Night",V);
        V.Cut(Phase::Signal);
        Run("Signal",V);
        for (bool Help:{false,true})
        {
            V.Helped=Help;V.Reply=Help ? 1:2;
            V.Echo=false;
            V.Cut(Phase::Support);
            Run("Support",V);
            if (Help)
            {
                V.Echo=true;
                Run("Support",V);
                V.Echo=false;
            }
            V.Cut(Phase::Review);
            Run("Review",V);
        }
    }
}
