// №63. Развилки для проверки загрузчика, звука и листа записи.
#pragma once
#include "../Source/Posadka35/PosadkaSoloLines.h"

template<class Visit>
inline void SoloTakes(Visit Inspect)
{
    using namespace PosadkaSolo;
    Take V;
    const auto Show=[&](Phase P,const char* Name)
    {
        V.Cut(P);
        Inspect(Name,V);
    };
    Show(Phase::Idle,"Idle");
    for (bool Stub:{false,true}) for (bool Told:{false,true})
    {
        V.Stub=Stub;V.Told=Told;
        Show(Phase::Entry,"Entry");
    }
    Show(Phase::Choose,"Choose");
    for (int Pick:{1,2,3})
    {
        V.Pick=Pick;V.Assist=V.Knock=false;
        Show(Phase::Till,"Till");
        for (bool Assist:{false,true})
        {
            V.Assist=Assist;
            for (bool Knock:{false,true})
            {
                V.Knock=Knock;
                Show(Phase::Count,"Count");
            }
            Show(Phase::Live,"Live");
        }
    }
    V.Assist=V.Knock=false;
    for (int Hits:{0,1,2})
    {
        V.Hits=Hits;V.Shared=Hits==2;
        Show(Phase::Miss,"Miss");
    }
    Show(Phase::Retry,"Retry");
    V.Hits=3;V.Passed=true;
    for (bool Shared:{false,true})
    {
        V.Pick=Shared ? 3:1;V.Shared=Shared;
        Show(Phase::Verse,"Verse");
        Show(Phase::Call,"Call");
        Show(Phase::Review,"Review");
    }
}
