// №89. 12 сочетаний прежних решений и 35 доступных вариантов спасения.
#pragma once
#include "../Source/Posadka35/PosadkaLandingLines.h"
#include <initializer_list>

template<class Visit>
inline void LandingTakes(Visit Show)
{
    using namespace PosadkaLanding;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,double Clock,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);V.Clock=Clock;
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",0.,{});
    for (bool Witness:{false,true}) for (int Signal:{1,2,3}) for (bool Crew:{true,false})
    {
        V={};V.Witness=Witness;V.Signal=Signal;V.Crew=Crew;
        Inspect(Phase::Entry,"Entry",0.,{"m89_stop","m89_ears","m89_go"});
        Inspect(Phase::Trail,"Trail",9.,{});
        Inspect(Phase::Found,"Found",15.,{"m89_load","m89_crack","m89_deck","m89_loss"});
        Inspect(Phase::Signal,"Signal",27.,{});
        const auto Hint=Signal==1 ? "m89_tape":Signal==3 ? "m89_whistle":Crew ? "m89_motor":Witness ? "m89_pier":"m89_one";
        Inspect(Phase::Distress,"Distress",30.,{"m89_copy","m89_drift",Hint});
        Inspect(Phase::Choice,"Choice",39.,{});
        for (int Pick=1;Pick<=2+int(Witness || Signal!=2 || Crew);++Pick)
        {
            V.Pick=Pick;
            Inspect(Phase::Aim,"Aim",42.,{});
            if (Pick==1)
                Inspect(Phase::Pull,"Pull",43.5,{"m89_ring","m89_grab","m89_steps","m89_pulse","m89_collar"});
            else if (Pick==2)
                Inspect(Phase::Pull,"Pull",43.5,{"m89_catch","m89_teeth","m89_ramp","m89_turn","m89_wait"});
            else
            {
                const auto Way=Signal==1 ? "m89_voice":Signal==3 ? "m89_swim":Crew ? "m89_light":"m89_help";
                Inspect(Phase::Pull,"Pull",43.5,{"m89_ring",Way,"m89_here","m89_alive","m89_home"});
            }
            Inspect(Phase::Review,"Review",58.5,{});
        }
    }
}
