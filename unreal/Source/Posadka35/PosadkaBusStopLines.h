// №54. У остановки Царёв слева, Утюг справа. Трое остальных на громкой связи.
#pragma once
#include "PosadkaBusStopSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaBusStop::Dialogue
{
using PosadkaOpenAir::Dialogue::Limit;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Anton:return "Anton";
    case Voice::Kasper:return "Kasper";
    case Voice::Vika:return "Vika";
    default:return "";
    }
}
struct Line
{
    Take::Word Part;
    int StartMs;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const auto [Role,Key,Text]=L.Part;
    if (!Key || !*Key || !*Actor(Role) || L.StartMs<0 || L.StartMs%Limit ||
        size_t(L.StartMs)*96>=Bed.size()) return false;
    if (Role==Voice::Tsarev || Role==Voice::Utug)
    {
        using Person=PosadkaOpenAir::Voice;
        const auto Live=Role==Voice::Tsarev ? Person::Tsarev:Person::Utug;
        return PosadkaOpenAir::Dialogue::Overlay(Bed,{{Key,Live},L.StartMs,Text},Data,Bytes);
    }
    // Фильтр телефона применяется к голосу до подмешивания, фон улицы остаётся широким.
    const PosadkaConvoy::Dialogue::Line Mic{{},Key,Actor(Role),Text,L.StartMs,Limit,57,60};
    return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,PosadkaOpenAir::Dialogue::Link::HandsFree);
}

template<typename Loader>
inline std::vector<int16_t> Render(const Take& V,Loader Load)
{
    auto Bed=Foley::Sound(V);
    Take At=V;
    for (int I=0;I<int(Bed.size()/(Limit*96));++I)
    {
        At.T=I*(Limit*.001);
        const auto Part=At.Say();
        if (Part.Actor!=Voice::None && Part.Id && *Part.Id) Load(Bed,Line{Part,I*Limit});
    }
    return Bed;
}

std::vector<int16_t> Play(const Take& V);
}
