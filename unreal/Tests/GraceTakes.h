// №85. Два решения №84, две версии поиска записи и два исхода.
#pragma once
#include "../Source/Posadka35/PosadkaGraceLines.h"
#include <initializer_list>

template<class Visit>
inline void GraceTakes(Visit Show)
{
    using namespace PosadkaGrace;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    constexpr const char* Entry[]={"m85_walk","m85_rec","m85_quay","m85_both"};
    for (int Signal:{0,1,2,3})
    {
        V={};V.Signal=Signal;
        Inspect(Phase::Entry,"Entry",{Entry[Signal],"m85_mayor","m85_blackmail","m85_seized","m85_return","m85_debt"});
        V.Chosen=true;
        Inspect(Phase::Choice,"Choice",{});
        for (int Pick:{1,2})
        {
            V.Pick=Pick;V.Heard=V.Matched=false;
            if (Pick==1) Inspect(Phase::Source,"Source",{"m85_phone","m85_fan","m85_line","m85_stop"});
            else Inspect(Phase::Source,"Source",{"m85_cut","m85_mix","m85_concert","m85_yellow"});
            Inspect(Phase::Listen,"Listen",{});
            V.Heard=true;
            for (bool Got:{false,true})
            {
                V.Matched=Got;
                Inspect(Phase::After,"After",{Got ? "m85_tape":"m85_miss",Got ? "m85_stay":"m85_whose",
                    Got ? "m85_wait":"m85_you","m85_say","m85_terms","m85_roof"});
            }
        }
        Inspect(Phase::Review,"Review",{});
    }
}
