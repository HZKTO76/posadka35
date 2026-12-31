// №69. Перебор источников реплик без UE, включая повтор, помощь и отказ.
#pragma once
#include "../Source/Posadka35/PosadkaAirliftLines.h"

template<class Visit>
inline void AirliftTakes(Visit Inspect)
{
    using namespace PosadkaAirlift;
    Take V;
    const auto Show=[&](Phase P,const char* Name){V.Cut(P);Inspect(Name,V);};
    Show(Phase::Idle,"Idle");
    for (int M:{0,1,2,3})
    {
        V.Memory=M;V.Code=M==3 ? 3:1;
        Show(Phase::Board,"Board");
    }
    V.Memory=0;V.Aboard=true;
    for (int I:{1,2,3}) {V.Code=I;Show(Phase::Ride,"Ride");}
    V.Heard=true;Show(Phase::Entry,"Entry");
    V.Entered=true;
    for (int I:{1,2,3}) {V.Code=I;Show(Phase::Sweep,"Sweep");}
    V.Missed=true;Show(Phase::Miss,"Miss");
    V.Printed=true;
    for (int Result:{0,1,2})
    {
        V.Copy=Result!=0;V.Missed=V.Assist=Result==2;
        Show(Phase::Proof,"Proof");
    }
    Show(Phase::Choose,"Choose");
    V.Missed=V.Assist=false;
    for (bool Copy:{false,true}) for (bool Told:{false,true})
    {
        V.Copy=Copy;V.Told=Told;
        V.Pick=1;
        for (bool Rent:{false,true}) {V.Rent=Rent;Show(Phase::Answer,"Answer");}
        V.Pick=2;
        Show(Phase::Answer,"Answer");
    }
    Show(Phase::Review,"Review");
}
