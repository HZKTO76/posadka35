// №68. Независимые от контроллера варианты озвучки и немые такты.
#pragma once
#include "../Source/Posadka35/PosadkaLeftLines.h"

template<class Visit>
inline void LeftTakes(Visit Inspect)
{
    using namespace PosadkaLeft;
    Take V;V.Match=3;
    const auto Show=[&](Phase P,const char* Name){V.Cut(P);Inspect(Name,V);};
    Show(Phase::Idle,"Idle");
    for (bool Told:{false,true})
    {
        V.Told=Told;Show(Phase::Entry,"Entry");
    }
    V.Entered=true;V.Told=false;
    Show(Phase::Desk,"Desk");
    for (int Result:{1,2,3})
    {
        V.Result=Result;V.Gate=Result==3;V.Match=Result==1 ? 3:Result==2 ? 1:2;
        for (int I:{1,2,3}) {V.Playing=I;Show(Phase::Listen,"Listen");}
    }
    V.Track=V.Playing=V.Match;V.Heard=7;
    Show(Phase::Choose,"Choose");
    for (int Action:{1,2,3,4})
    {
        V.Result=Action==4 ? 3:1;V.Track=V.Playing=V.Match=Action==4 ? 2:3;
        V.Pick=std::min(Action,3);
        V.Bell=Action==3;V.Gate=Action==4;
        V.Told=false;V.Sent=false;
        Show(Phase::Verse,"Verse");
        if (V.Pick!=2) Show(Phase::Beat,"Beat");
        V.Sent=true;
        Show(Phase::Reply,"Reply");
        if (V.Pick==2) {V.Told=true;Show(Phase::Reply,"Reply");}
        Show(Phase::Review,"Review");
    }
}
