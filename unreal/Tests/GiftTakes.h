// №82. Память о маршруте, отдельный образец смеха и запись ключа.
#pragma once
#include "../Source/Posadka35/PosadkaGiftLines.h"
#include <initializer_list>

template<class Visit>
inline void GiftTakes(Visit Show)
{
    using namespace PosadkaGift;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    const char* Roads[]={"m82_ring","m82_post","m82_post","m82_yard","m82_yard","m82_box"};
    for (int Road=0;Road<6;++Road)
    {
        V.Road=Road;
        Inspect(Phase::Entry,"Entry",{Roads[Road],"m82_silent","m82_tea","m82_sugar"});
    }
    V.Chosen=true;
    Inspect(Phase::Choice,"Choice",{});
    for (int Branch=0;Branch<4;++Branch)
    {
        V.Pick=std::max(1,Branch);
        V.Sample=Branch==1;
        V.Tape=Branch==3;
        V.Heard=V.Matched=false;
        Inspect(Phase::Source,"Source",{Branch==3 ? "m82_track":Branch==2 ? "m82_off":"m82_ask",
            Branch==3 ? "m82_mix":Branch==2 ? "m82_bass":Branch ? "m82_hotel":"m82_laugh","m82_wait"});
        Inspect(Phase::Listen,"Listen",{});
        V.Heard=true;
        for (bool Found:{false,true})
        {
            V.Matched=Found;
            Inspect(Phase::After,"After",{Found ? "m82_breath":"m82_tile",
                Branch==3 ? "m82_vika":Branch==2 ? "m82_alone":Branch ? "m82_take":"m82_gosha",
                "m82_bronze",Found ? "m82_together":"m82_promise"});
        }
    }
    Inspect(Phase::Review,"Review",{});
}
