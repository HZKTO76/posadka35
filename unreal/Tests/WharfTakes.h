// №83. Ключи по прежней встрече, каждому ходу и трём исходам у двери.
#pragma once
#include "../Source/Posadka35/PosadkaWharfLines.h"
#include <initializer_list>

template<class Visit>
inline void WharfTakes(Visit Show)
{
    using namespace PosadkaWharf;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    for (bool Heard:{false,true}) for (int Road:{1,2,3})
    {
        V.Road=Road;V.Sample=Heard;
        Inspect(Phase::Entry,"Entry",{Heard ? "m83_loop":Road==1 ? "m83_roma":Road==2 ? "m83_alone":"m83_vika",
            "m83_ring","m83_air","m83_mute"});
    }
    V.Chosen=true;
    Inspect(Phase::Choice,"Choice",{});
    for (int Pick:{1,2,3})
    {
        V.Pick=Pick;V.Tape=Pick==3;
        V.Heard=V.Passed=V.Matched=false;
        Inspect(Phase::Source,"Source",{Pick==1 ? "m83_show":Pick==2 ? "m83_name":"m83_mark",
            Pick==1 ? "m83_prize":Pick==2 ? "m83_wait":"m83_number",
            Pick==1 ? "m83_wheels":Pick==2 ? "m83_second":"m83_turn"});
        Inspect(Phase::Listen,"Listen",{});
        V.Heard=true;
        for (int Exit:{0,1,2})
        {
            V.Passed=Exit!=0;V.Matched=Exit==2;
            Inspect(Phase::After,"After",{Exit==2 ? "m83_hold":Exit ? "m83_cover":"m83_own",
                "m83_date","m83_stage","m83_gift","m83_took","m83_bag"});
        }
    }
    Inspect(Phase::Review,"Review",{});
}
