// №80. Целый и порванный корешки. Состояние конверта и снимок независимы.
#pragma once
#include "../Source/Posadka35/PosadkaReelLines.h"
#include <initializer_list>

template<class Visit>
inline void ReelTakes(Visit Show)
{
    using namespace PosadkaReel;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    for (bool Stub:{false,true})
    {
        V={};V.Stub=Stub;
        Inspect(Phase::Entry,"Entry",{"m80_first","m80_seat",Stub ? "m80_pass":"m80_fold"});
        Inspect(Phase::Search,"Search",{});
        V.Done=true;
        Inspect(Phase::Choice,"Choice",{});
        for (int Pick=1;Pick<=2+Stub;++Pick)
        for (bool Caught:{false,true})
        {
            V.Pick=Pick;V.Caught=Caught;V.Shot=false;
            Inspect(Phase::Source,"Source",{Caught ? "m80_mark":"m80_tear",
                Pick==1 ? "m80_case":Pick==2 ? "m80_own":"m80_booth",
                Pick==1 ? "m80_mic":Pick==2 ? "m80_lining":"m80_reel"});
            Inspect(Phase::Flash,"Flash",{});
            for (bool Shot:{false,true})
            {
                V.Shot=Shot;
                Inspect(Phase::After,"After",{Shot ? "m80_order":"m80_names",
                    Pick==3 ? "m80_time":Shot ? "m80_save":"m80_late",
                    Caught ? "m80_pen":"m80_piece",Caught ? "m80_together":"m80_both"});
            }
        }
        Inspect(Phase::Review,"Review",{});
    }
}
