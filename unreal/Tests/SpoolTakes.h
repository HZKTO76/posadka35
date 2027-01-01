// №78. Два состояния кассеты, четыре варианта входного сигнала.
#pragma once
#include "../Source/Posadka35/PosadkaSpoolLines.h"
#include <initializer_list>

template<class Visit>
inline void SpoolTakes(Visit Show)
{
    using namespace PosadkaSpool;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    for (bool Recorded:{false,true})
    {
        V.Recorded=Recorded;
        Inspect(Phase::Entry,"Entry",{Recorded ? "m78_promise":"m78_delay","m78_bside","m78_our"});
    }
    V={};
    Inspect(Phase::Choice,"Choice",{});
    for (int Route:{0,1,2,3})
    {
        V.Pick=Route ? Route:1;
        V.Recorded=Route==1;
        V.Engineer=Route==3;
        V.Caught=false;
        Inspect(Phase::Source,"Source",{Route==1 ? "m78_turn":Route==2 ? "m78_call":Route==3 ? "m78_stem":"m78_blank",
            Route==1 ? "m78_live":Route==3 ? "m78_iso":"m78_crossing"});
        Inspect(Phase::Listen,"Listen",{});
        for (bool Caught:{false,true})
        {
            V.Caught=Caught;
            Inspect(Phase::After,"After",{Route==1 ? "m78_rhyme":Route==3 ? "m78_tail":"m78_debt",
                Route==1 ? "m78_seven":Route==3 ? "m78_help":"m78_gate",Caught ? "m78_knock":"m78_miss",
                Route==1 ? "m78_return":Route==3 ? "m78_duet":"m78_cover",Caught ? "m78_keys":"m78_ride"});
        }
    }
    Inspect(Phase::Review,"Review",{});
}
