// №62. Общие варианты для листа реплик, микшера и проверки загрузчика.
#pragma once
#include "../Source/Posadka35/PosadkaTourLines.h"

template<class Visit>
inline void TourTakes(Visit Inspect)
{
    using namespace PosadkaTour;
    Take V;
    const auto Show=[&](Phase P,const char* Name)
    {
        V.Cut(P);
        Inspect(Name,V);
    };
    Show(Phase::Idle,"Idle");
    for (bool Yard:{false,true})
    {
        V.Yard=Yard;
        Show(Phase::Entry,"Entry");
    }
    Show(Phase::Desk,"Desk");
    Show(Phase::Poster,"Poster");
    V.Seen=1;
    Show(Phase::Ledger,"Ledger");
    V.Seen=3;
    V.Reel=true;
    for (bool Yard:{false,true})
    {
        V.Yard=Yard;
        Show(Phase::Phone,"Phone");
    }
    V.Seen=7;
    Show(Phase::Match,"Match");
    Show(Phase::Wrong,"Wrong");
    Show(Phase::Reveal,"Reveal");
    V.Found=true;
    Show(Phase::Decide,"Decide");
    for (int Pick:{1,2,3})
    {
        V.Pick=Pick;V.Slip=0;V.Knock=false;
        V.Reel=Pick==3;V.Seen=V.Reel ? 7:3;
        Show(V.Answer(),Pick==1 ? "Warn":Pick==2 ? "Quiet":"Joint");
        Show(Phase::Stamp,"Stamp");
        for (int Slip:{1,2})
        {
            V.Slip=Slip;
            Show(Slip==1 ? Phase::Torn:Phase::Lost,Slip==1 ? "Torn":"Lost");
            Show(Phase::Review,"Review");
            if (Pick==3)
            {
                V.Knock=true;
                Show(Phase::Review,"Review");
                V.Knock=false;
            }
        }
    }
}
