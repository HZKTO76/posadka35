// №67. Варианты речи, включая отказ от замера и оба ответа на №66.
#pragma once
#include "../Source/Posadka35/PosadkaMeetLines.h"

template<class Visit>
inline void MeetTakes(Visit Inspect)
{
    using namespace PosadkaMeet;
    Take V;
    const auto Show=[&](Phase P,const char* Name)
    {
        V.Cut(P);
        Inspect(Name,V);
    };
    Show(Phase::Idle,"Idle");
    for (bool Tell:{false,true})
    {
        V.Told=Tell;
        Show(Phase::Entry,"Entry");
    }
    V.Entered=true;
    Show(Phase::Dial,"Dial");
    V.Target=5;
    Show(Phase::Dial,"Dial");
    V.Target=0;V.Drop=5.;
    Show(Phase::Dial,"Dial");
    V.Drop=0.;
    V.Missed=true;
    for (int Code:{1,2,3})
    {
        V.Error=Code;
        Show(Phase::Miss,"Miss");
    }
    V.Error=0;V.Marked=true;
    for (bool Lift:{false,true}) for (int Level:{0,1,2})
    {
        V.Lift=Lift;V.Measured=Level>0;V.Missed=V.Assist=Level==2;
        V.Height=V.Target=V.Measured ? 45:0;
        V.Drop=V.Height;
        Show(Phase::Mark,"Mark");
    }
    Show(Phase::Choose,"Choose");
    for (int Pick:{1,2,3})
    {
        V.Pick=Pick;
        Show(Phase::Answer,"Answer");
    }
    Show(Phase::Kin,"Kin");
    Show(Phase::Review,"Review");
}
