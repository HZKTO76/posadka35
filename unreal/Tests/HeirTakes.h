// №65. Варианты записи, перемотки и ответа Роме для проверки дублей.
#pragma once
#include "../Source/Posadka35/PosadkaHeirLines.h"

template<class Visit>
inline void HeirTakes(Visit Inspect)
{
    using namespace PosadkaHeir;
    Take V;
    const auto Show=[&](Phase P,const char* Name)
    {
        V.Cut(P);
        Inspect(Name,V);
    };
    Show(Phase::Idle,"Idle");
    for (int Copy:{0,1,2,3})
    {
        V.Copy=Copy;
        Show(Phase::Entry,"Entry");
    }
    Show(Phase::Desk,"Desk");
    Show(Phase::Play,"Play");
    V.Missed=true;
    Show(Phase::Miss,"Miss");
    V.Pressed=V.Hit=true;V.Lock=2.4;
    Show(Phase::Play,"Play");
    V.Heard=true;V.Missed=false;
    Show(Phase::Found,"Found");
    Show(Phase::Choose,"Choose");
    for (int Pick:{1,2,3})
    {
        V.Pick=Pick;
        Show(Phase::Copying,"Copying");
    }
    Show(Phase::Call,"Call");
    Show(Phase::Review,"Review");
}
