#pragma once
#include "../Source/Posadka35/PosadkaBackwaterLines.h"

template<class Visit>
inline void BackwaterTakes(Visit Inspect)
{
    using namespace PosadkaBackwater;
    Take V;
    const auto Show=[&](Phase P,const char* Name){V.Cut(P);Inspect(Name,V);};
    Show(Phase::Idle,"Idle");
    for (bool Convoy:{false,true}) for (bool Mechanic:{false,true})
    {
        V.Convoy=Convoy;V.Mechanic=Mechanic;
        Show(Phase::Entry,"Entry");
    }
    V.Entered=true;
    Show(Phase::Course,"Course");
    for (bool Mechanic:{false,true})
    {
        V.Mechanic=Mechanic;V.Aimed=false;
        for (int Side:{1,2}) {V.Side=Side;Show(Phase::Turn,"Turn");}
        V.Aimed=true;V.Side=V.SafeSide();V.Roll=V.Side==1 ? -Bank:Bank;
        Show(Phase::Approach,"Approach");
    }
    Show(Phase::Level,"Level");
    V.Levelled=true;V.Roll=0.;
    Show(Phase::Final,"Final");
    for (bool Convoy:{false,true}) {V.Convoy=Convoy;Show(Phase::Brace,"Brace");}
    for (int Pick:{1,2})
    {
        V.Pick=Pick;V.Braced=Pick==1;
        for (bool Mechanic:{false,true})
        {
            V.Mechanic=Mechanic;V.Side=V.SafeSide();
            Show(Phase::Splash,"Splash");
        }
        for (bool LastCall:{false,true})
        {
            V.LastCall=LastCall;
            Show(Phase::After,"After");
        }
    }
    Show(Phase::Review,"Review");
}
