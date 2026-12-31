// №61. Голоса в машине. Фокус и затвор остаются без речи.
#pragma once
#include "PosadkaCylinderSound.h"
#include "PosadkaOpenAirLines.h"

namespace PosadkaCylinder::Dialogue
{
inline constexpr const char* Actor(Voice Role)
{
    switch (Role)
    {
    case Voice::Tsarev:return "Tsarev";
    case Voice::Utug:return "Utug";
    default:return "";
    }
}

struct Slot
{
    Word Part;
    int StartMs=0;
};

inline bool Overlay(std::vector<int16_t>& Bed,const Slot& L,const uint8_t* Data,size_t Bytes)
{
    const auto [Key,Role,Text]=L.Part;
    if (!Key || !*Key || !*Actor(Role) || L.StartMs!=0 ||
        !PosadkaOpenAir::Dialogue::Valid(Data,Bytes,DurationMs)) return false;
    const bool Driver=Role==Voice::Tsarev;
    const int Left=Driver ? 64:51;
    const int Right=Driver ? 51:64;
    const PosadkaConvoy::Dialogue::Line Mic{{},Key,Actor(Role),Text,L.StartMs,DurationMs,Left,Right};
    return PosadkaConvoy::Dialogue::Mix(Bed,Mic,Data,Bytes);
}

template<typename Loader>
inline std::vector<int16_t> Render(Event E,Loader Load)
{
    auto Bed=Foley::Sound(E);
    if (Part(E).Role!=Voice::None) Load(Bed,Slot{Part(E)});
    return Bed;
}
std::vector<int16_t> Play(Event E);
}
