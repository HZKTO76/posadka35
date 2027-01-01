// №87. Утюг у ограды, Рома и Царёв на связи, отдельный дубль старой записи.
// Файлы поставки содержат только чистую речь, PCM16 LE моно 24 кГц.
#pragma once
#include "PosadkaRoccoSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaRocco::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Utug:return "Utug";
    case Voice::Tsarev:return "Tsarev";
    case Voice::Roma:return "Roma";
    default:return "";
    }
}
inline constexpr bool Demo(const Word& Part)
{
    return Part.Actor==Voice::Tsarev && Part.Id && std::string_view(Part.Id)=="m87_demo";
}
struct Line
{
    Word Part;
    int StartMs;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const auto& [Role,Id,Text,Silent]=L.Part;
    if (Silent || !Id || !*Id || !*Actor(Role) || L.StartMs<0 || L.StartMs%Limit ||
        (size_t(L.StartMs)+Limit)*96>Bed.size()) return false;

    const bool Live=Role==Voice::Utug;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Live ? 66:Demo(L.Part) ? 62:50,Live ? 54:Demo(L.Part) ? 51:61};
    if (Live) return PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit) &&
        PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);

    using Link=PosadkaOpenAir::Dialogue::Link;
    return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,
        Demo(L.Part) ? Link::Playback:Role==Voice::Roma ? Link::HandsFree:Link::Phone);
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,Loader Load)
{
    auto Bed=Foley::Sound(V);
    for (int I=0;I<V.Parts();++I)
    {
        const auto Part=V.Say(I);
        if (!Part.Silent && Part.Actor!=Voice::None && Part.Id && *Part.Id)
            Load(Bed,Line{Part,I*Limit});
    }
    return Bed;
}
std::vector<int16_t> Play(const Take& V);
}
