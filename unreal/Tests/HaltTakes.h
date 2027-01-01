// №79. С дороги врач уже вызван только при третьем выборе.
#pragma once
#include "../Source/Posadka35/PosadkaHaltLines.h"
#include <initializer_list>

template<class Visit>
inline void HaltTakes(Visit Show)
{
    using namespace PosadkaHalt;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    for (bool Called:{false,true})
    {
        V.Called=Called;V.Pick=Called ? 3:0;
        Inspect(Phase::Entry,"Entry",{Called ? "m79_soon":"m79_hut","m79_ice","m79_breath"});
        Inspect(Phase::Lift,"Lift",{});
    }
    V={};V.Done=true;
    Inspect(Phase::Choice,"Choice",{});
    for (int Pick:{1,2,3})
    {
        V.Pick=Pick;V.Called=Pick==3;
        for (bool Caught:{false,true})
        {
            V.Caught=Caught;
            Inspect(Phase::Source,"Source",{Caught ? "m79_hold":"m79_catch",
                Pick==1 ? "m79_door":Pick==2 ? "m79_rhyme":"m79_pain",
                Pick==1 ? "m79_word":Pick==2 ? "m79_verse":"m79_hand"});
        }
        Inspect(Phase::Listen,"Listen",{});
        Inspect(Phase::After,"After",{Pick==1 ? "m79_return":Pick==2 ? "m79_stay":"m79_twice",
            "m79_ticket","m79_near","m79_empty"});
        Inspect(Phase::Review,"Review",{});
    }
}
