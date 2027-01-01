// №77. Отложенные последствия №76, результат ввода и момент звонка.
#pragma once
#include "../Source/Posadka35/PosadkaLotLines.h"
#include <initializer_list>

template<class Visit>
inline void LotTakes(Visit Show)
{
    using namespace PosadkaLot;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Now=P;V.T=0.;
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    for (int Previous:{1,2,3})
    {
        V.Public=Previous==2;
        V.Family=Previous==3;
        Inspect(Phase::Entry,"Entry",{V.Public ? "m77_wire":V.Family ? "m77_number":"m77_hush","m77_north","m77_bid"});
    }
    V={};
    Inspect(Phase::Buzz,"Buzz",{""});
    for (bool Muted:{false,true})
    {
        V.Muted=Muted;V.Pick=0;
        Inspect(Phase::Reveal,"Reveal",{Muted ? "m77_raise":"m77_door","m77_sold",Muted ? "m77_heard":"m77_steps"});
        Inspect(Phase::Choice,"Choice",{});
        V.Pick=1;
        Inspect(Phase::After,"After",{"m77_run","m77_close","m77_count","","m77_name"});
        V.Pick=2;
        Inspect(Phase::After,"After",{Muted ? "m77_price":"m77_leave",Muted ? "m77_tape":"m77_buyer",
            "m77_call","","m77_late"});
    }
    Inspect(Phase::Review,"Review",{});
}
