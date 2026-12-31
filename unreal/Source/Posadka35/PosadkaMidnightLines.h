// №70. Царёв и Утюг в гараже, Бпанчик по громкой связи, моно PCM16 LE 24 кГц.
#pragma once
#include "PosadkaMidnightSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaMidnight::Dialogue
{
inline constexpr int Limit=Foley::BeatMs;
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Bpanchik:return "Bpanchik";
    case Voice::Utug:return "Utug";
    case Voice::Tsarev:return "Tsarev";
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
        (size_t(L.StartMs)+Limit)*96>Bed.size()) return false;

    // Лидера можно сменить, но голоса остаются на своих местах.
    // Меняем полосу только у звонка Бпанчика, не у живого микрофона.
    const bool Call=Role==Voice::Bpanchik,Left=Role==Voice::Utug;
    const PosadkaConvoy::Dialogue::Line Mic{{},Id,Actor(Role),Text,L.StartMs,Limit,
        Call ? 63:Left ? 64:53,Call ? 52:Left ? 53:64};
    if (Call) return PosadkaOpenAir::Dialogue::Transmit(Bed,Mic,Data,Bytes,PosadkaOpenAir::Dialogue::Link::HandsFree);
    return PosadkaOpenAir::Dialogue::Valid(Data,Bytes,Limit) && PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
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
