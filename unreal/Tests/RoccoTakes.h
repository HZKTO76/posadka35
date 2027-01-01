// №87. Шесть входов от №86. Для каждого решения своя удача и общий выход при промахе.
#pragma once
#include "../Source/Posadka35/PosadkaRoccoLines.h"
#include <initializer_list>

template<class Visit>
inline void RoccoTakes(Visit Show)
{
    using namespace PosadkaRocco;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    constexpr const char* Entry[]={"m87_hotel","m87_tower","m87_tail"};
    for (int Signal:{1,2,3,5,6,7})
    {
        V={};V.Signal=Signal;
        Inspect(Phase::Entry,"Entry",{Entry[(Signal&3)-1],"m87_field","m87_rotor","m87_fence"});
        Inspect(Phase::Choice,"Choice",{});
        for (int Pick=1;Pick<=(Signal>4 ? 3:2);++Pick)
        {
            V.Pick=Pick;
            if (Pick==1) Inspect(Phase::Source,"Source",{"m87_kitchen","m87_find","m87_demo"});
            if (Pick==2) Inspect(Phase::Source,"Source",{"m87_collar","m87_wait","m87_gently"});
            if (Pick==3) Inspect(Phase::Source,"Source",{"m87_roof","m87_pair","m87_door"});
            Inspect(Phase::Listen,"Listen",{});
            for (bool Won:{false,true})
            {
                V.Matched=Won;
                if (!Won) Inspect(Phase::After,"After",{"m87_start","m87_where","m87_follow","m87_catch"});
                else if (Pick==1) Inspect(Phase::After,"After",{"m87_ear","m87_knows","m87_hand","m87_stay"});
                else if (Pick==2) Inspect(Phase::After,"After",{"m87_clip","m87_gate","m87_slow","m87_here"});
                else Inspect(Phase::After,"After",{"m87_seat","m87_second","m87_shut","m87_both"});
                Inspect(Phase::Review,"Review",{});
            }
        }
    }
}
