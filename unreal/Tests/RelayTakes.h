// №71. Разговор у стойки, три позиции ручки, помощь и два варианта ответа.
#pragma once
#include "../Source/Posadka35/PosadkaRelayLines.h"

template<class Visit>
inline void RelayTakes(Visit Inspect)
{
    using namespace PosadkaRelay;
    Take V;
    const auto Show=[&](Phase P,const char* Name){V.Cut(P);Inspect(Name,V);};
    Show(Phase::Idle,"Idle");
    for (bool City:{false,true}) for (bool Told:{false,true})
    {
        V.City=City;V.Told=Told;V.Code=1+int(!City)+int(!Told);
        for (int Option=0;Option<(City ? 2:3);++Option)
        {
            V.Notice=City ? 0:Option;
            V.Warned=City && Option;
            Show(Phase::Entry,"Entry");
        }
    }
    V.Entered=true;
    Show(Phase::Dial,"Dial");
    for (int Code:{1,2,3})
    {
        V.Code=Code;V.City=Code==1;V.Told=Code!=3;
        for (int Band:{1,2,3}) {V.Band=Band;Show(Phase::Listen,"Listen");}
    }
    V.Missed=true;
    Show(Phase::Miss,"Miss");
    V.Locked=true;
    for (bool Stub:{false,true}) for (bool Assist:{false,true})
    {
        V.Stub=Stub;V.Missed=V.Assisted=Assist;
        Show(Phase::Find,"Find");
    }
    Show(Phase::Choose,"Choose");
    for (int Pick:{1,2}) {V.Pick=Pick;Show(Phase::Answer,"Answer");}
    Show(Phase::Review,"Review");
}
