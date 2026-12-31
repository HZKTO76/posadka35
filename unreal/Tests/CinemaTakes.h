// №64. Варианты диска и реплик. Каждая дорожка начинается в нулевом кадре.
#pragma once
#include "../Source/Posadka35/PosadkaCinemaLines.h"

template<class Visit>
inline void CinemaTakes(Visit Inspect)
{
    using namespace PosadkaCinema;
    Take V;
    const auto Show=[&](Phase P,const char* Name)
    {
        V.Cut(P);
        Inspect(Name,V);
    };
    Show(Phase::Idle,"Idle");
    for (int Sale:{1,2,3}) for (bool Shared:{false,true})
    {
        if (!Shared && Sale==3) continue;
        V.Sale=Sale;V.Shared=Shared;
        Show(Phase::Entry,"Entry");
    }
    Show(Phase::Desk,"Desk");
    for (bool Friend:{false,true}) for (bool Other:{false,true})
    {
        V={};
        V.Friend=Friend;V.Seen=Other ? 3-V.Bit():0;
        Show(Phase::Play,"Play");
        if (!Other) Show(Phase::Miss,"Miss");
        V.Pressed=V.Hit=true;V.Lock=V.Beat();
        Show(Phase::Play,"Play");
        V.Seen|=V.Bit();V.Clean=V.Seen;
        Show(Phase::Found,"Found");
    }
    for (int Pick:{1,2,3})
    {
        V.Pick=Pick;
        Show(Phase::Export,"Export");
        Show(Phase::Review,"Review");
    }
}
