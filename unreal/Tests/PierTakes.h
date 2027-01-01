// №75. Только различающиеся варианты звука и реплик плюс игровые паузы.
#pragma once
#include "../Source/Posadka35/PosadkaPierLines.h"
#include <initializer_list>

template<class Visit>
inline void PierTakes(Visit Show)
{
    using namespace PosadkaPier;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    for (bool Hurt:{false,true}) for (bool Last:{false,true})
    {
        V.Hurt=Hurt;V.LastCall=Last;
        Inspect(Phase::Entry,"Entry",{Last ? "m75_together":"m75_breathe",Hurt ? "m75_arm":"m75_swim","m75_wing"});
    }
    V.LastCall=false;
    Inspect(Phase::Cast,"Cast",{});
    Inspect(Phase::Grip,"Grip",{"m75_grip"});
    Inspect(Phase::Boat,"Boat",{});
    V={};V.Pick=1;
    Inspect(Phase::Pull,"Pull",{"m75_gunwale","","m75_clear"});
    V.Pick=2;V.Rope=true;V.Mechanic=true;
    Inspect(Phase::Pull,"Pull",{"m75_tow","","m75_clear"});
    V.Mechanic=false;V.UnderDeck=true;
    Inspect(Phase::Pull,"Pull",{"m75_deck","","m75_clear"});
    V={};V.Pick=1;
    for (bool Saved:{false,true}) for (bool Last:{false,true})
    {
        V.Mechanic=Saved;V.LastCall=Last;
        Inspect(Phase::After,"After",{Saved ? "m75_phone":"m75_memory",Saved ? "m75_found":"m75_keys",
            Last ? "m75_father":"m75_minute"});
    }
    Inspect(Phase::Review,"Review",{});
}
