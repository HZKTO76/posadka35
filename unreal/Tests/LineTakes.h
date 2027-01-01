// №81. Передаём те же условия читки и варианты маршрутов всем тестам приёмки.
#pragma once
#include "../Source/Posadka35/PosadkaLineLines.h"
#include <initializer_list>

template<class Visit>
inline void LineTakes(Visit Show)
{
    using namespace PosadkaLine;
    PosadkaChapters::Reading B;
    B.Page=81;
    const auto Emit=[&](const char* Name,Beat Part,int Pick,std::initializer_list<std::string_view> Ids)
    {
        Show(Name,Part,B,Pick,Ids);
    };
    Emit("None",Beat::None,0,{});
    Emit("Start",Beat::Start,0,{"m81_radio"});
    Emit("Highway",Beat::Highway,1,{"m81_swap"});
    B.ExitOrder=true;
    Emit("Highway",Beat::Highway,1,{"m81_order"});
    B.ExitOrder=false;
    for (int Lift:{1,2}) for (bool Paper:{false,true})
    {
        B.Choice[53]=Lift;
        B.LetterIntact=Paper;
        Emit("Yard",Beat::Yard,2,{Paper ? "m81_note":Lift==1 ? "m81_high":"m81_low"});
    }
    B.KeyEcho=true;B.Choice[76]=1;
    Emit("Garage",Beat::Garage,3,{"m81_knock"});
    B.Choice[42]=1;B.Choice[52]=3;B.Choice[45]=1;
    Emit("Garage",Beat::Garage,3,{"m81_key"});
    B.Choice[45]=3;
    Emit("Garage",Beat::Garage,3,{"m81_horn"});
    for (int Pick:{1,2,3})
    {
        Emit("Lost",Beat::Lost,Pick,{"m81_lost"});
        Emit("Call",Beat::Call,Pick,{"m81_beds",Pick==1 ? "m81_road":Pick==2 ? "m81_short":"m81_box",
            "m81_ring","m81_mirror"});
    }
}
