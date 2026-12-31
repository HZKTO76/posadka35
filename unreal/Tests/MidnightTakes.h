// №70. Полные голосовые окна для разных встреч и исходов.
#pragma once
#include "../Source/Posadka35/PosadkaMidnightLines.h"

template<class Visit>
inline void MidnightTakes(Visit Inspect)
{
    using namespace PosadkaMidnight;
    Take V;
    const auto Show=[&](Phase P,const char* Name){V.Cut(P);Inspect(Name,V);};
    Show(Phase::Idle,"Idle");
    for (bool Stub:{false,true}) for (bool Told:{false,true}) for (bool Warned:{false,true})
    {
        V.Stub=Stub;V.Told=Told;V.Warned=Warned;
        Show(Phase::Entry,"Entry");
    }
    Show(Phase::Desk,"Desk");
    V.Item=1;
    Show(Phase::Inspect,"Inspect");
    V.Seen=1;V.Item=2;
    for (int Club:{1,2}) for (bool Warned:{false,true})
    {
        V.Club=Club;V.Warned=Warned;
        Show(Phase::Inspect,"Inspect");
    }
    V.Seen=3;
    Show(Phase::Switch,"Switch");
    V.Tsarev=true;
    Show(Phase::Debate,"Debate");
    Show(Phase::Choose,"Choose");
    V.Pick=1;
    Show(Phase::Count,"Count");
    V.Missed=true;
    Show(Phase::Miss,"Miss");
    for (int Pick:{1,2}) for (int Sent:{1,2,3}) for (int Club:{1,2,3})
    {
        V.Club=Club;V.Pick=Pick;V.Sent=Sent;V.Missed=Sent==2;
        Show(Phase::Broadcast,"Broadcast");
    }
    Show(Phase::Review,"Review");
}
