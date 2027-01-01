// №84. Показания, ответ на вызов и отказ независимы от исхода №83.
#pragma once
#include "../Source/Posadka35/PosadkaPriceLines.h"
#include <initializer_list>

template<class Visit>
inline void PriceTakes(Visit Show)
{
    using namespace PosadkaPrice;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    for (int Signal:{0,1,2})
    {
        V={};V.Signal=Signal;
        Inspect(Phase::Entry,"Entry",{Signal==2 ? "m84_safe":Signal ? "m84_cover":"m84_alone",
            "m84_ten","m84_out","m84_bag","m84_ward","m84_home"});
        V.Chosen=true;
        Inspect(Phase::Choice,"Choice",{});
        for (int Pick:{1,2})
        {
            V.Pick=Pick;V.Heard=V.Matched=false;
            if (Pick==1) Inspect(Phase::Source,"Source",{"m84_say","m84_rec","m84_hired","m84_raw"});
            else Inspect(Phase::Source,"Source",{"m84_go","m84_let","m84_sorry","m84_enough"});
            Inspect(Phase::Listen,"Listen",{});
            V.Heard=true;
            for (bool Live:{false,true})
            {
                V.Matched=Live;
                Inspect(Phase::After,"After",{Live ? "m84_port":"m84_off","m84_bargain","m84_both",
                    "m84_repeat",Live ? "m84_witness":"m84_quiet",Pick==1 ? "m84_keep":"m84_remember"});
            }
        }
        Inspect(Phase::Review,"Review",{});
    }
}
