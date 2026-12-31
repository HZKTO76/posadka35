// №63. Речь поступает отдельными моно PCM16 LE 24 кГц. У сетки Live нет дублей.
#pragma once
#include "PosadkaSoloSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaSolo::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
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
    Word Part;
    int StartMs;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    const auto& [Role,Id,Text,Silent]=L.Part;
    if (Silent || !Id || !*Id || !*Actor(Role) || L.StartMs<0 || L.StartMs%Limit ||
        (size_t(L.StartMs)+Limit)*96>Bed.size())
        return false;

    // Царёв слева, Утюг справа. Последнее сообщение идёт в оба уха.
    const int Left=Role==Voice::Tsarev ? 64:Role==Voice::Utug ? 52:60;
    const int Right=Role==Voice::Utug ? 64:Role==Voice::Tsarev ? 52:60;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,Left,Right};
    // Канал связи Виктории из №52. Фильтруем её дубль до сведения
    // со зрителями. Голоса на сцене остаются в полной полосе.
    if (Role==Voice::Victoria)
        return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,PosadkaOpenAir::Dialogue::Link::Phone);
    return PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit) &&
        PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
}

template<class Loader>
inline std::vector<int16_t> Render(const Take& V,const PosadkaSound::Master* Master,Loader Load)
{
    auto Bed=Foley::Sound(V,Master);
    for (int I=0;I<V.Parts();++I)
    {
        const auto Part=V.Say(I);
        if (!Part.Silent && Part.Actor!=Voice::None && Part.Id && *Part.Id) Load(Bed,Line{Part,I*Limit});
    }
    return Bed;
}

std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Master=nullptr);
}
