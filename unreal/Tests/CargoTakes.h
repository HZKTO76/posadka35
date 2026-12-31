// №72. Каждая развилка диалога, оба порядка защёлок и все длительности сигнала.
#pragma once
#include "../Source/Posadka35/PosadkaCargoLines.h"

template<class Visit>
inline void CargoTakes(Visit Inspect)
{
    using namespace PosadkaCargo;
    Take V;
    const auto Show=[&](Phase P,const char* Scene){V.Cut(P);Inspect(Scene,V);};
    Show(Phase::Idle,"Idle");
    for (bool Copy:{false,true}) for (bool Warn:{false,true})
    {
        V.Tape=Copy;V.Warned=Warn;
        Show(Phase::Entry,"Entry");
    }
    V.Entered=true;
    Show(Phase::Choose,"Choose");
    for (int Strap:{1,2})
    {
        V.Strap=Strap;
        Show(Phase::Close,"Close");
        Show(Phase::Locks,"Locks");
        for (int Side:{Strap,3-Strap})
        {
            V.Side=Side;
            Show(Phase::Latch,"Latch");
            V.Mask|=Side;V.Side=0;
        }
        V.Mask=0;
    }
    V.Mask=3;
    for (bool City:{false,true})
    {
        V.City=City;
        Show(Phase::Alarm,"Alarm");
    }
    V.Armed=true;
    Show(Phase::Standby,"Standby");
    for (bool Stub:{false,true}) for (bool Tuned:{false,true})
    {
        V.Stub=Stub;V.Tuned=Tuned;
        Show(Phase::Call,"Call");
        V.Pick=Stub && Tuned ? 2:1;
        for (int Strap:{1,2})
        {
            V.Strap=Strap;V.City=Strap==2;
            Show(Phase::After,"After");
        }
        Show(Phase::Review,"Review");
        V.Pick=0;
    }
}
