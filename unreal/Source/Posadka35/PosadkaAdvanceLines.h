// №52 «Шумовой порог». Имя файла, реплика и говорящий идут из Take::Say.
#pragma once
#include "PosadkaAdvanceSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaAdvance::Dialogue
{
using PosadkaOpenAir::Dialogue::Limit;

inline const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    case Voice::Victoria:return "Victoria";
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
    const auto& [Role,Key,Text]=L.Part;
    if (!Key || !*Key || L.StartMs<0 || L.StartMs%Limit || size_t(L.StartMs)*96>=Bed.size()) return false;
    if (Role!=Voice::Victoria)
    {
        using Person=PosadkaOpenAir::Voice;
        const auto Live=Role==Voice::Tsarev ? Person::Tsarev:Role==Voice::Utug ? Person::Utug:Person::None;
        return PosadkaOpenAir::Dialogue::Overlay(Bed,{{Key,Live},L.StartMs,Text},Data,Bytes);
    }
    // Телефон справа. Подрезаем низ и верх только у входящего голоса,
    // сигнал эфира и шумы мастерской идут напрямую в два канала.
    const PosadkaConvoy::Dialogue::Line Mic{{},Key,Actor(Role),Text,L.StartMs,Limit,50,62};
    return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,PosadkaOpenAir::Dialogue::Link::Phone);
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,const PosadkaSound::Master* Master,Loader Load)
{
    auto Bed=Foley::Sound(V,Master);
    Take At=V;
    for (int I=0;I<int(Bed.size()/(Limit*96));++I)
    {
        At.T=I*(Limit*.001);
        const auto Part=At.Say();
        if (Part.Actor!=Voice::None && *Part.Id) Load(Bed,Line{Part,I*Limit});
    }
    return Bed;
}

std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Master=nullptr);
}
