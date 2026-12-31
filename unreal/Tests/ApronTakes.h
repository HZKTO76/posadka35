// №73. Отдельно проигрываем сигнал, пропуск, оба ошибочных поворота,
// возврат указателя и все различные развилки в диалогах.
#pragma once
#include "../Source/Posadka35/PosadkaApronLines.h"

template<class Visit>
inline void ApronTakes(Visit Inspect)
{
    using namespace PosadkaApron;
    Take V;
    const auto Show=[&](Phase P,const char* Name){V.Cut(P);Inspect(Name,V);};
    Show(Phase::Idle,"Idle");
    for (bool Warned:{false,true}) for (bool Mechanic:{false,true})
    {
        V.Warned=Warned;V.Mechanic=Mechanic;
        Show(Phase::Entry,"Entry");
    }
    V.Entered=true;
    Show(Phase::Standby,"Standby");
    Show(Phase::Signal,"Signal");
    for (bool Mechanic:{false,true})
    {
        V.Mechanic=Mechanic;
        for (int Mute:{1,2})
        {
            V.Mute=Mute;
            V.RunoutSeconds=Mute==1 ? (Mechanic ? 1.2:.8):0.;
            Show(Phase::Cut,"Cut");
            V.RunoutSeconds=0.;
        }
        Show(Phase::Guide,"Guide");
        V.Side=V.Exit();Show(Phase::Turn,"Turn");
        V.Side=3-V.Exit();Show(Phase::Turn,"Turn");
        V.WasWrong=true;V.Side=V.Exit();Show(Phase::Turn,"Turn");
        V.Side=0;V.WasWrong=false;
    }
    V.Side=V.Exit();V.Guided=true;
    for (bool City:{false,true})
    {
        V.City=City;Show(Phase::Call,"Call");
    }
    V.Heard=true;
    Show(Phase::Choose,"Choose");
    for (int Option:{0,1,2,3}) for (int Mute:{1,2})
    {
        V.City=Option==0;
        V.Notice=Option<2 ? 0:Option-1;
        V.Pick=V.Convoy() ? 2:1;
        V.Mute=Mute;V.Tape=bool((Option+Mute)%2);
        Show(Phase::After,"After");
        Show(Phase::Review,"Review");
    }
}
