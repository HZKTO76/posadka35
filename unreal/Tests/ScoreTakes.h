// №66. Решения из №49 и №65, оба порядка улик и оба ответа Утюга.
#pragma once
#include "../Source/Posadka35/PosadkaScoreLines.h"

template<class Visit>
inline void ScoreTakes(Visit Inspect)
{
    using namespace PosadkaScore;
    Take V;
    const auto Show=[&](Phase P,const char* Name)
    {
        V.Cut(P);
        Inspect(Name,V);
    };
    Show(Phase::Idle,"Idle");
    for (int Copy:{1,2,3}) for (bool Waiver:{false,true})
    {
        V.Copy=Copy;V.Waiver=Waiver;
        Show(Phase::Entry,"Entry");
    }
    Show(Phase::Desk,"Desk");
    Show(Phase::Sweep,"Sweep");
    V.Missed=true;
    Show(Phase::Miss,"Miss");
    V.Pressed=V.Hit=true;V.Lock=2.4;
    Show(Phase::Sweep,"Sweep");
    V.Missed=false;
    for (int First:{1,2})
    {
        V.Seen=0;
        if (First==1) Show(Phase::Pass,"Pass");
        else Show(Phase::Joint,"Joint");
        V.Seen=First;
        if (First==1) Show(Phase::Joint,"Joint");
        else Show(Phase::Pass,"Pass");
    }
    V.Seen=3;
    Show(Phase::Plan,"Plan");
    Show(Phase::Choose,"Choose");
    for (int Pick:{1,2})
    {
        V.Pick=Pick;
        Show(Phase::Answer,"Answer");
    }
    Show(Phase::Review,"Review");
}
