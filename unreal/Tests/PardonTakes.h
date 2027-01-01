// №90. Четыре исхода на пристани, два решения Ромы на крыше,
// два результата прослушивания и два ответа Утюгу.
#pragma once
#include "../Source/Posadka35/PosadkaPardonLines.h"
#include <initializer_list>

template<class Visit>
inline void PardonTakes(Visit Show)
{
    using namespace PosadkaPardon;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,double Clock,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);V.Clock=Clock;
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",0.,{});
    constexpr const char* ShoreKeys[]={"m90_collar","m90_pier","m90_bank","m90_watch"};
    for (int Rescue:{1,2,3,4}) for (bool Roma:{false,true})
    {
        V={};V.Rescue=Rescue;V.Roma=Roma;
        Inspect(Phase::Call,"Call",0.,{ShoreKeys[Rescue-1],"m90_lawyer","m90_mayor","m90_offer","m90_names","m90_window"});
        for (int Sample:{0,1,2})
        {
            V.Sample=Sample;
            Inspect(Phase::Scan,"Scan",18.+3.*Sample,{});
        }
        for (bool Heard:{false,true})
        {
            V.Heard=Heard;
            if (Heard) Inspect(Phase::Clue,"Clue",24.,{"m90_drag","m90_clock"});
            Inspect(Phase::Choice,"Choice",Heard ? 30.:24.,{});
            for (int Pick:{1,2})
            {
                V.Pick=Pick;
                if (Pick==1)
                    Inspect(Phase::Message,"Message",33.,{"m90_tell",Heard ? "m90_bells":"m90_paper",Heard ? "m90_send":"m90_wait"});
                else Inspect(Phase::Message,"Message",33.,{"m90_voicemail","m90_mash","m90_home"});
                Inspect(Phase::Pass,"Pass",42.,{});
                Inspect(Phase::Trap,"Trap",45.,{"m90_disc","m90_deal","m90_square","m90_friend"});
                Inspect(Phase::Switch,"Switch",57.,{});
                Inspect(Phase::Raid,"Raid",60.,{Pick==2 ? "m90_unread":Heard ? "m90_copy":"m90_line",
                    "m90_door",Roma ? "m90_roma":"m90_gear","m90_room"});
                Inspect(Phase::Review,"Review",72.,{});
            }
        }
    }
}
inline const char* PardonSource(PosadkaPardon::Dialogue::Channel Via)
{
    using C=PosadkaPardon::Dialogue::Channel;
    return Via==C::Phone ? "phone":Via==C::Playback ? "playback":Via==C::Door ? "door":"direct";
}
