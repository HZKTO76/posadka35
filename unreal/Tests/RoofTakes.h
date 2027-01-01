// №86. Четыре входа, попадание и промах. Предупреждение Ромы только с записью №85.
#pragma once
#include "../Source/Posadka35/PosadkaRoofLines.h"
#include <initializer_list>

template<class Visit>
inline void RoofTakes(Visit Show)
{
    using namespace PosadkaRoof;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    constexpr const char* Entry[]={"m86_lead","m86_lead_tape","m86_way","m86_way_tape"};
    constexpr const char* Decision[]={"m86_give","m86_keep","m86_warn"};
    constexpr const char* Answer[]={"m86_hide","m86_leave","m86_watch"};
    constexpr const char* End[]={"m86_home","m86_late","m86_thanks"};
    for (int Signal:{0,1,2,3})
    {
        V={};V.Started=true;V.Signal=Signal;V.Partner=(Signal&2)!=0;
        Inspect(Phase::Entry,"Entry",{Entry[Signal],"m86_guest","m86_dawn","m86_promise","m86_hatch","m86_wind"});
        V.Chosen=true;
        Inspect(Phase::Listen,"Listen",{});
        for (bool Heard:{false,true})
        {
            V.Pick=0;V.Heard=true;V.Matched=Heard;
            if (Heard) Inspect(Phase::After,"After",{"m86_dog","m86_call","m86_whistle","m86_remember"});
            else Inspect(Phase::After,"After",{"m86_noise","m86_loose","m86_still","m86_clear"});
            Inspect(Phase::Choice,"Choice",{});
            for (int Pick=1;Pick<=2+(Signal&1);++Pick)
            {
                V.Pick=Pick;
                Inspect(Phase::Source,"Source",{"m86_hello",V.Partner ? "m86_below_utug":"m86_below",
                    Decision[Pick-1],Answer[Pick-1],End[Pick-1]});
                Inspect(Phase::Review,"Review",{});
            }
        }
    }
}
