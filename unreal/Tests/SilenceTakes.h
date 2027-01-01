// №76. Варианты реплик, оба подключения пульта, фон между фразами.
#pragma once
#include "../Source/Posadka35/PosadkaSilenceLines.h"
#include <initializer_list>

template<class Visit>
inline void SilenceTakes(Visit Show)
{
    using namespace PosadkaSilence;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",{});
    for (bool Hurt:{false,true}) for (bool Towed:{false,true})
    {
        V.Hurt=Hurt;V.Towed=Towed;V.Motor=Towed ? 2:1;
        Inspect(Phase::Entry,"Entry",{Hurt ? "m76_sleeve":"m76_ear",Towed ? "m76_rope":"m76_show","m76_fader"});
    }
    V={};V.Entered=true;
    for (bool Towed:{false,true}) for (int Monitor:{0,1,2})
    {
        V.Towed=Towed;V.Motor=Towed ? 2:1;V.Monitor=Monitor;
        Inspect(Phase::Listen,"Listen",{});
    }
    V={};V.Entered=V.Muted=true;V.Monitor=V.Motor;V.Fade=1.;
    for (bool Last:{false,true})
    {
        V.LastCall=Last;
        Inspect(Phase::Quiet,"Quiet",{"","m76_third",Last ? "m76_dad":"m76_ask"});
    }
    V.LastCall=false;
    Inspect(Phase::Choice,"Choice",{});
    V.Pick=1;
    Inspect(Phase::After,"After",{"m76_home","m76_answer","m76_keep","m76_keep_keys"});
    V.Pick=2;
    Inspect(Phase::After,"After",{"m76_stop","","m76_row","m76_son"});
    V.Pick=3;V.LastCall=true;
    Inspect(Phase::After,"After",{"m76_alone","m76_reply","m76_know",""});
    // Если доступны оба следа, у семейного дубля приоритет над обещанием.
    V.Mechanic=V.Family=true;
    Inspect(Phase::After,"After",{"m76_phone","m76_car","m76_number","m76_last"});
    Inspect(Phase::Review,"Review",{});
}
