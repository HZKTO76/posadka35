// №91. Выбор у стены с обоими ритмами, без ответа и с протоколом.
#pragma once
#include "../Source/Posadka35/PosadkaDeskLines.h"
#include <initializer_list>

template<class Visit>
inline void DeskTakes(Visit Show)
{
    using namespace PosadkaDesk;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,double Clock,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);V.Clock=Clock;
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",0.,{});
    for (bool Roma:{false,true}) for (bool Starlet:{false,true}) for (int Call:{0,1,2})
    {
        V={};V.Roma=Roma;V.Starlet=Starlet;V.Called=Call!=0;V.CopyHeld=Call==2;
        Inspect(Phase::Entry,"Entry",0.,{"m91_place","m91_name","m91_offer","m91_stolen","m91_cell","m91_only"});
        Inspect(Phase::Choice,"Choice",18.,{});
        if (V.CopyHeld) Inspect(Phase::Copy,"Copy",18.,{"m90_offer","m90_names","m90_window"});
        for (int Branch=0;Branch<3+int(V.CopyHeld);++Branch)
        {
            const int Pick=Branch==0 ? 1:Branch;
            V.Pick=Pick;V.Rhythm=V.Matched=Branch==0;
            if (Pick==1)
                Inspect(Phase::Answer,"Answer",30.,{V.Matched ? "m91_anton":"m91_two","m91_choose",
                    V.Matched ? "m91_seat":Starlet ? "m91_demo":"m91_laugh","m91_stay"});
            else if (Pick==2)
                Inspect(Phase::Answer,"Answer",30.,{"m91_conditions","m91_pass","m91_address","m91_silence"});
            else
                Inspect(Phase::Answer,"Answer",30.,{"m91_both","m91_words","m91_submit","m91_stamp"});
            Inspect(Phase::Paper,"Paper",42.,{});
            const auto Last=Roma ? "m91_roma":Pick==3 ? "m91_page":Pick==2 ? "m91_later":Call ? "m91_refrain":"m91_unheard";
            Inspect(Phase::Exit,"Exit",45.,{"m91_move","m91_line",Last});
            Inspect(Phase::Review,"Review",54.,{});
        }
    }
}
