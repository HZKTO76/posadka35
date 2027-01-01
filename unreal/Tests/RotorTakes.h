// №88. Три варианта посадки Рокко. По два ответа у реки при каждом исходе зависания.
#pragma once
#include "../Source/Posadka35/PosadkaRotorLines.h"
#include <initializer_list>

template<class Visit>
inline void RotorTakes(Visit Show)
{
    using namespace PosadkaRotor;
    Take V;
    const auto Inspect=[&](Phase P,const char* Name,double Clock,std::initializer_list<std::string_view> Keys)
    {
        V.Cut(P);V.Clock=Clock;
        Show(Name,V,Keys);
    };
    Inspect(Phase::Idle,"Idle",0.,{});
    constexpr const char* First[]={"m88_song","m88_lead","m88_whistle"};
    for (int Signal:{1,2,3})
    {
        V={};V.Signal=Signal;
        Inspect(Phase::Entry,"Entry",0.,{"m88_field","m88_guard","m88_bass"});
        Inspect(Phase::Board,"Board",9.,{First[Signal-1],"m88_belt","m88_low"});
        Inspect(Phase::Cruise,"Cruise",18.,{"m88_spin","m88_mix","m88_joke","m88_dock"});
        Inspect(Phase::Hover,"Hover",30.,{});
        for (bool Smooth:{false,true})
        {
            V.Smooth=Smooth;
            const double Call=Smooth ? 33.:39.;
            Inspect(Phase::Call,"Call",Call,{Smooth ? "m88_align":"m88_late","m88_two","m88_stall"});
            Inspect(Phase::Choice,"Choice",Call+9.,{});
            for (int Pick:{1,2})
            {
                V.Pick=Pick;
                if (Pick==1) Inspect(Phase::After,"After",Call+11.,{"m88_wait","m88_which","m88_order","m88_start"});
                else Inspect(Phase::After,"After",Call+11.,{"m88_now","m88_people","m88_beam","m88_solo"});
                Inspect(Phase::Review,"Review",Call+23.,{});
            }
        }
    }
}
